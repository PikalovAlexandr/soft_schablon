#include "drivers/scl3300.h"
#include "board_pins.h"
#include "config.h"
#include "spi_bus.h"
#include "board_util.h"

#include "gd32vf103_spi.h"

#define SCL3300_CMD_READ_STATUS     0x180000E5U
#define SCL3300_CMD_ENABLE_ANGLE    0xB0001F6FU
#define SCL3300_CMD_MODE4           0xB4000338U
#define SCL3300_CMD_READ_ANG_X      0x240000C7U
#define SCL3300_CMD_READ_ANG_Y      0x280000CDU
#define SCL3300_CMD_READ_ANG_Z      0x2C0000CBU

#define SCL3300_RS_NORMAL           0x01U
#define SCL3300_CS_DELAY_US         12U

static uint8_t scl3300_crc8_bit(uint8_t bit_value, uint8_t crc)
{
    uint8_t temp = (uint8_t)(crc & 0x80U);
    if (bit_value != 0U) {
        temp ^= 0x80U;
    }
    crc <<= 1;
    if (temp > 0U) {
        crc ^= 0x1DU;
    }
    return crc;
}

static uint8_t scl3300_crc32(uint32_t data)
{
    int8_t bit_index;
    uint8_t crc = 0xFFU;

    for (bit_index = 31; bit_index > 7; bit_index--) {
        uint8_t bit_value = (uint8_t)((data >> (uint32_t)bit_index) & 0x01U);
        crc = scl3300_crc8_bit(bit_value, crc);
    }
    return (uint8_t)~crc;
}

static uint32_t scl3300_transfer(uint32_t request)
{
    uint8_t tx[4];
    uint8_t rx[4];
    uint32_t i;
    uint32_t response = 0U;

    tx[0] = (uint8_t)((request >> 24) & 0xFFU);
    tx[1] = (uint8_t)((request >> 16) & 0xFFU);
    tx[2] = (uint8_t)((request >> 8) & 0xFFU);
    tx[3] = (uint8_t)(request & 0xFFU);

    gpio_cs_low(SCL3300_CS_PORT, SCL3300_CS_PIN);
    for (i = 0U; i < 4U; i++) {
        rx[i] = spi0_transfer(tx[i]);
    }
    gpio_cs_high(SCL3300_CS_PORT, SCL3300_CS_PIN);
    board_delay_us(SCL3300_CS_DELAY_US);

    response = ((uint32_t)rx[0] << 24) |
                 ((uint32_t)rx[1] << 16) |
                 ((uint32_t)rx[2] << 8) |
                 (uint32_t)rx[3];
    return response;
}

static int scl3300_parse_response(uint32_t response, int16_t *value, uint8_t *status)
{
    uint8_t crc_rx = (uint8_t)(response & 0xFFU);
    uint8_t crc_calc = scl3300_crc32(response & 0xFFFFFF00U);

    if (crc_rx != crc_calc) {
        return 0;
    }

    *status = (uint8_t)((response >> 24) & 0x03U);
    *value = (int16_t)((response >> 8) & 0xFFFFU);
    return 1;
}

static float scl3300_angle_to_deg(int16_t raw)
{
    return ((float)raw / 16384.0f) * 90.0f;
}

static uint32_t scl3300_exchange(uint32_t request, int16_t *value, uint8_t *status)
{
    uint32_t response = scl3300_transfer(request);
    if ((value != NULL) && (status != NULL)) {
        (void)scl3300_parse_response(response, value, status);
    }
    return response;
}

int scl3300_init(void)
{
    uint8_t status = 0U;
    int16_t dummy = 0;

    spi0_init(SPI_PSC_64);
    board_delay_ms(15U);

    (void)scl3300_exchange(SCL3300_CMD_MODE4, NULL, NULL);
    board_delay_ms(5U);

    (void)scl3300_exchange(SCL3300_CMD_READ_STATUS, &dummy, &status);
    (void)scl3300_exchange(SCL3300_CMD_READ_STATUS, &dummy, &status);
    (void)scl3300_exchange(SCL3300_CMD_READ_STATUS, &dummy, &status);

    if (status != SCL3300_RS_NORMAL) {
        return 0;
    }

    (void)scl3300_exchange(SCL3300_CMD_ENABLE_ANGLE, NULL, NULL);
    board_delay_ms(5U);

    (void)scl3300_exchange(SCL3300_CMD_READ_ANG_X, &dummy, &status);
    return 1;
}

int scl3300_read(scl3300_data_t *out)
{
    int16_t raw_x = 0;
    int16_t raw_y = 0;
    int16_t raw_z = 0;
    uint8_t status = 0U;

    if (out == NULL) {
        return 0;
    }

    spi0_set_prescale(SPI_PSC_64);

    (void)scl3300_exchange(SCL3300_CMD_READ_ANG_X, &raw_x, &status);
    (void)scl3300_exchange(SCL3300_CMD_READ_ANG_Y, &raw_y, &status);
    (void)scl3300_exchange(SCL3300_CMD_READ_ANG_Z, &raw_z, &status);

    out->angle_x_deg = scl3300_angle_to_deg(raw_x);
    out->angle_y_deg = scl3300_angle_to_deg(raw_y);
    out->angle_z_deg = scl3300_angle_to_deg(raw_z);
    out->status = status;

    return (status == SCL3300_RS_NORMAL) ? 1 : 0;
}
