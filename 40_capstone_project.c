/*
 * 40_capstone_project.c - Capstone: Multi-Client Chat Server
 *
 * This capstone project combines concepts from the entire course:
 *   - Sockets (TCP server with multiple clients)
 *   - epoll for event-driven I/O
 *   - Dynamic memory (resizable client list)
 *   - Linked lists (message history)
 *   - Structs and function pointers (command dispatch)
 *   - String handling and parsing
 *   - Error handling patterns
 *   - Signal handling for graceful shutdown
 *   - Preprocessor macros for logging
 *
 * Compile: gcc -Wall -Wextra -o 40_capstone_project 40_capstone_project.c
 * Run:     ./40_capstone_project
 * Test:    In multiple terminals: nc localhost 9100
 * Platform: Linux
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#include <unistd.h>
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <time.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/epoll.h>
#include <netinet/in.h>
#include <arpa/inet.h>

/* ─── Configuration ───────────────────────────────────────────────────────── */

#define SERVER_PORT     9100
#define MAX_CLIENTS     64
#define MAX_EVENTS      64
#define BUF_SIZE        1024
#define MAX_NICK_LEN    32
#define MAX_MSG_HISTORY 100

/* ─── Logging Macros ──────────────────────────────────────────────────────── */

#define LOG_INFO(fmt, ...)  fprintf(stdout, "[INFO]  " fmt "\n", ##__VA_ARGS__)
#define LOG_WARN(fmt, ...)  fprintf(stdout, "[WARN]  " fmt "\n", ##__VA_ARGS__)
#define LOG_ERROR(fmt, ...) fprintf(stderr, "[ERROR] " fmt "\n", ##__VA_ARGS__)

/* ─── Data Structures ─────────────────────────────────────────────────────── */

typedef struct {
    int fd;
    char nick[MAX_NICK_LEN];
    char addr[INET_ADDRSTRLEN];
    uint16_t port;
    time_t connected_at;
    bool active;
} Client;

typedef struct MsgNode {
    char text[BUF_SIZE];
    time_t timestamp;
    struct MsgNode *next;
} MsgNode;

typedef struct {
    MsgNode *head;
    MsgNode *tail;
    int count;
} MsgHistory;

/* Command handler function pointer type */
typedef void (*CmdHandler)(Client *sender, const char *args);

typedef struct {
    const char *name;
    const char *help;
    CmdHandler handler;
} Command;

/* ─── Global State ────────────────────────────────────────────────────────── */

static Client clients[MAX_CLIENTS];
static int num_clients = 0;
static int listen_fd = -1;
static int epoll_fd = -1;
static volatile sig_atomic_t running = 1;
static MsgHistory history = {NULL, NULL, 0};

/* ─── Forward Declarations ────────────────────────────────────────────────── */

void cmd_nick(Client *sender, const char *args);
void cmd_list(Client *sender, const char *args);
void cmd_msg(Client *sender, const char *args);
void cmd_help(Client *sender, const char *args);
void cmd_quit(Client *sender, const char *args);
void cmd_history(Client *sender, const char *args);

/* ─── Command Table ───────────────────────────────────────────────────────── */

static const Command commands[] = {
    {"/nick",    "Change your nickname: /nick <name>",     cmd_nick},
    {"/list",    "List connected users",                   cmd_list},
    {"/msg",     "Private message: /msg <nick> <message>", cmd_msg},
    {"/help",    "Show available commands",                cmd_help},
    {"/quit",    "Disconnect from the server",             cmd_quit},
    {"/history", "Show recent message history",            cmd_history},
};
static const int num_commands = sizeof(commands) / sizeof(commands[0]);

/* ─── Utility Functions ───────────────────────────────────────────────────── */

int set_nonblocking(int fd)
{
    int flags = fcntl(fd, F_GETFL, 0);
    if (flags < 0) return -1;
    return fcntl(fd, F_SETFL, flags | O_NONBLOCK);
}

void send_to_client(Client *c, const char *msg)
{
    if (!c || !c->active) return;
    send(c->fd, msg, strlen(msg), MSG_NOSIGNAL);
}

void send_fmt(Client *c, const char *fmt, ...)
{
    char buf[BUF_SIZE];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    send_to_client(c, buf);
}

void broadcast(const char *msg, Client *exclude)
{
    for (int i = 0; i < MAX_CLIENTS; i++) {
        if (clients[i].active && &clients[i] != exclude) {
            send_to_client(&clients[i], msg);
        }
    }
}

Client *find_client_by_nick(const char *nick)
{
    for (int i = 0; i < MAX_CLIENTS; i++) {
        if (clients[i].active && strcmp(clients[i].nick, nick) == 0) {
            return &clients[i];
        }
    }
    return NULL;
}

Client *find_client_by_fd(int fd)
{
    for (int i = 0; i < MAX_CLIENTS; i++) {
        if (clients[i].active && clients[i].fd == fd) {
            return &clients[i];
        }
    }
    return NULL;
}

/* ─── Message History ─────────────────────────────────────────────────────── */

void history_add(const char *text)
{
    MsgNode *node = malloc(sizeof(MsgNode));
    if (!node) return;

    strncpy(node->text, text, sizeof(node->text) - 1);
    node->text[sizeof(node->text) - 1] = '\0';
    node->timestamp = time(NULL);
    node->next = NULL;

    if (history.tail) {
        history.tail->next = node;
    } else {
        history.head = node;
    }
    history.tail = node;
    history.count++;

    /* Trim old messages */
    while (history.count > MAX_MSG_HISTORY) {
        MsgNode *old = history.head;
        history.head = old->next;
        if (!history.head) history.tail = NULL;
        free(old);
        history.count--;
    }
}

void history_free(void)
{
    MsgNode *curr = history.head;
    while (curr) {
        MsgNode *next = curr->next;
        free(curr);
        curr = next;
    }
    history.head = history.tail = NULL;
    history.count = 0;
}

/* ─── Command Handlers ────────────────────────────────────────────────────── */

void cmd_nick(Client *sender, const char *args)
{
    if (!args || !*args) {
        send_to_client(sender, "Usage: /nick <name>\n");
        return;
    }

    /* Validate nickname */
    if (strlen(args) >= MAX_NICK_LEN) {
        send_fmt(sender, "Nickname too long (max %d chars)\n", MAX_NICK_LEN - 1);
        return;
    }

    if (find_client_by_nick(args)) {
        send_fmt(sender, "Nickname '%s' is already taken\n", args);
        return;
    }

    char msg[BUF_SIZE];
    snprintf(msg, sizeof(msg), "* %s is now known as %s\n", sender->nick, args);
    broadcast(msg, sender);
    history_add(msg);

    LOG_INFO("%s changed nick to %s", sender->nick, args);
    strncpy(sender->nick, args, MAX_NICK_LEN - 1);
    sender->nick[MAX_NICK_LEN - 1] = '\0';
    send_fmt(sender, "Your nickname is now '%s'\n", sender->nick);
}

void cmd_list(Client *sender, const char *args)
{
    (void)args;
    send_fmt(sender, "Connected users (%d):\n", num_clients);
    for (int i = 0; i < MAX_CLIENTS; i++) {
        if (clients[i].active) {
            time_t now = time(NULL);
            int mins = (int)(now - clients[i].connected_at) / 60;
            send_fmt(sender, "  %s (%s:%d, %d min)\n",
                     clients[i].nick, clients[i].addr,
                     clients[i].port, mins);
        }
    }
}

void cmd_msg(Client *sender, const char *args)
{
    if (!args || !*args) {
        send_to_client(sender, "Usage: /msg <nick> <message>\n");
        return;
    }

    /* Parse: first word is nick, rest is message */
    char nick[MAX_NICK_LEN];
    const char *msg_start = NULL;

    const char *space = strchr(args, ' ');
    if (!space) {
        send_to_client(sender, "Usage: /msg <nick> <message>\n");
        return;
    }

    size_t nick_len = space - args;
    if (nick_len >= MAX_NICK_LEN) nick_len = MAX_NICK_LEN - 1;
    memcpy(nick, args, nick_len);
    nick[nick_len] = '\0';
    msg_start = space + 1;

    Client *target = find_client_by_nick(nick);
    if (!target) {
        send_fmt(sender, "User '%s' not found\n", nick);
        return;
    }

    send_fmt(target, "[PM from %s] %s\n", sender->nick, msg_start);
    send_fmt(sender, "[PM to %s] %s\n", nick, msg_start);
}

void cmd_help(Client *sender, const char *args)
{
    (void)args;
    send_to_client(sender, "Available commands:\n");
    for (int i = 0; i < num_commands; i++) {
        send_fmt(sender, "  %-10s %s\n", commands[i].name, commands[i].help);
    }
    send_to_client(sender, "  (anything else is sent as a chat message)\n");
}

void cmd_quit(Client *sender, const char *args)
{
    (void)args;
    send_to_client(sender, "Goodbye!\n");
    /* The disconnect will be handled by the main loop when recv returns 0 */
    shutdown(sender->fd, SHUT_RDWR);
}

void cmd_history(Client *sender, const char *args)
{
    (void)args;
    if (history.count == 0) {
        send_to_client(sender, "No message history.\n");
        return;
    }

    send_fmt(sender, "Last %d messages:\n", history.count);
    for (MsgNode *n = history.head; n; n = n->next) {
        char timebuf[32];
        strftime(timebuf, sizeof(timebuf), "%H:%M:%S", localtime(&n->timestamp));
        send_fmt(sender, "  [%s] %s", timebuf, n->text);
    }
}

/* ─── Client Management ──────────────────────────────────────────────────── */

void handle_message(Client *sender, char *msg)
{
    /* Remove trailing newline/carriage return */
    msg[strcspn(msg, "\r\n")] = '\0';
    if (!*msg) return;

    /* Check if it's a command */
    if (msg[0] == '/') {
        /* Find the command */
        char *space = strchr(msg, ' ');
        char cmd_name[64];
        const char *cmd_args = NULL;

        if (space) {
            size_t len = space - msg;
            if (len >= sizeof(cmd_name)) len = sizeof(cmd_name) - 1;
            memcpy(cmd_name, msg, len);
            cmd_name[len] = '\0';
            cmd_args = space + 1;
        } else {
            strncpy(cmd_name, msg, sizeof(cmd_name) - 1);
            cmd_name[sizeof(cmd_name) - 1] = '\0';
        }

        for (int i = 0; i < num_commands; i++) {
            if (strcmp(cmd_name, commands[i].name) == 0) {
                commands[i].handler(sender, cmd_args);
                return;
            }
        }

        send_fmt(sender, "Unknown command: %s (type /help for commands)\n", cmd_name);
        return;
    }

    /* Regular chat message: broadcast to all */
    char broadcast_msg[BUF_SIZE];
    snprintf(broadcast_msg, sizeof(broadcast_msg), "<%s> %s\n", sender->nick, msg);
    broadcast(broadcast_msg, NULL);
    history_add(broadcast_msg);
    LOG_INFO("<%s> %s", sender->nick, msg);
}

Client *add_client(int fd, struct sockaddr_in *addr)
{
    for (int i = 0; i < MAX_CLIENTS; i++) {
        if (!clients[i].active) {
            clients[i].fd = fd;
            clients[i].active = true;
            clients[i].connected_at = time(NULL);
            clients[i].port = ntohs(addr->sin_port);
            inet_ntop(AF_INET, &addr->sin_addr, clients[i].addr, sizeof(clients[i].addr));
            snprintf(clients[i].nick, MAX_NICK_LEN, "user_%d", fd);
            num_clients++;
            return &clients[i];
        }
    }
    return NULL;
}

void remove_client(Client *c)
{
    if (!c || !c->active) return;

    char msg[BUF_SIZE];
    snprintf(msg, sizeof(msg), "* %s has left the chat\n", c->nick);
    LOG_INFO("%s disconnected (%s:%d)", c->nick, c->addr, c->port);

    epoll_ctl(epoll_fd, EPOLL_CTL_DEL, c->fd, NULL);
    close(c->fd);
    c->active = false;
    num_clients--;

    broadcast(msg, NULL);
    history_add(msg);
}

/* ─── Signal Handler ──────────────────────────────────────────────────────── */

void handle_signal(int sig)
{
    (void)sig;
    running = 0;
}

/* ─── Main Server Loop ────────────────────────────────────────────────────── */

int main(void)
{
    printf("=== 40: Capstone - Multi-Client Chat Server ===\n\n");

    /* Initialize client array */
    memset(clients, 0, sizeof(clients));

    /* Signal handling */
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = handle_signal;
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);
    signal(SIGPIPE, SIG_IGN);

    /* Create listening socket */
    listen_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (listen_fd < 0) {
        LOG_ERROR("socket: %s", strerror(errno));
        return EXIT_FAILURE;
    }

    int opt = 1;
    setsockopt(listen_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    set_nonblocking(listen_fd);

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(SERVER_PORT);

    if (bind(listen_fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        LOG_ERROR("bind: %s", strerror(errno));
        close(listen_fd);
        return EXIT_FAILURE;
    }

    if (listen(listen_fd, SOMAXCONN) < 0) {
        LOG_ERROR("listen: %s", strerror(errno));
        close(listen_fd);
        return EXIT_FAILURE;
    }

    /* Create epoll instance */
    epoll_fd = epoll_create1(EPOLL_CLOEXEC);
    if (epoll_fd < 0) {
        LOG_ERROR("epoll_create1: %s", strerror(errno));
        close(listen_fd);
        return EXIT_FAILURE;
    }

    struct epoll_event ev;
    ev.events = EPOLLIN;
    ev.data.fd = listen_fd;
    epoll_ctl(epoll_fd, EPOLL_CTL_ADD, listen_fd, &ev);

    LOG_INFO("Chat server started on port %d", SERVER_PORT);
    LOG_INFO("Connect with: nc localhost %d", SERVER_PORT);
    LOG_INFO("Press Ctrl+C to stop\n");

    struct epoll_event events[MAX_EVENTS];

    /* ── Event Loop ── */
    while (running) {
        int nfds = epoll_wait(epoll_fd, events, MAX_EVENTS, 1000);
        if (nfds < 0) {
            if (errno == EINTR) continue;
            LOG_ERROR("epoll_wait: %s", strerror(errno));
            break;
        }

        for (int i = 0; i < nfds; i++) {
            if (events[i].data.fd == listen_fd) {
                /* New connection */
                while (1) {
                    struct sockaddr_in client_addr;
                    socklen_t client_len = sizeof(client_addr);
                    int client_fd = accept(listen_fd,
                                           (struct sockaddr *)&client_addr,
                                           &client_len);
                    if (client_fd < 0) {
                        if (errno == EAGAIN || errno == EWOULDBLOCK) break;
                        LOG_ERROR("accept: %s", strerror(errno));
                        break;
                    }

                    set_nonblocking(client_fd);

                    Client *c = add_client(client_fd, &client_addr);
                    if (!c) {
                        const char *full_msg = "Server is full. Try again later.\n";
                        send(client_fd, full_msg, strlen(full_msg), 0);
                        close(client_fd);
                        continue;
                    }

                    struct epoll_event cev;
                    cev.events = EPOLLIN | EPOLLET;
                    cev.data.fd = client_fd;
                    epoll_ctl(epoll_fd, EPOLL_CTL_ADD, client_fd, &cev);

                    LOG_INFO("%s connected from %s:%d", c->nick, c->addr, c->port);

                    /* Welcome message */
                    send_fmt(c, "Welcome to the chat server! You are '%s'\n", c->nick);
                    send_to_client(c, "Type /help for commands, or just type to chat.\n");

                    char join_msg[BUF_SIZE];
                    snprintf(join_msg, sizeof(join_msg),
                             "* %s has joined the chat\n", c->nick);
                    broadcast(join_msg, c);
                    history_add(join_msg);
                }
            } else {
                /* Data from a client */
                int fd = events[i].data.fd;
                Client *c = find_client_by_fd(fd);
                if (!c) continue;

                if (events[i].events & (EPOLLERR | EPOLLHUP)) {
                    remove_client(c);
                    continue;
                }

                char buf[BUF_SIZE];
                while (1) {
                    ssize_t n = recv(fd, buf, sizeof(buf) - 1, 0);
                    if (n < 0) {
                        if (errno == EAGAIN || errno == EWOULDBLOCK) break;
                        remove_client(c);
                        break;
                    }
                    if (n == 0) {
                        remove_client(c);
                        break;
                    }

                    buf[n] = '\0';
                    handle_message(c, buf);
                }
            }
        }
    }

    /* ── Cleanup ── */
    LOG_INFO("Shutting down...");

    /* Notify all clients */
    broadcast("Server is shutting down. Goodbye!\n", NULL);

    /* Close all client connections */
    for (int i = 0; i < MAX_CLIENTS; i++) {
        if (clients[i].active) {
            close(clients[i].fd);
        }
    }

    history_free();
    close(epoll_fd);
    close(listen_fd);

    LOG_INFO("Server stopped.");
    return EXIT_SUCCESS;
}
