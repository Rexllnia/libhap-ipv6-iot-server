#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <pthread.h>

#define MAX_PACKET 1024

typedef enum {
    TYPE_SERVER_LIGHT_CTL = 0,
    TYPE_DEVICE_INIT = 1,
    TYPE_SERVER_ACK = 3,
    TYPE_DEVICE_REPORT = 4,
} Type;

typedef void (*packet_callback_t)(void *param,
                                  uint8_t msg_type,
                                  uint32_t sn,
                                  uint8_t led,
                                  uint32_t ts);

typedef struct {
    int sock;
    int port;
    bool running;
    pthread_t thread;
    packet_callback_t callback;
    void *param;

    uint32_t last_ts[256]; // 简单按IP最后一字节索引
    pthread_mutex_t lock;
} udp_server_t;

int udp_server_start(udp_server_t *srv,
                     int port,
                     packet_callback_t cb,
                     void *param);

void udp_server_stop(udp_server_t *srv);


void send_udp_broadcast(uint8_t value, uint32_t serial_number);