/*
 * 33_win_sockets.c - Windows Sockets (Winsock2)
 *
 * Topics covered:
 *   - WSAStartup / WSACleanup initialization
 *   - TCP client and server with Winsock2
 *   - Differences from POSIX sockets
 *   - getaddrinfo on Windows
 *   - Error handling with WSAGetLastError
 *
 * Compile (MSVC):  cl /W4 33_win_sockets.c ws2_32.lib
 * Compile (MinGW): gcc -Wall -o 33_win_sockets 33_win_sockets.c -lws2_32
 * Platform: Windows only
 *
 * NOTE: This file will NOT compile on Linux. Read the comments for concepts.
 */

#ifdef _WIN32

#include <winsock2.h>
#include <ws2tcpip.h>  /* getaddrinfo, inet_ntop */
#include <stdio.h>

#pragma comment(lib, "ws2_32.lib")  /* MSVC: auto-link Winsock library */

/*
 * ─── Winsock vs POSIX Sockets ────────────────────────────────────────────
 *
 * Key differences:
 *
 * 1. Initialization:
 *    Windows requires WSAStartup() before any socket call.
 *    POSIX sockets work immediately.
 *
 * 2. Socket type:
 *    Windows: SOCKET (unsigned integer, INVALID_SOCKET on error)
 *    POSIX:   int (-1 on error)
 *
 * 3. Closing sockets:
 *    Windows: closesocket(sock)
 *    POSIX:   close(fd)
 *
 * 4. Error codes:
 *    Windows: WSAGetLastError()
 *    POSIX:   errno
 *
 * 5. Header files:
 *    Windows: <winsock2.h>, <ws2tcpip.h>
 *    POSIX:   <sys/socket.h>, <netinet/in.h>, <arpa/inet.h>, <netdb.h>
 *
 * 6. send/recv flags:
 *    Mostly the same, but some flags differ.
 *
 * 7. select() fd_set:
 *    Windows: array of SOCKETs (no FD_SETSIZE limit in practice)
 *    POSIX:   bitmask (limited to FD_SETSIZE, usually 1024)
 */

void demo_tcp_client(void)
{
    printf("--- Winsock TCP Client ---\n");

    /* Resolve address */
    struct addrinfo hints, *result;
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;

    int rc = getaddrinfo("example.com", "80", &hints, &result);
    if (rc != 0) {
        printf("  getaddrinfo failed: %d\n", rc);
        return;
    }

    /* Create socket */
    SOCKET sock = socket(result->ai_family, result->ai_socktype, result->ai_protocol);
    if (sock == INVALID_SOCKET) {
        printf("  socket failed: %d\n", WSAGetLastError());
        freeaddrinfo(result);
        return;
    }

    /* Connect */
    if (connect(sock, result->ai_addr, (int)result->ai_addrlen) == SOCKET_ERROR) {
        printf("  connect failed: %d\n", WSAGetLastError());
        closesocket(sock);
        freeaddrinfo(result);
        return;
    }
    freeaddrinfo(result);

    printf("  Connected to example.com:80\n");

    /* Send HTTP GET request */
    const char *request = "GET / HTTP/1.0\r\nHost: example.com\r\n\r\n";
    send(sock, request, (int)strlen(request), 0);

    /* Receive response (first 512 bytes) */
    char buf[512];
    int n = recv(sock, buf, sizeof(buf) - 1, 0);
    if (n > 0) {
        buf[n] = '\0';
        printf("  Response (first %d bytes):\n%s\n", n, buf);
    }

    /* Graceful shutdown */
    shutdown(sock, SD_BOTH);  /* SD_SEND, SD_RECEIVE, or SD_BOTH */
    closesocket(sock);
    printf("\n");
}

void demo_tcp_server_brief(void)
{
    printf("--- Winsock TCP Server (brief) ---\n");

    SOCKET listen_sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (listen_sock == INVALID_SOCKET) {
        printf("  socket failed: %d\n", WSAGetLastError());
        return;
    }

    /* Allow port reuse */
    BOOL opt = TRUE;
    setsockopt(listen_sock, SOL_SOCKET, SO_REUSEADDR, (char *)&opt, sizeof(opt));

    struct sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(9093);

    if (bind(listen_sock, (struct sockaddr *)&addr, sizeof(addr)) == SOCKET_ERROR) {
        printf("  bind failed: %d\n", WSAGetLastError());
        closesocket(listen_sock);
        return;
    }

    if (listen(listen_sock, SOMAXCONN) == SOCKET_ERROR) {
        printf("  listen failed: %d\n", WSAGetLastError());
        closesocket(listen_sock);
        return;
    }

    printf("  Server listening on port 9093\n");
    printf("  (Accepting one connection for demo...)\n");

    /* Set a timeout so we don't block forever in this demo */
    DWORD timeout = 3000;  /* 3 seconds */
    setsockopt(listen_sock, SOL_SOCKET, SO_RCVTIMEO, (char *)&timeout, sizeof(timeout));

    struct sockaddr_in client_addr;
    int client_len = sizeof(client_addr);
    SOCKET client_sock = accept(listen_sock, (struct sockaddr *)&client_addr, &client_len);

    if (client_sock != INVALID_SOCKET) {
        char addr_str[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &client_addr.sin_addr, addr_str, sizeof(addr_str));
        printf("  Client connected: %s:%d\n", addr_str, ntohs(client_addr.sin_port));

        const char *msg = "Hello from Winsock server!\n";
        send(client_sock, msg, (int)strlen(msg), 0);
        closesocket(client_sock);
    } else {
        printf("  No client connected within timeout (expected in demo)\n");
    }

    closesocket(listen_sock);
    printf("\n");
}

int main(void)
{
    printf("=== 33: Windows Sockets (Winsock2) ===\n\n");

    /*
     * WSAStartup MUST be called before any Winsock function.
     * MAKEWORD(2, 2) requests Winsock version 2.2.
     */
    WSADATA wsa_data;
    int rc = WSAStartup(MAKEWORD(2, 2), &wsa_data);
    if (rc != 0) {
        printf("WSAStartup failed: %d\n", rc);
        return 1;
    }
    printf("  Winsock initialized: version %d.%d\n",
           LOBYTE(wsa_data.wVersion), HIBYTE(wsa_data.wVersion));

    demo_tcp_server_brief();
    /* demo_tcp_client(); */  /* Uncomment to test HTTP client */

    /* WSACleanup MUST be called when done with Winsock */
    WSACleanup();

    printf("--- Winsock vs POSIX Summary ---\n");
    printf("  ┌─────────────────┬──────────────────┬──────────────────┐\n");
    printf("  │ Operation       │ Windows          │ POSIX            │\n");
    printf("  ├─────────────────┼──────────────────┼──────────────────┤\n");
    printf("  │ Init            │ WSAStartup()     │ (none needed)    │\n");
    printf("  │ Socket type     │ SOCKET           │ int              │\n");
    printf("  │ Close           │ closesocket()    │ close()          │\n");
    printf("  │ Error           │ WSAGetLastError() │ errno           │\n");
    printf("  │ Cleanup         │ WSACleanup()     │ (none needed)    │\n");
    printf("  │ Shutdown        │ SD_SEND/RECEIVE  │ SHUT_RD/WR      │\n");
    printf("  │ I/O multiplex   │ select/IOCP      │ select/poll/epoll│\n");
    printf("  └─────────────────┴──────────────────┴──────────────────┘\n");

    printf("\n");
    return 0;
}

#else /* Not Windows */

#include <stdio.h>
int main(void)
{
    printf("=== 33: Windows Sockets (Winsock2) ===\n\n");
    printf("This file is a Winsock2 reference. Compile on Windows.\n\n");
    printf("Key differences from POSIX sockets:\n");
    printf("  1. Must call WSAStartup() before any socket operation\n");
    printf("  2. Socket type is SOCKET (not int), error is INVALID_SOCKET (not -1)\n");
    printf("  3. Close with closesocket() instead of close()\n");
    printf("  4. Errors via WSAGetLastError() instead of errno\n");
    printf("  5. Must call WSACleanup() when done\n");
    printf("  6. Link with ws2_32.lib (-lws2_32 for MinGW)\n");
    printf("  7. For high-performance I/O, use IOCP (I/O Completion Ports)\n");
    printf("\n");
    return 0;
}

#endif
