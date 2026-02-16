/*
 * 28_linux_udp.c - UDP Communication on Linux
 *
 * Topics covered:
 *   - UDP vs TCP: connectionless, unreliable, no ordering guarantees
 *   - sendto() and recvfrom() for UDP
 *   - UDP server and client in one file (fork-based demo)
 *   - Broadcast and multicast basics
 *   - When to use UDP vs TCP
 *
 * Compile: gcc -Wall -Wextra -o 28_linux_udp 28_linux_udp.c
 * Platform: Linux / POSIX
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#define UDP_PORT 9091
#define BUF_SIZE 1024

void run_udp_server(void);
void run_udp_client(void);

int main(void)
{
    printf("=== 28: UDP Communication ===\n\n");

    printf("--- UDP vs TCP ---\n");
    printf("  TCP: Connection-oriented, reliable, ordered, stream-based\n");
    printf("  UDP: Connectionless, unreliable, unordered, message-based\n");
    printf("  UDP is faster (no handshake, no ACKs) but may lose/reorder packets\n");
    printf("  Use UDP for: DNS, gaming, streaming, VoIP, broadcast/multicast\n\n");

    /*
     * We fork to run both server and client in one program.
     * The server starts first, then the client sends messages.
     */
    pid_t pid = fork();
    if (pid < 0) {
        perror("fork");
        return EXIT_FAILURE;
    }

    if (pid == 0) {
        /* Child: run client after a brief delay */
        usleep(100000);  /* 100ms - let server start */
        run_udp_client();
        _exit(0);
    }

    /* Parent: run server */
    run_udp_server();
    waitpid(pid, NULL, 0);

    printf("\n");
    return EXIT_SUCCESS;
}

void run_udp_server(void)
{
    printf("--- UDP Server ---\n");

    /* Create UDP socket: SOCK_DGRAM instead of SOCK_STREAM */
    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock < 0) { perror("socket"); return; }

    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = htonl(INADDR_ANY);
    server_addr.sin_port = htons(UDP_PORT);

    if (bind(sock, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("bind");
        close(sock);
        return;
    }

    printf("  Server listening on UDP port %d\n", UDP_PORT);

    /* No listen() or accept() needed for UDP - it's connectionless */

    char buf[BUF_SIZE];
    struct sockaddr_in client_addr;
    socklen_t client_len;
    int msg_count = 0;

    /* Set a timeout so the server doesn't block forever */
    struct timeval tv = {.tv_sec = 2, .tv_usec = 0};
    setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));

    while (msg_count < 5) {
        client_len = sizeof(client_addr);

        /*
         * recvfrom() receives a UDP datagram and tells us who sent it.
         * Each recvfrom() returns exactly one complete datagram (or error).
         * Unlike TCP, message boundaries are preserved.
         */
        ssize_t n = recvfrom(sock, buf, sizeof(buf) - 1, 0,
                             (struct sockaddr *)&client_addr, &client_len);
        if (n < 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) break;  /* Timeout */
            perror("recvfrom");
            break;
        }

        buf[n] = '\0';
        char addr_str[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &client_addr.sin_addr, addr_str, sizeof(addr_str));
        printf("  [Server] From %s:%d: \"%s\"\n",
               addr_str, ntohs(client_addr.sin_port), buf);

        /* Send response back to the client */
        char response[BUF_SIZE];
        snprintf(response, sizeof(response), "ACK: %s", buf);
        sendto(sock, response, strlen(response), 0,
               (struct sockaddr *)&client_addr, client_len);

        msg_count++;
    }

    close(sock);
    printf("  Server stopped.\n\n");
}

void run_udp_client(void)
{
    printf("--- UDP Client ---\n");

    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock < 0) { perror("socket"); return; }

    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(UDP_PORT);
    inet_pton(AF_INET, "127.0.0.1", &server_addr.sin_addr);

    /* No connect() needed for UDP (though you can use it to set a default destination) */

    const char *messages[] = {
        "Hello UDP!",
        "Message 2",
        "Message 3",
        "Ping",
        "Goodbye"
    };

    char buf[BUF_SIZE];
    struct timeval tv = {.tv_sec = 1, .tv_usec = 0};
    setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));

    for (int i = 0; i < 5; i++) {
        /*
         * sendto() sends a datagram to the specified address.
         * Each sendto() sends exactly one datagram.
         */
        sendto(sock, messages[i], strlen(messages[i]), 0,
               (struct sockaddr *)&server_addr, sizeof(server_addr));

        /* Receive response */
        struct sockaddr_in from_addr;
        socklen_t from_len = sizeof(from_addr);
        ssize_t n = recvfrom(sock, buf, sizeof(buf) - 1, 0,
                             (struct sockaddr *)&from_addr, &from_len);
        if (n > 0) {
            buf[n] = '\0';
            printf("  [Client] Response: \"%s\"\n", buf);
        }

        usleep(50000);
    }

    close(sock);
    printf("  Client done.\n");
}
