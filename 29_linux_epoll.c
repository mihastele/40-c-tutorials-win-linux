/*
 * 29_linux_epoll.c - Event-Driven I/O with epoll
 *
 * Topics covered:
 *   - Why epoll: scalable I/O multiplexing (vs select/poll)
 *   - epoll_create1, epoll_ctl, epoll_wait
 *   - Edge-triggered vs level-triggered modes
 *   - Non-blocking sockets
 *   - Building a concurrent TCP server without threads
 *
 * Compile: gcc -Wall -Wextra -o 29_linux_epoll 29_linux_epoll.c
 * Run: ./29_linux_epoll
 * Test: In another terminal: echo "hello" | nc localhost 9092
 * Platform: Linux only (epoll is Linux-specific)
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/epoll.h>    /* epoll_create1, epoll_ctl, epoll_wait */
#include <netinet/in.h>
#include <arpa/inet.h>
#include <signal.h>

#define PORT 9092
#define MAX_EVENTS 64
#define BUF_SIZE 1024

static volatile sig_atomic_t running = 1;

void handle_sigint(int sig) { (void)sig; running = 0; }

/* Set a file descriptor to non-blocking mode */
int set_nonblocking(int fd)
{
    int flags = fcntl(fd, F_GETFL, 0);
    if (flags < 0) return -1;
    return fcntl(fd, F_SETFL, flags | O_NONBLOCK);
}

int main(void)
{
    printf("=== 29: epoll - Event-Driven I/O ===\n\n");

    /*
     * I/O Multiplexing comparison:
     *
     * select():  O(n) per call, limited to FD_SETSIZE (usually 1024)
     * poll():    O(n) per call, no fd limit, but still scans all fds
     * epoll():   O(1) for events, O(n) only for active fds, scales to millions
     *
     * epoll is Linux-specific. BSD/macOS uses kqueue. Windows uses IOCP.
     */

    signal(SIGINT, handle_sigint);
    signal(SIGPIPE, SIG_IGN);

    /* ── Create listening socket ──────────────────────────────────────── */
    int listen_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (listen_fd < 0) { perror("socket"); return EXIT_FAILURE; }

    int opt = 1;
    setsockopt(listen_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(PORT);

    if (bind(listen_fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("bind"); close(listen_fd); return EXIT_FAILURE;
    }
    if (listen(listen_fd, SOMAXCONN) < 0) {
        perror("listen"); close(listen_fd); return EXIT_FAILURE;
    }

    /* Make listening socket non-blocking */
    set_nonblocking(listen_fd);

    /* ── Create epoll instance ────────────────────────────────────────── */
    /*
     * epoll_create1(flags):
     *   Creates an epoll instance. Returns an epoll file descriptor.
     *   EPOLL_CLOEXEC: close-on-exec flag (good practice).
     */
    int epoll_fd = epoll_create1(EPOLL_CLOEXEC);
    if (epoll_fd < 0) {
        perror("epoll_create1");
        close(listen_fd);
        return EXIT_FAILURE;
    }

    /* ── Register listening socket with epoll ─────────────────────────── */
    /*
     * epoll_ctl(epoll_fd, operation, target_fd, event):
     *   EPOLL_CTL_ADD - add fd to the interest list
     *   EPOLL_CTL_MOD - modify an existing fd's events
     *   EPOLL_CTL_DEL - remove fd from the interest list
     *
     * Event flags:
     *   EPOLLIN   - ready for read
     *   EPOLLOUT  - ready for write
     *   EPOLLERR  - error condition
     *   EPOLLHUP  - hang up
     *   EPOLLET   - edge-triggered mode (vs default level-triggered)
     *   EPOLLONESHOT - disable after one event (must re-arm with EPOLL_CTL_MOD)
     */
    struct epoll_event ev;
    ev.events = EPOLLIN;  /* Level-triggered: notified as long as data is available */
    ev.data.fd = listen_fd;

    if (epoll_ctl(epoll_fd, EPOLL_CTL_ADD, listen_fd, &ev) < 0) {
        perror("epoll_ctl");
        close(epoll_fd);
        close(listen_fd);
        return EXIT_FAILURE;
    }

    printf("  epoll TCP server listening on port %d\n", PORT);
    printf("  Test with: echo 'hello' | nc localhost %d\n", PORT);
    printf("  Press Ctrl+C to stop\n\n");

    struct epoll_event events[MAX_EVENTS];
    int num_clients = 0;

    /* ── Event Loop ───────────────────────────────────────────────────── */
    while (running) {
        /*
         * epoll_wait() blocks until events are available or timeout expires.
         * Returns the number of ready file descriptors.
         * timeout = -1 means block indefinitely.
         * timeout = 0 means return immediately (non-blocking poll).
         */
        int nfds = epoll_wait(epoll_fd, events, MAX_EVENTS, 1000);  /* 1s timeout */
        if (nfds < 0) {
            if (errno == EINTR) continue;
            perror("epoll_wait");
            break;
        }

        for (int i = 0; i < nfds; i++) {
            if (events[i].data.fd == listen_fd) {
                /* ── New connection on listening socket ── */
                while (1) {
                    struct sockaddr_in client_addr;
                    socklen_t client_len = sizeof(client_addr);
                    int client_fd = accept(listen_fd,
                                           (struct sockaddr *)&client_addr,
                                           &client_len);
                    if (client_fd < 0) {
                        if (errno == EAGAIN || errno == EWOULDBLOCK) break;
                        perror("accept");
                        break;
                    }

                    set_nonblocking(client_fd);

                    /* Register client fd with epoll (edge-triggered) */
                    struct epoll_event client_ev;
                    client_ev.events = EPOLLIN | EPOLLET;
                    client_ev.data.fd = client_fd;
                    epoll_ctl(epoll_fd, EPOLL_CTL_ADD, client_fd, &client_ev);

                    char addr_str[INET_ADDRSTRLEN];
                    inet_ntop(AF_INET, &client_addr.sin_addr,
                              addr_str, sizeof(addr_str));
                    printf("  + Client connected: %s:%d (fd=%d)\n",
                           addr_str, ntohs(client_addr.sin_port), client_fd);
                    num_clients++;
                }
            } else {
                /* ── Data available on a client socket ── */
                int fd = events[i].data.fd;

                if (events[i].events & (EPOLLERR | EPOLLHUP)) {
                    /* Error or hangup */
                    printf("  - Client disconnected (fd=%d)\n", fd);
                    epoll_ctl(epoll_fd, EPOLL_CTL_DEL, fd, NULL);
                    close(fd);
                    num_clients--;
                    continue;
                }

                /* Edge-triggered: must read ALL available data */
                char buf[BUF_SIZE];
                while (1) {
                    ssize_t n = recv(fd, buf, sizeof(buf) - 1, 0);
                    if (n < 0) {
                        if (errno == EAGAIN || errno == EWOULDBLOCK) break;
                        perror("recv");
                        epoll_ctl(epoll_fd, EPOLL_CTL_DEL, fd, NULL);
                        close(fd);
                        num_clients--;
                        break;
                    }
                    if (n == 0) {
                        /* Client closed connection */
                        printf("  - Client disconnected (fd=%d)\n", fd);
                        epoll_ctl(epoll_fd, EPOLL_CTL_DEL, fd, NULL);
                        close(fd);
                        num_clients--;
                        break;
                    }

                    buf[n] = '\0';
                    printf("  [fd=%d] %s", fd, buf);

                    /* Echo back */
                    char response[BUF_SIZE + 16];
                    snprintf(response, sizeof(response), "Echo: %s", buf);
                    send(fd, response, strlen(response), MSG_NOSIGNAL);
                }
            }
        }
    }

    printf("\n  Shutting down (%d clients were connected)\n", num_clients);

    close(epoll_fd);
    close(listen_fd);

    printf("\n--- epoll Notes ---\n");
    printf("  Level-triggered (default): event fires as long as condition is true\n");
    printf("  Edge-triggered (EPOLLET): event fires only on state CHANGE\n");
    printf("    - Must read/write until EAGAIN to avoid missing events\n");
    printf("    - More efficient but requires careful programming\n");
    printf("  For portable code, use libev, libuv, or libevent as abstractions\n");

    printf("\n");
    return EXIT_SUCCESS;
}
