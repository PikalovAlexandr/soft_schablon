/**
 * @file scl3300.h
 * @brief Murata SCL3300-D01 — SPI0, CS=PA4
 */
#ifndef SCL3300_H
#define SCL3300_H

#include <stdint.h>

typedef struct {
    float angle_x_deg;
    float angle_y_deg;
    float angle_z_deg;
    uint8_t status;
} scl3300_data_t;

int scl3300_init(void);
int scl3300_read(scl3300_data_t *out);

#endif
