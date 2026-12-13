
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define PORT 9096
#define BUFFER_SIZE 1024

// Structure to pass client information to thread
struct client_info {
    int client_fd;
};

// Thread function: handles one client
void *handle_client(void *arg)
{
    struct client_info *info = (struct client_info *)arg;
    int client_fd = info->client_fd;

    free(info);

    char buffer[BUFFER_SIZE];

    printf("Client connected. Thread ID: %lu\n",
           (unsigned long)pthread_self());

    while (1) {
        memset(buffer, 0, sizeof(buffer));

        // Receive two integers from client
        ssize_t bytes = recv(client_fd, buffer,
                             sizeof(buffer) - 1, 0);

        if (bytes <= 0) {
            printf("Client disconnected.\n");
            break;
        }

        buffer[bytes] = '\0';

        int a, b;

        if (sscanf(buffer, "%d %d", &a, &b) != 2) {
            const char *error = "Invalid input. Send: num1 num2\n";
            send(client_fd, error, strlen(error), 0);
            continue;
        }

        // Calculate operations
        long long sum = (long long)a + b;
        long long diff = (long long)a - b;
        long long mul = (long long)a * b;

        char response[BUFFER_SIZE];

        if (b != 0) {
            double div = (double)a / b;

            snprintf(response, sizeof(response),
                     "Input: %d %d\n"
                     "Addition: %lld\n"
                     "Subtraction: %lld\n"
                     "Multiplication: %lld\n"
                     "Division: %.2f\n",
                     a, b, sum, diff, mul, div);
        } else {
            snprintf(response, sizeof(response),
                     "Input: %d %d\n"
                     "Addition: %lld\n"
                     "Subtraction: %lld\n"
                     "Multiplication: %lld\n"
                     "Division: Undefined (division by zero)\n",
                     a, b, sum, diff, mul);
        }

        // Send result to client
        send(client_fd, response, strlen(response), 0);
    }

    close(client_fd);

    printf("Thread %lu exiting.\n",
           (unsigned long)pthread_self());

    return NULL;
}

int main(void)
{
    int server_fd;
    struct sockaddr_in server_addr;

    // Create TCP socket
    server_fd = socket(AF_INET, SOCK_STREAM, 0);

    if (server_fd < 0) {
        perror("socket");
        return EXIT_FAILURE;
    }

    // Allow reuse of address
    int opt = 1;
    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR,
                   &opt, sizeof(opt)) < 0) {
        perror("setsockopt");
        close(server_fd);
        return EXIT_FAILURE;
    }

    memset(&server_addr, 0, sizeof(server_addr));

    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(PORT);

    // Bind socket to port
    if (bind(server_fd, (struct sockaddr *)&server_addr,
             sizeof(server_addr)) < 0) {
        perror("bind");
        close(server_fd);
        return EXIT_FAILURE;
    }

    // Start listening
    if (listen(server_fd, 10) < 0) {
        perror("listen");
        close(server_fd);
        return EXIT_FAILURE;
    }

    printf("Server listening on port %d...\n", PORT);

    // Infinite loop: accept multiple clients
    while (1) {
        struct sockaddr_in client_addr;
        socklen_t client_len = sizeof(client_addr);

        int client_fd = accept(
            server_fd,
            (struct sockaddr *)&client_addr,
            &client_len
        );

        if (client_fd < 0) {
            perror("accept");
            continue;
        }

        // Allocate client information
        struct client_info *info = malloc(sizeof(*info));

        if (info == NULL) {
            perror("malloc");
            close(client_fd);
            continue;
        }

        info->client_fd = client_fd;

        pthread_t tid;

        // Create a separate thread for this client
        int rc = pthread_create(
            &tid,
            NULL,
            handle_client,
            info
        );

        if (rc != 0) {
            fprintf(stderr, "pthread_create failed: %s\n",
                    strerror(rc));
            free(info);
            close(client_fd);
            continue;
        }

        // Detach thread so resources are automatically released
        pthread_detach(tid);
    }

    close(server_fd);
    return 0;
}

