/**
 * @file sd_storage.h
 * @brief microSD на SPI1: лог измерений и проверка firmware.bin
 */
#ifndef SD_STORAGE_H
#define SD_STORAGE_H

#include <stdint.h>

int sd_init(void);
int sd_log_measurement(float ktr_mm, float bat_pct,
                       float ax, float ay, float az);
int sd_firmware_update_available(void);

#endif
