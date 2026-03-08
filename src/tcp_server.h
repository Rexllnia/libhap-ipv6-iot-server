#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>


#define PORT 9000
#define BUFFER_SIZE 13



typedef void (*user_callback_t)(const char *data, void *args);

typedef struct {
    int server_fd;
    int running;
    pthread_t thread;

    user_callback_t callback;
    void *callback_args;
} tcp_server_t;

typedef struct {
    int client_fd;
    struct sockaddr_in6 addr;
    user_callback_t callback;
    void *callback_args;
} client_context_t;

void tcp_server_start(tcp_server_t *server,
                      user_callback_t cb,
                      void *args);
void tcp_server_stop(tcp_server_t *server);