/*
 * 27_linux_tcp_client.c - TCP Client on Linux
 *
 * Topics covered:
 *   - Connecting to a server with connect()
 *   - DNS resolution with getaddrinfo()
 *   - Sending and receiving data
 *   - Handling partial reads/writes
 *   - Connection timeouts
 *
 * Compile: gcc -Wall -Wextra -o 27_linux_tcp_client 27_linux_tcp_client.c
 * Run: ./27_linux_tcp_client [host] [port]
 * Default: connects to localhost:9090 (the server from 26_linux_tcp_server.c)
 * Platform: Linux / POSIX
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>        /* getaddrinfo, freeaddrinfo */

#define DEFAULT_HOST "127.0.0.1"
#define DEFAULT_PORT "9090"
#define BUF_SIZE 1024

/*
 * Send all bytes in a buffer, handling partial writes.
 * send() may not send all bytes in one call, especially for large buffers.
 */
ssize_t send_all(int fd, const void *buf, size_t len)
{
    const char *ptr = buf;
    size_t remaining = len;

    while (remaining > 0) {
        ssize_t sent = send(fd, ptr, remaining, 0);
        if (sent < 0) {
            if (errno == EINTR) continue;  /* Interrupted, retry */
            return -1;
        }
        ptr += sent;
        remaining -= sent;
    }
    return len;
}

int main(int argc, char *argv[])
{
    const char *host = (argc > 1) ? argv[1] : DEFAULT_HOST;
    const char *port = (argc > 2) ? argv[2] : DEFAULT_PORT;

    printf("=== 27: TCP Client ===\n\n");

    /* ── DNS Resolution with getaddrinfo() ────────────────────────────── */
    /*
     * getaddrinfo() is the modern, protocol-independent way to resolve
     * hostnames and service names. It replaces the older gethostbyname().
     *
     * It returns a linked list of addrinfo structs, each representing
     * a possible way to connect (IPv4, IPv6, etc.).
     */
    struct addrinfo hints, *result, *rp;
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;      /* Allow IPv4 or IPv6 */
    hints.ai_socktype = SOCK_STREAM;  /* TCP */

    int rc = getaddrinfo(host, port, &hints, &result);
    if (rc != 0) {
        fprintf(stderr, "getaddrinfo: %s\n", gai_strerror(rc));
        return EXIT_FAILURE;
    }

    /* ── Try each address until one succeeds ──────────────────────────── */
    int sock_fd = -1;
    for (rp = result; rp != NULL; rp = rp->ai_next) {
        sock_fd = socket(rp->ai_family, rp->ai_socktype, rp->ai_protocol);
        if (sock_fd < 0) continue;

        /* connect() establishes the TCP connection (3-way handshake) */
        if (connect(sock_fd, rp->ai_addr, rp->ai_addrlen) == 0) {
            break;  /* Success */
        }

        close(sock_fd);
        sock_fd = -1;
    }

    freeaddrinfo(result);

    if (sock_fd < 0) {
        fprintf(stderr, "Could not connect to %s:%s\n", host, port);
        return EXIT_FAILURE;
    }

    printf("  Connected to %s:%s\n\n", host, port);

    /* ── Receive welcome message ──────────────────────────────────────── */
    char buf[BUF_SIZE];
    ssize_t n = recv(sock_fd, buf, sizeof(buf) - 1, 0);
    if (n > 0) {
        buf[n] = '\0';
        printf("  Server: %s", buf);
    }

    /* ── Interactive send/receive loop ────────────────────────────────── */
    printf("  Type messages to send (or 'quit' to exit):\n");

    while (1) {
        printf("  > ");
        fflush(stdout);

        if (fgets(buf, sizeof(buf), stdin) == NULL) break;

        /* Remove trailing newline for display, but send it to server */
        size_t len = strlen(buf);

        /* Send the message */
        if (send_all(sock_fd, buf, len) < 0) {
            perror("send");
            break;
        }

        /* Check for quit command */
        buf[strcspn(buf, "\n")] = '\0';
        if (strcmp(buf, "quit") == 0) {
            /* Read the goodbye message */
            n = recv(sock_fd, buf, sizeof(buf) - 1, 0);
            if (n > 0) {
                buf[n] = '\0';
                printf("  Server: %s", buf);
            }
            break;
        }

        /* Receive response */
        n = recv(sock_fd, buf, sizeof(buf) - 1, 0);
        if (n <= 0) {
            if (n == 0) printf("  Server closed connection\n");
            else        perror("recv");
            break;
        }
        buf[n] = '\0';
        printf("  Server: %s", buf);
    }

    close(sock_fd);
    printf("  Disconnected.\n\n");

    /* ── getaddrinfo() Details ────────────────────────────────────────── */
    printf("--- getaddrinfo() Notes ---\n");
    printf("  Replaces gethostbyname() (which is not thread-safe)\n");
    printf("  Works with both IPv4 and IPv6\n");
    printf("  Can resolve service names (e.g., \"http\" -> port 80)\n");
    printf("  Returns a linked list of possible addresses to try\n");
    printf("  Always call freeaddrinfo() when done\n");

    printf("\n");
    return EXIT_SUCCESS;
}
