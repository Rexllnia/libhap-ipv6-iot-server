/*
 * MIT License
 *
 * Copyright (c) 2019 Andreas Smas
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.

 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */

#include <stdbool.h>
#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <signal.h>
#include <string.h>
#include <pthread.h>

#include <sys/queue.h>
#include "hap.h"
#include "udp_server.h"
#include "tcp_server.h"
#ifdef SPI_DEV
#include "spidev_util.h"
#endif

#include "json.h"
#include "ipv6_tcp_server.h"
#include "dev_tbl.h"

#define ACCESSORY_MANUFACTURER "Lonelycoder"
#define ACCESSORY_MODEL        "Model1"
#define ACCESSORY_VERSION      "1.0"
#define ACCESSORY_PASSWORD     "224-46-688"

pthread_mutex_t g_lock;


// Example to create a light-bulb accessory
static hap_service_t *test_hs;
static hap_status_t
lightbulb_set(void *opaque, bool on)
{
  printf("Light builb is %s\n", on ? "ON" : "OFF");

  return HAP_STATUS_OK;
}

static hap_status_t dimbulb_set(void *opaque,
                                         int V)
{
  device_t *iot_dev = opaque;
  ipv6_client_context_t *client_ctx;
  frame_t packet;

  client_ctx = (ipv6_client_context_t *)dev_get_client_ctx(iot_dev);
  memset(&packet,0,sizeof(frame_t));
  packet.msg_type = IOT_DEV_CTRL;
  packet.payload.state.value.brightness = V;
  print_ipv6(&client_ctx->addr);
  if (send(client_ctx->client_fd, &packet, sizeof(frame_t), 0) < 0) {
    perror("send");
  }
  return HAP_STATUS_OK;
}
static hap_accessory_t *
lightbulb_main(void)
{
  hap_accessory_t *ha =
    hap_accessory_create("Lightbulb", ACCESSORY_PASSWORD, "lightbuilb.cfg",
                         HAP_CAT_LIGHTING, ACCESSORY_MANUFACTURER,
                         ACCESSORY_MODEL, ACCESSORY_VERSION, NULL, NULL);

  hap_service_t *hs = hap_light_builb_create(NULL, lightbulb_set);
  hap_accessory_add_service(ha, hs, 1);
  return ha;
}




static hap_status_t
rgb_set(void *opaque, float r, float g, float b)
{
  return HAP_STATUS_OK;
}
static hap_status_t
lightbulb2_set(void *opaque, bool on)
{
  device_t *iot_dev = opaque;
  ipv6_client_context_t *client_ctx;
  frame_t packet;
  if (opaque != NULL) {
    printf("sn %u",dev_get_sn(iot_dev));
    if (dev_get_sn(iot_dev) == 1234) {
#ifdef SPI_DEV
        spidev_transfer_file("/home/orangepi/HackrfHomeKit/light1.bin");
        return HAP_STATUS_OK;
#endif
    } else {
      client_ctx = (ipv6_client_context_t *)dev_get_client_ctx(iot_dev);
      memset(&packet,0,sizeof(frame_t));
      packet.msg_type = IOT_DEV_CTRL;
      packet.payload.state.value.switch_on = on;
      print_ipv6(&client_ctx->addr);
      if (send(client_ctx->client_fd, &packet, sizeof(frame_t), 0) < 0) {
        perror("send");
      }
    }
  }
  return HAP_STATUS_OK;
}

static hap_accessory_t *
rgb_main(void)
{
  hap_accessory_t *ha =
    hap_accessory_create("RGB", ACCESSORY_PASSWORD, "rgb.cfg",
                         HAP_CAT_LIGHTING, ACCESSORY_MANUFACTURER,
                         ACCESSORY_MODEL, ACCESSORY_VERSION, NULL, NULL);

  hap_service_t *hs = hap_rgb_light_create(NULL, rgb_set);
  hap_accessory_add_service(ha, hs, 1);
  return ha;
}





typedef struct {
  char *name;
  char *manufacturer;
  char *sn;
  char *model;
  char *fw_revision;

} bridged_accessory_t;


static hap_characteristic_t
bridged_accessory_info_get(void *opaque, int index)
{
  bridged_accessory_t *ba = opaque;
  switch(index) {
  case 0: return hap_make_string_ro(HAP_CHARACTERISTIC_NAME,
                                    ba->name);
  case 1: return hap_make_string_ro(HAP_CHARACTERISTIC_MANUFACTURER,
                                    ba->manufacturer);
  case 2: return hap_make_string_ro(HAP_CHARACTERISTIC_SERIAL_NUMBER,
                                    ba->sn);
  case 3: return hap_make_string_ro(HAP_CHARACTERISTIC_MODEL,
                                    ba->model);
  case 4: return hap_make_string_ro(HAP_CHARACTERISTIC_FIRMWARE_REVISION,
                                    ba->fw_revision);
  case 5: return (hap_characteristic_t) {.type = HAP_CHARACTERISTIC_IDENTIFY,
      .perms = HAP_PERM_PW
  };
  default:
    return (hap_characteristic_t){};
  }
}


static void
bridged_accessory_info_fini(void *opaque)
{
  bridged_accessory_t *ba = opaque;
  free(ba->name);
  free(ba->manufacturer);
  free(ba->sn);
  free(ba->model);
  free(ba->fw_revision);
  free(ba);
}



static hap_service_t *
bridged_accessory_info_create(const char *name,
                              const char *manufacturer,
                              const char *sn,
                              const char *model,
                              const char *fw_revision)
{
  bridged_accessory_t *ba = calloc(1, sizeof(bridged_accessory_t));

  ba->name = strdup(name);
  ba->manufacturer = strdup(manufacturer);
  ba->sn = strdup(sn);
  ba->model = strdup(model);
  ba->fw_revision = strdup(fw_revision);

  return hap_service_create(ba, HAP_SERVICE_ACCESSORY_INFORMATION, 6,
                            bridged_accessory_info_get,
                            NULL, NULL, NULL,
                            bridged_accessory_info_fini);
}



#define SN_FILE "sn.dat"
int save_sn(uint32_t sn)
{
    FILE *fp = fopen(SN_FILE, "ab");  // 追加二进制
    if (!fp) {
        perror("fopen");
        return -1;
    }

    size_t written = fwrite(&sn, sizeof(uint32_t), 1, fp);
    fclose(fp);

    if (written != 1) {
        printf("write failed\n");
        return -1;
    }

    return 0;
}
static hap_accessory_t *ha;
// void iterate_sn_cb(uint32_t sn) {
//     struct device_info *dev_info;
    
//     dev_info=calloc(1,sizeof(struct device_info));
//     dev_info->sn = sn;
//     char name[128],sn_str[32];
//     memset(sn_str,0,sizeof(sn_str));
//     sprintf(sn_str,"%d",sn);
//     memset(name,0,sizeof(name));
//     sprintf(name,"esp%d",sn);
//     hap_accessory_add_service(ha,bridged_accessory_info_create(name,
//                                             "Lonelycoder",
//                                             sn_str,
//                                             "test",
//                                             "1.0"),sn);
//     dev_info->hs = hap_light_builb_create((void*)dev_info, lightbulb_set);
// }
// void iterate_sn(void (*callback)(uint32_t))
// {
//     FILE *fp = fopen(SN_FILE, "rb");
//     if (!fp) return;

//     uint32_t sn;
//     while (fread(&sn, sizeof(uint32_t), 1, fp) == 1) {
//         callback(sn);
//     }

//     fclose(fp);
// }

static hap_accessory_t *
bridge_main(void)
{
  ha =
    hap_accessory_create("Bridge", ACCESSORY_PASSWORD, "bridge.cfg",
                         HAP_CAT_BRIDGES, ACCESSORY_MANUFACTURER,
                         ACCESSORY_MODEL, ACCESSORY_VERSION, NULL, NULL);

  // Each accessory (identified by last argument to add service)
  // Needs to have its own accessory-info service
  // First the RGB light as #2
#ifdef SPI_DEV
  test_hs = bridged_accessory_info_create("RGB",
                                          "Lonelycoder",
                                          "1234",
                                          "test",
                                          "1.0");
  hap_accessory_add_service(ha,test_hs,2);
  device_t *iot_dev;
  iot_dev = dev_tbl_add(1234);
  dev_set_hs(iot_dev,test_hs);
  // ... And its actual service
  test_hs = hap_light_builb_create(iot_dev, lightbulb2_set);
  hap_accessory_add_service(ha,
                            test_hs,
                            2);


  // #3 is a regular light bulb

  hap_accessory_add_service(ha,
                            bridged_accessory_info_create("Lightbulb",
                                                          "Lonelycoder",
                                                          "0000",
                                                          "test",
                                                          "1.0"),
                            3);

  // ... Lightbulbs actual service

  hap_accessory_add_service(ha,
                            hap_light_builb_create(NULL, lightbulb_set),
                            3);
#else
  // test_hs = bridged_accessory_info_create("dim",
  //                                         "Lonelycoder",
  //                                         "2222",
  //                                         "test",
  //                                         "1.0");
  // hap_accessory_add_service(ha,test_hs,2);
  // device_t *iot_dev;
  // iot_dev = dev_tbl_add(2222);
  // dev_set_hs(iot_dev,test_hs);
  // // ... And its actual service
  // test_hs =  hap_dim_light_create(iot_dev, dimbulb_set);
  // hap_accessory_add_service(ha,
  //                           test_hs,
  //                           2);
#endif

                              
  return ha;
}







static void
help(void)
{
  printf("Usage: hap <MODE>\n");
  printf(" MODE:\n");
  printf("   light-bulb      On/Off light bulb\n");
  printf("   rgb             RGB/Multicolor light\n");
  printf("   bridge          Multifunction bridge\n");
}


static void
ctrlc(int sig)
{
  return;
}

void state_int_update(hap_service_t *hs,int val)
{
  hap_value_t v;
  printf("state_int_update val %d\n",val);
  pthread_mutex_lock(&g_lock);
  int *state = hap_service_state_recall(hs, sizeof(int));
  *state = val;
  v.type = HAP_INTEGER;
  v.integer = val;
  hap_service_notify(hs,1,
                    v, false);
  pthread_mutex_unlock(&g_lock);
}

void state_update(hap_service_t *hs,bool val)
{
  hap_value_t v;
  printf("state_update val %d\n",val);
  pthread_mutex_lock(&g_lock);
  bool *state = hap_service_state_recall(hs, sizeof(bool));
  *state = val;
  v.type = HAP_BOOLEAN;
  v.boolean = val;
  hap_service_notify(hs,0,
                    v, false);
  pthread_mutex_unlock(&g_lock);
}
void ipv6_tcp_server_cb(const char *data,void *ctx) 
{
  frame_t *packet = (frame_t *) data;
  char name[128],sn_str[32];
  memset(sn_str,0,sizeof(sn_str));
  sprintf(sn_str,"%d",packet->sn);
  memset(name,0,sizeof(name));

  char b0 = (packet->sn >> 24);
  char b1 = (packet->sn >> 16);
  char b2 = (packet->sn >> 8);
  char b3 =  packet->sn;
  
  sprintf(name,"ESP-%x%x%x%x",b0,b1,b2,b3);
  printf("name %s\n",name);
  printf("type %d\n",packet->msg_type);

  switch (packet->msg_type)
  {
  case IOT_DEV_REGISTER:
    static hap_service_t *hs;
    device_t * iot_dev;
    iot_dev = dev_tbl_get_by_sn(packet->sn);
    if (iot_dev != NULL) {  
      client_context_t *old_client_ctx;
      old_client_ctx = (client_context_t *) dev_get_client_ctx(iot_dev);
      close(old_client_ctx->client_fd);
      // free(old_client_ctx);
      dev_set_client_ctx(iot_dev,ctx);
    } else {
      iot_dev = dev_tbl_add(packet->sn);

      hs = bridged_accessory_info_create(name,
                                            "Lonelycoder",
                                            sn_str,
                                            "test",
                                            "1.0");
      hap_accessory_add_service(ha,hs,packet->sn);
      if (packet->payload.state.capability & CAP_BRIGHTNESS) {
        hs = hap_dim_light_create(iot_dev, dimbulb_set);
      } else {
        hs = hap_light_builb_create(iot_dev, lightbulb2_set);
      }
      hap_accessory_add_service(ha,
                              hs,
                              packet->sn);
      dev_set_client_ctx(iot_dev,ctx);
      dev_set_hs(iot_dev,hs);
    }
    state_update(hs,packet->payload.state.value.switch_on);
    break;
    case IOT_DEV_STATE:
    printf("IOT_DEV_STATE\n");
    iot_dev = dev_tbl_get_by_sn(packet->sn);
    if (iot_dev == NULL) {
      return;
    }
    hs = dev_get_service(iot_dev);
    if (packet->payload.state.capability & CAP_BRIGHTNESS) {
      state_update(hs,packet->payload.state.value.switch_on);
      state_int_update(hs,packet->payload.state.value.brightness);
    } else {
      state_update(hs,packet->payload.state.value.switch_on);

    }
    break;
  default:
    break;
  }
}

void default_callback(const char *data, void *args)
{
    struct json_token_t tokens[16]; // 足够存几个 token

    memset(tokens, 0, sizeof(tokens));
    printf("User callback received: %s\n", data);
    json_size_t num_tokens = json_parse(data, strlen(data), tokens, 16);
    if (num_tokens == 0) {
        printf("解析失败\n");
    }

    // tokens[0] 是最外层 object
    for (json_size_t i = 1; i < num_tokens; i++) {
        struct json_token_t *t = &tokens[i];

        // 获取 key
        const char *key = data + t->id;
        size_t key_len = t->id_length;

        // 获取 value
        const char *val = data + t->value;
        size_t val_len = t->value_length;

        printf("Token %zu: key='%.*s', value='%.*s'\n", i, (int)key_len, key, (int)val_len, val);
        pthread_mutex_lock(&g_lock);
        bool *state = hap_service_state_recall(test_hs, sizeof(bool));
        *state = !atoi(val);
        hap_value_t v;
        v.type = HAP_BOOLEAN;
        v.boolean = !atoi(val);
          hap_service_notify(test_hs,0,
                          v, false);
        pthread_mutex_unlock(&g_lock);
      }
}

udp_server_t udp_server;
tcp_server_t tcp_server;
ipv6_tcp_server_t ipv6_tcp_server;

/**
 *",
 */
int
main(int argc, char **argv)
{
  hap_accessory_t * ha;
  
  if(argc != 2) {
    help();
    return 1;
  }

  signal(SIGINT, ctrlc);

  if(!strcmp(argv[1], "light-bulb")) {
    ha = lightbulb_main();
  } else if(!strcmp(argv[1], "rgb")) {
    ha = rgb_main();
  } else if(!strcmp(argv[1], "bridge")) {
    ha = bridge_main();
  } else {
    help();
    return 1;
  }
  pthread_mutex_init(&g_lock, NULL);
  dev_tbl_init();
#ifdef SPI_DEV
  tcp_server_start(&tcp_server, default_callback, NULL);
#endif
  ipv6_tcp_server_start(&ipv6_tcp_server, ipv6_tcp_server_cb, NULL);

  // udp_server_start(&udp_server,12345,on_packet,NULL);

  hap_accessory_start(ha);
  pause();
  ipv6_tcp_server_stop(&ipv6_tcp_server);

  hap_accessory_destroy(ha);
#ifdef SPI_DEV
  tcp_server_stop(&tcp_server);
#endif
  return 0;
}
