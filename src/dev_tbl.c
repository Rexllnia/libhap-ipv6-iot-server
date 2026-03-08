#include <sys/queue.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "dev_tbl.h"


/* ===== 内部结构（隐藏）===== */
struct device {
    LIST_ENTRY(device) link;

    uint32_t sn;  /* 主键 */
    void *ctx;
    void *hs;
};

/* ===== 单例链表 ===== */
LIST_HEAD(device_list, device);
static struct device_list g_devices;

/* ===== 初始化 ===== */
void dev_tbl_init(void)
{
    LIST_INIT(&g_devices);
}

/* ===== 主键查询 ===== */
device_t* dev_tbl_get_by_sn(uint32_t sn)
{
    struct device *it;
    printf("dev_tbl_get_by_sn \n");
    LIST_FOREACH(it, &g_devices, link) {
        if (it->sn == sn) {
                printf("dev_tbl_get_by_sn find \n");
                return it;
        }
    }
    printf("dev_tbl_get_by_sn end \n");

    return NULL;
}


void
dev_set_hs(struct device *dev, void *hs)
{
    if (!dev)
        return;

    dev->hs = hs;
}

/* ===== 添加（主键唯一） ===== */
struct device *
dev_tbl_add(uint32_t sn)
{
    if (dev_tbl_get_by_sn(sn))
        return NULL;

    struct device *dev = calloc(1, sizeof(struct device));
    if (!dev)
        return NULL;

    dev->sn = sn;

    LIST_INSERT_HEAD(&g_devices, dev, link);

    return dev;
}

/* ===== 删除 ===== */
bool dev_tbl_remove(uint32_t sn)
{
    struct device *it;

    LIST_FOREACH(it, &g_devices, link) {
        if (it->sn == sn) {
            LIST_REMOVE(it, link);
            free(it);
            return true;
        }
    }

    return false;
}

/* ===== 遍历 ===== */
void dev_tbl_foreach(void (*cb)(device_t *dev))
{
    struct device *it;

    LIST_FOREACH(it, &g_devices, link) {
        cb(it);
    }
}

/* ===== 只读访问接口 ===== */
uint32_t dev_get_sn(const device_t *dev)
{
    return dev->sn;
}

void* dev_get_service(const device_t *dev)
{
    return dev->hs;
}

void *
dev_get_client_ctx(const device_t *dev)
{
    return dev->ctx;
}

void
dev_set_client_ctx(device_t *dev, void *ctx)
{
    if (dev == NULL)
        return;

    dev->ctx = ctx;
}