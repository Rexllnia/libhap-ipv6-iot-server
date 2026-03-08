



#include "tcp_server.h"
/* ================= 客户端线程 ================= */
static void *handle_client(void *arg)
{
    client_context_t *ctx = (client_context_t *)arg;
    char buffer[BUFFER_SIZE + 1];

    char ipstr[INET6_ADDRSTRLEN];
    inet_ntop(AF_INET6, &ctx->addr.sin6_addr, ipstr, sizeof(ipstr));

    printf("[TCP] client connected: [%s]:%d\n",
           ipstr, ntohs(ctx->addr.sin6_port));

    while (1) {
        ssize_t len = recv(ctx->client_fd, buffer, BUFFER_SIZE, 0);
        if (len <= 0) {
            printf("len < 0 \n");
            break;
        }
            
        buffer[len] = '\0';

        printf("[%s] %s\n", ipstr, buffer);

        if (ctx->callback)
            ctx->callback(buffer, ctx->callback_args);
    }

    close(ctx->client_fd);
    printf("[TCP] client closed: [%s]\n", ipstr);

    free(ctx);
    return NULL;
}

void *tcp_server_thread(void *arg)
{
    tcp_server_t *server = (tcp_server_t *)arg;

    struct sockaddr_in6 server_addr;

    server->server_fd = socket(AF_INET6, SOCK_STREAM, 0);
    if (server->server_fd < 0) {
        perror("socket");
        return NULL;
    }

    int opt = 1;
    setsockopt(server->server_fd, SOL_SOCKET,
               SO_REUSEADDR, &opt, sizeof(opt));

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin6_family = AF_INET6;
    server_addr.sin6_addr = in6addr_any;
    server_addr.sin6_port = htons(PORT);

    if (bind(server->server_fd,
             (struct sockaddr *)&server_addr,
             sizeof(server_addr)) < 0) {
        perror("bind");
        return NULL;
    }

    if (listen(server->server_fd, 5) < 0) {
        perror("listen");
        return NULL;
    }

    printf("[TCP] listening on [::]:%d\n", PORT);

    while (server->running) {
        struct sockaddr_in6 client_addr;
        socklen_t len = sizeof(client_addr);

        int client_fd = accept(server->server_fd,
                               (struct sockaddr *)&client_addr,
                               &len);

        if (client_fd < 0) {
            if (!server->running)
                break;
            perror("accept");
            continue;
        }

        client_context_t *ctx = malloc(sizeof(client_context_t));
        ctx->client_fd = client_fd;
        ctx->addr = client_addr;
        ctx->callback = server->callback;
        ctx->callback_args = server->callback_args;

        pthread_t tid;
        pthread_create(&tid, NULL, handle_client, ctx);
        pthread_detach(tid);
    }

    close(server->server_fd);
    return NULL;
}
void tcp_server_start(tcp_server_t *server,
                      user_callback_t cb,
                      void *args)
{
    server->callback = cb;
    server->callback_args = args;
    server->running = 1;

    pthread_create(&server->thread,
                   NULL,
                   tcp_server_thread,
                   server);
}


void tcp_server_stop(tcp_server_t *server)
{
    if (!server->running)
        return;

    server->running = 0;

    // 关键：打断 accept()
    shutdown(server->server_fd, SHUT_RDWR);
    close(server->server_fd);

    // 等待服务器线程结束
    pthread_join(server->thread, NULL);
}