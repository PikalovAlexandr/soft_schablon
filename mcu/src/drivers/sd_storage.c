#include "drivers/sd_storage.h"
#include "board_pins.h"
#include "config.h"
#include "spi_bus.h"
#include "board_util.h"

#include "gd32vf103_spi.h"

#include <stdio.h>
#include <string.h>

#define SD_CMD0           0U
#define SD_CMD8           8U
#define SD_CMD16          16U
#define SD_CMD17          17U
#define SD_CMD24          24U
#define SD_CMD55          55U
#define SD_CMD58          58U
#define SD_ACMD41         41U

#define SD_LOG_MAGIC      0x52444C47U /* "RZDL" */
#define SD_FW_MAGIC       0x525A4446U /* "RZDF" */
#define SD_LOG_BASE_SECTOR  4096U
#define SD_LOG_MAX_SECTORS  512U
#define SD_FW_META_SECTOR   2048U

typedef struct {
    uint32_t magic;
    uint32_t next_sector;
    uint32_t record_count;
    uint32_t reserved;
} sd_log_header_t;

typedef struct {
    uint32_t magic;
    uint32_t size_bytes;
    uint32_t crc32;
    uint32_t reserved;
} sd_fw_header_t;

static int sd_ready = 0;

static void sd_cs_low(void)
{
    gpio_cs_low(SD_CS_PORT, SD_CS_PIN);
}

static void sd_cs_high(void)
{
    gpio_cs_high(SD_CS_PORT, SD_CS_PIN);
}

static uint8_t sd_xfer(uint8_t value)
{
    return spi1_transfer(value);
}

static void sd_clock_idle(void)
{
    uint8_t i;
    sd_cs_high();
    for (i = 0U; i < 10U; i++) {
        (void)sd_xfer(0xFFU);
    }
}

static uint8_t sd_cmd(uint8_t cmd, uint32_t arg)
{
    uint8_t response;
    uint8_t retry;
    uint8_t crc = 0x01U;

    if (cmd == SD_CMD0) {
        crc = 0x95U;
    } else if (cmd == SD_CMD8) {
        crc = 0x87U;
    }

    sd_cs_low();
    sd_xfer((uint8_t)(0x40U | cmd));
    sd_xfer((uint8_t)(arg >> 24));
    sd_xfer((uint8_t)(arg >> 16));
    sd_xfer((uint8_t)(arg >> 8));
    sd_xfer((uint8_t)arg);
    sd_xfer(crc);

    retry = 10U;
    do {
        response = sd_xfer(0xFFU);
        retry--;
    } while ((response & 0x80U) != 0U && retry > 0U);

    return response;
}

static int sd_acmd41(void)
{
    uint16_t retry;
    if (sd_cmd(SD_CMD55, 0U) > 1U) {
        return 0;
    }
    sd_cmd(SD_ACMD41, 0x40000000U);
    sd_cs_high();
    sd_xfer(0xFFU);

    for (retry = 0U; retry < 1000U; retry++) {
        if (sd_cmd(SD_CMD55, 0U) > 1U) {
            return 0;
        }
        if (sd_cmd(SD_ACMD41, 0x40000000U) == 0U) {
            sd_cs_high();
            sd_xfer(0xFFU);
            return 1;
        }
        sd_cs_high();
        sd_xfer(0xFFU);
    }
    return 0;
}

static int sd_read_sector(uint32_t sector, uint8_t *buf)
{
    uint16_t i;
    uint16_t timeout;

    if (sd_cmd(SD_CMD17, sector) != 0U) {
        sd_cs_high();
        return 0;
    }

    timeout = 10000U;
    while (sd_xfer(0xFFU) != 0xFEU) {
        if (--timeout == 0U) {
            sd_cs_high();
            return 0;
        }
    }

    for (i = 0U; i < 512U; i++) {
        buf[i] = sd_xfer(0xFFU);
    }
    (void)sd_xfer(0xFFU);
    (void)sd_xfer(0xFFU);
    sd_cs_high();
    return 1;
}

static int sd_write_sector(uint32_t sector, const uint8_t *buf)
{
    uint16_t i;

    if (sd_cmd(SD_CMD24, sector) != 0U) {
        sd_cs_high();
        return 0;
    }

    sd_xfer(0xFFU);
    sd_xfer(0xFEU);
    for (i = 0U; i < 512U; i++) {
        sd_xfer(buf[i]);
    }
    sd_xfer(0xFFU);
    sd_xfer(0xFFU);

    if ((sd_xfer(0xFFU) & 0x1FU) != 0x05U) {
        sd_cs_high();
        return 0;
    }

    sd_cs_high();
    return 1;
}

int sd_init(void)
{
    uint8_t response;

    spi1_init(SPI_PSC_128);
    sd_clock_idle();
    board_delay_ms(10U);

    response = sd_cmd(SD_CMD0, 0U);
    sd_cs_high();
    sd_xfer(0xFFU);
    if (response != 0x01U) {
        sd_ready = 0;
        return 0;
    }

    response = sd_cmd(SD_CMD8, 0x000001AAU);
    sd_cs_high();
    sd_xfer(0xFFU);
    if (response == 0x01U) {
        (void)sd_xfer(0xFFU);
        (void)sd_xfer(0xFFU);
        (void)sd_xfer(0xFFU);
        (void)sd_xfer(0xFFU);
        if (!sd_acmd41()) {
            sd_ready = 0;
            return 0;
        }
    } else {
        sd_ready = 0;
        return 0;
    }

    (void)sd_cmd(SD_CMD58, 0U);
    sd_cs_high();
    sd_xfer(0xFFU);

    (void)sd_cmd(SD_CMD16, 512U);
    sd_cs_high();
    sd_xfer(0xFFU);

    sd_ready = 1;
    return 1;
}

static int sd_log_read_header(sd_log_header_t *hdr)
{
    uint8_t sector[512];

    if (!sd_read_sector(SD_LOG_BASE_SECTOR, sector)) {
        return 0;
    }
    memcpy(hdr, sector, sizeof(*hdr));
    return hdr->magic == SD_LOG_MAGIC;
}

static int sd_log_write_header(const sd_log_header_t *hdr)
{
    uint8_t sector[512];
    memset(sector, 0, sizeof(sector));
    memcpy(sector, hdr, sizeof(*hdr));
    return sd_write_sector(SD_LOG_BASE_SECTOR, sector);
}

int sd_log_measurement(float ktr_mm, float bat_pct, float ax, float ay, float az)
{
    sd_log_header_t hdr;
    uint8_t sector[512];
    uint32_t target_sector;
    int written;

    if (!sd_ready) {
        return 0;
    }

    if (!sd_log_read_header(&hdr)) {
        hdr.magic = SD_LOG_MAGIC;
        hdr.next_sector = SD_LOG_BASE_SECTOR + 1U;
        hdr.record_count = 0U;
        hdr.reserved = 0U;
        if (!sd_log_write_header(&hdr)) {
            return 0;
        }
    }

    target_sector = hdr.next_sector;
    if (target_sector >= (SD_LOG_BASE_SECTOR + SD_LOG_MAX_SECTORS)) {
        target_sector = SD_LOG_BASE_SECTOR + 1U;
    }

    memset(sector, 0, sizeof(sector));
    written = snprintf((char *)sector, sizeof(sector),
                       "KTR=%.2f;BAT=%.1f;AX=%.2f;AY=%.2f;AZ=%.2f\r\n",
                       ktr_mm, bat_pct, ax, ay, az);
    if (written <= 0) {
        return 0;
    }

    if (!sd_write_sector(target_sector, sector)) {
        return 0;
    }

    hdr.next_sector = target_sector + 1U;
    hdr.record_count++;
    return sd_log_write_header(&hdr);
}

int sd_firmware_update_available(void)
{
    sd_fw_header_t hdr;
    uint8_t sector[512];

    if (!sd_ready) {
        return 0;
    }

    if (!sd_read_sector(SD_FW_META_SECTOR, sector)) {
        return 0;
    }

    memcpy(&hdr, sector, sizeof(hdr));
    return (hdr.magic == SD_FW_MAGIC) && (hdr.size_bytes > 0U) && (hdr.size_bytes < (512U * 256U));
}
