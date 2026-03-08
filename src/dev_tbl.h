#ifndef DEV_TBL_H
#define DEV_TBL_H

#include <stdint.h>
#include <stdbool.h>
#include <netinet/in.h>

/* 不暴露内部结构 */
typedef struct device device_t;

/* 初始化 */
void dev_tbl_init(void);

/* 添加（sn 为主键，唯一） */
device_t *dev_tbl_add(uint32_t sn);

/* 主键查询 */
device_t* dev_tbl_get_by_sn(uint32_t sn);

/* 删除 */
bool dev_tbl_remove(uint32_t sn);

/* 遍历 */
void dev_tbl_foreach(void (*cb)(device_t *dev));

/* 只读访问接口 */
uint32_t dev_get_sn(const device_t *dev);
void*    dev_get_service(const device_t *dev);
void* dev_get_client_ctx(const device_t *dev);
void
dev_set_client_ctx(device_t *dev, void *ctx);
void dev_set_hs(struct device *dev, void *hs);

#endif