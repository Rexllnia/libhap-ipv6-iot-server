// udp_server.c
#include "udp_server.h"

/* ===================== 工具函数 ===================== */

static uint32_t read_be32(uint8_t *data) {
    return (data[0] << 24) |
           (data[1] << 16) |
           (data[2] << 8)  |
            data[3];
}

/* ===================== 主循环 ===================== */

void *udp_thread(void *arg) {
    udp_server_t *srv = (udp_server_t *)arg;

    printf("[UDP] Listening on port %d\n", srv->port);

    uint8_t buffer[MAX_PACKET];
    struct sockaddr_in6 client;
    socklen_t len = sizeof(client);

    while (srv->running) {
        int n = recvfrom(srv->sock, buffer, sizeof(buffer), 0,
                         (struct sockaddr *)&client, &len);

        if (n <= 0)
            continue;

        if (n < 12)
            continue;

        if (buffer[0] != 0xAA || buffer[1] != 0x55)
            continue;
        if (buffer[7] == TYPE_SERVER_LIGHT_CTL) 
            continue;
        if (buffer[7] == TYPE_SERVER_ACK) 
            continue;

        uint8_t msg_type = buffer[7];
        uint8_t led = buffer[2];
        uint32_t ts = read_be32(&buffer[3]);
        uint32_t sn = read_be32(&buffer[8]);

        uint8_t ip_index = ((uint8_t *)&client.sin_addr.s_addr)[3];

        pthread_mutex_lock(&srv->lock);

        if (msg_type == TYPE_DEVICE_INIT) {
            printf("msg_type == TYPE_DEVICE_INIT \n");
            srv->last_ts[ip_index] = 0;
            
        }
        printf("ip_index %d \n srv->last_ts[ip_index] %d\n",ip_index,srv->last_ts[ip_index]);
        if (ts <= srv->last_ts[ip_index]) {
            printf("[DROP] %s TS=%d (last=%d)\n",
                   inet_ntoa(client.sin_addr),
                   ts,
                   srv->last_ts[ip_index]);
            pthread_mutex_unlock(&srv->lock);
            continue;
        }
        printf("srv->last_ts[ip_index] = ts %d \n",ts);
        srv->last_ts[ip_index] = ts;

        pthread_mutex_unlock(&srv->lock);

        /* ====== 回调 ====== */
        if (srv->callback) {
            srv->callback(srv->param, msg_type, sn, led, ts);
        }
        printf("buf %d %d %d \n",buffer[11],buffer[10],buffer[9]);

        /* ====== ACK ====== */
        buffer[7] = TYPE_SERVER_ACK;
        sendto(srv->sock, buffer, n, 0,
               (struct sockaddr *)&client, len);
    }

    return NULL;
}

/* ===================== API ===================== */

int udp_server_start(udp_server_t *srv,
                     int port,
                     packet_callback_t cb,
                     void *param) {

    memset(srv, 0, sizeof(*srv));

    srv->port = port;
    srv->callback = cb;
    srv->param = param;
    srv->running = true;

    pthread_mutex_init(&srv->lock, NULL);

    srv->sock = socket(AF_INET6, SOCK_DGRAM, 0);
    if (srv->sock < 0) {
        perror("socket");
        return -1;
    }

    struct sockaddr_in6 addr;
    addr.sin6_family = AF_INET6;
    addr.sin6_port = htons(port);
    addr.sin6_addr = in6addr_any;

    if (bind(srv->sock, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("bind");
        return -1;
    }

    pthread_create(&srv->thread, NULL, udp_thread, srv);

    return 0;
}

void udp_server_stop(udp_server_t *srv) {
    srv->running = false;
    close(srv->sock);
    pthread_join(srv->thread, NULL);
    pthread_mutex_destroy(&srv->lock);
}

#define BROADCAST_IP "255.255.255.255"
#define PORT 12345

void send_udp_sub_net_broadcast(uint8_t value, uint32_t serial_number,char *broadcast_ip) 
{
    int sock;
    struct sockaddr_in6 addr;
    uint8_t packet[15];

    // 创建 socket
    sock = socket(AF_INET6, SOCK_DGRAM, 0);
    if (sock < 0) {
        perror("socket");
        return;
    }

    // 允许广播
    int broadcastEnable = 1;
    if (setsockopt(sock, SOL_SOCKET, SO_BROADCAST,
                   &broadcastEnable, sizeof(broadcastEnable)) < 0) {
        perror("setsockopt SO_BROADCAST");
        close(sock);
        return;
    }

    // 目标地址
    memset(&addr, 0, sizeof(addr));
    addr.sin6_family = AF_INET6;
    addr.sin6_port = htons(PORT);
    addr.sin6_addr = inet_addr(broadcast_ip);

    // 生成时间戳（毫秒 32bit）
    struct timespec tspec;
    clock_gettime(CLOCK_REALTIME, &tspec);
    uint32_t ts = (uint32_t)(
        ((uint64_t)tspec.tv_sec * 1000 +
         tspec.tv_nsec / 1000000) & 0xFFFFFFFF
    );

    // 构造数据包
    memset(packet, 0, sizeof(packet));

    packet[0] = 0xAA;
    packet[1] = 0x55;
    packet[2] = value;   // LED状态
    *(uint32_t *)&packet[3] = htonl(ts);  // 大端时间戳
    packet[7] = TYPE_SERVER_LIGHT_CTL;    // 控制命令
    *(uint32_t *)&packet[8] = htonl(serial_number); // 大端 SN
    packet[12] = 0xBE;
    packet[13] = 0xEF;
    packet[14] = 0xEE;

    // 发送
    ssize_t ret = sendto(sock, packet, sizeof(packet), 0,
                         (struct sockaddr *)&addr, sizeof(addr));

    if (ret < 0) {
        perror("sendto");
    } else {
        printf("UDP 广播发送：LED=%d TS=%u SN=%u\n",
               value, ts, serial_number);
    }

    close(sock);
}

void send_udp_broadcast(uint8_t value, uint32_t serial_number)
{
    send_udp_sub_net_broadcast(value,serial_number,"192.168.1.255");
    send_udp_sub_net_broadcast(value,serial_number,"192.168.3.255");
}