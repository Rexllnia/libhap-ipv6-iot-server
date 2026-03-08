#ifndef IPV6_TCP_SERVER_H
#define IPV6_TCP_SERVER_H
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include "dev_tbl.h"

#define ESP_PORT 12345
#define BUFFER_SIZE 13

#define CAP_BRIGHTNESS  (1 << 0)
#define CAP_RGB         (1 << 1)

enum {
    IOT_DEV_REGISTER,
    IOT_DEV_STATE,
    IOT_DEV_CTRL,
    IOT_DEV_CONFIRM
};

typedef void (*user_callback_t)(const char *data,
                                 void *ctx);

// 3️⃣ 结构体真正定义
typedef struct {
    int client_fd;
    struct sockaddr_in6 addr;
    user_callback_t callback;
    void *callback_args;
} ipv6_client_context_t ;

typedef struct {
    int server_fd;
    int running;
    pthread_t thread;

    user_callback_t callback;
    void *callback_args;
} ipv6_tcp_server_t;

typedef struct {
    uint8_t  msg_type;     // REGISTER / STATE / CTRL / CONFIRM
    uint32_t  sn;    // 设备SN
     union {
        struct {
            uint32_t capability;   // 能力位图
            union {
                uint8_t switch_on;      // 开关模式
                uint8_t brightness;     // 亮度模式
                struct {
                    uint8_t r;
                    uint8_t g;
                    uint8_t b;
                } rgb;                  // RGB模式
            } value;
        } state;
        struct {
            uint8_t reserved[24];
        } confirm;
    } payload;
} frame_t;

void ipv6_tcp_server_start(ipv6_tcp_server_t *server,
                      user_callback_t cb,
                      void *args);
void ipv6_tcp_server_stop(ipv6_tcp_server_t *server);

void print_ipv6(struct sockaddr_in6 *addr);
#endif