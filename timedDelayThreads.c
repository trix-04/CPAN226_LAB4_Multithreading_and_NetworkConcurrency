/*
Name:Trish F.
Student ID: N01724664
Description: This version modifies the sequential server to support multithreading using pthreads.
Each client connection is handled in a separate thread so multiple requests can be processed concurrently.
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#define sleep(x) Sleep(1000 * (x))
#else
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
typedef int SOCKET;
#define INVALID_SOCKET -1
#define SOCKET_ERROR   -1
#endif

#define PORT 8080

typedef struct {
    SOCKET client_socket;
    int client_id;
} ClientData;

void* handle_client(void* arg) {
    ClientData* client = (ClientData*)arg;
    SOCKET client_socket = client->client_socket;
    int client_id = client->client_id;

    char *message =
        "HTTP/1.1 200 OK\r\n"
        "Content-Type: text/plain\r\n"
        "Content-Length: 13\r\n"
        "Connection: close\r\n\r\n"
        "Hello Client!";

    printf("[Server] Thread started for client %d...\n", client_id);
    printf("[Server] Processing request for 5 seconds...\n");

    sleep(5);

    send(client_socket, message, (int)strlen(message), 0);
    printf("[Server] Response sent to client %d. Closing connection.\n", client_id);

#ifdef _WIN32
    closesocket(client_socket);
#else
    close(client_socket);
#endif
    free(client);
    return NULL;
}

int main() {
#ifdef _WIN32
    WSADATA wsaData;
    WSAStartup(MAKEWORD(2, 2), &wsaData);
#endif

    SOCKET server_socket, client_socket;
    struct sockaddr_in server_addr, client_addr;
    int addr_len = sizeof(client_addr);
    int client_count = 0;

    server_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (server_socket == INVALID_SOCKET) {
        printf("Socket creation failed.\n");
        return 1;
    }
    
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(PORT);

    if (bind(server_socket, (struct sockaddr *)&server_addr, sizeof(server_addr)) == SOCKET_ERROR) {
        printf("Bind failed.\n");
#ifdef _WIN32
        closesocket(server_socket);
        WSACleanup();
#else
        close(server_socket);
#endif
        return 1;
    }

    if (listen(server_socket, 5) == SOCKET_ERROR) {
        printf("Listen failed.\n");
#ifdef _WIN32
        closesocket(server_socket);
        WSACleanup();
#else
        close(server_socket);
#endif
        return 1;
    }

    printf("Server listening on port %d...\n", PORT);
    printf("NOTE: This server is MULTITHREADED. It can handle multiple clients at the same time!\n\n");

    while (1) {
        client_socket = accept(server_socket, (struct sockaddr *)&client_addr, &addr_len);

        if (client_socket != INVALID_SOCKET) {
            pthread_t thread_id;
            ClientData* client = (ClientData*)malloc(sizeof(ClientData));

            if (client == NULL) {
                printf("Memory allocation failed.\n");
#ifdef _WIN32
                closesocket(client_socket);
#else
                close(client_socket);
#endif
                continue;
            }

            client_count++;
            client->client_socket = client_socket;
            client->client_id = client_count;

            if (pthread_create(&thread_id, NULL, handle_client, client) != 0) {
                printf("Thread creation failed for client %d.\n", client_count);
#ifdef _WIN32
                closesocket(client_socket);
#else
                close(client_socket);
#endif
                free(client);
                continue;
            }

            pthread_detach(thread_id);
        }
    }

#ifdef _WIN32
    closesocket(server_socket);
    WSACleanup();
#else
    close(server_socket);
#endif

    return 0;
}
