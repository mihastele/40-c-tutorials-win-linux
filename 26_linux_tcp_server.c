/*
 * 26_linux_tcp_server.c - TCP Server on Linux
 *
 * Topics covered:
 *   - Socket creation with socket()
 *   - Binding to an address with bind()
 *   - Listening for connections with listen()
 *   - Accepting connections with accept()
 *   - Reading/writing with recv/send
 *   - SO_REUSEADDR option
 *   - Handling multiple clients sequentially
 *
 * Compile: gcc -Wall -Wextra -o 26_linux_tcp_server 26_linux_tcp_server.c
 * Run: ./26_linux_tcp_server
 * Test: nc localhost 9090  (or use 27_linux_tcp_client)
 * Platform: Linux / POSIX
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/socket.h>   /* socket, bind, listen, accept */
#include <netinet/in.h>   /* sockaddr_in, htons, INADDR_ANY */
#include <arpa/inet.h>    /* inet_ntop */
#include <signal.h>

#define PORT 9090
#define BACKLOG 5         /* Maximum pending connections in listen queue */
#define BUF_SIZE 1024

static volatile sig_atomic_t running = 1;

void handle_sigint(int sig)
{
    (void)sig;
    running = 0;
}

/* Handle a single client connection */
void handle_client(int client_fd, struct sockaddr_in *client_addr)
{
    char addr_str[INET_ADDRSTRLEN];
    inet_ntop(AF_INET, &client_addr->sin_addr, addr_str, sizeof(addr_str));
    printf("  Client connected: %s:%d\n", addr_str, ntohs(client_addr->sin_port));

    /* Send welcome message */
    const char *welcome = "Welcome to the TCP echo server! Type 'quit' to disconnect.\n";
    send(client_fd, welcome, strlen(welcome), 0);

    char buf[BUF_SIZE];
    ssize_t n;

    /* Echo loop: read from client, echo back */
    while ((n = recv(client_fd, buf, sizeof(buf) - 1, 0)) > 0) {
        buf[n] = '\0';

        /* Remove trailing newline for comparison */
        char *newline = strchr(buf, '\n');
        if (newline) *newline = '\0';

        printf("  [%s:%d] %s\n", addr_str, ntohs(client_addr->sin_port), buf);

        if (strcmp(buf, "quit") == 0) {
            const char *bye = "Goodbye!\n";
            send(client_fd, bye, strlen(bye), 0);
            break;
        }

        /* Echo the message back with a prefix */
        char response[BUF_SIZE + 32];
        snprintf(response, sizeof(response), "Echo: %s\n", buf);
        send(client_fd, response, strlen(response), 0);
    }

    if (n < 0) {
        perror("recv");
    }

    printf("  Client disconnected: %s:%d\n", addr_str, ntohs(client_addr->sin_port));
    close(client_fd);
}

int main(void)
{
    printf("=== 26: TCP Server ===\n\n");

    /* Install signal handler for graceful shutdown */
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = handle_sigint;
    sigaction(SIGINT, &sa, NULL);

    /* Ignore SIGPIPE: writing to a closed socket sends SIGPIPE which
     * would kill the server. We handle the error via send() return value instead. */
    signal(SIGPIPE, SIG_IGN);

    /* ── Step 1: Create socket ────────────────────────────────────────── */
    /*
     * socket(domain, type, protocol)
     *   AF_INET     = IPv4
     *   AF_INET6    = IPv6
     *   SOCK_STREAM = TCP (reliable, ordered, connection-oriented)
     *   SOCK_DGRAM  = UDP (unreliable, unordered, connectionless)
     *   0           = default protocol for the type
     */
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        perror("socket");
        return EXIT_FAILURE;
    }

    /* ── Step 2: Set socket options ───────────────────────────────────── */
    /*
     * SO_REUSEADDR allows reusing the port immediately after the server stops.
     * Without this, you'd get "Address already in use" for ~60 seconds
     * (TIME_WAIT state).
     */
    int opt = 1;
    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        perror("setsockopt");
        close(server_fd);
        return EXIT_FAILURE;
    }

    /* ── Step 3: Bind to address ──────────────────────────────────────── */
    /*
     * sockaddr_in specifies the address to bind to:
     *   sin_family = AF_INET
     *   sin_port   = port number in network byte order (htons)
     *   sin_addr   = IP address (INADDR_ANY = all interfaces)
     */
    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = htonl(INADDR_ANY);  /* Bind to all interfaces */
    server_addr.sin_port = htons(PORT);

    if (bind(server_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("bind");
        close(server_fd);
        return EXIT_FAILURE;
    }

    /* ── Step 4: Listen for connections ───────────────────────────────── */
    /*
     * listen() marks the socket as passive (accepting connections).
     * BACKLOG is the maximum number of pending connections in the queue.
     */
    if (listen(server_fd, BACKLOG) < 0) {
        perror("listen");
        close(server_fd);
        return EXIT_FAILURE;
    }

    printf("  TCP Echo Server listening on port %d\n", PORT);
    printf("  Press Ctrl+C to stop\n\n");

    /* ── Step 5: Accept loop ──────────────────────────────────────────── */
    while (running) {
        struct sockaddr_in client_addr;
        socklen_t client_len = sizeof(client_addr);

        /*
         * accept() blocks until a client connects.
         * Returns a NEW socket fd for this specific client connection.
         * The original server_fd continues listening for more connections.
         */
        int client_fd = accept(server_fd, (struct sockaddr *)&client_addr, &client_len);
        if (client_fd < 0) {
            if (errno == EINTR) continue;  /* Interrupted by signal */
            perror("accept");
            break;
        }

        handle_client(client_fd, &client_addr);
    }

    printf("\n  Server shutting down...\n");
    close(server_fd);

    return EXIT_SUCCESS;
}
