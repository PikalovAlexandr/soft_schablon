/**
 * @file display_ch1115.c
 * @brief OLED CH1115 160x80 — целевая плата (P1)
 */
#if !defined(BOARD_LONGAN_NANO)

#include "drivers/display.h"
#include "drivers/display_font.h"
#include "board_pins.h"
#include "config.h"
#include "spi_bus.h"
#include "board_util.h"

#include "gd32vf103_spi.h"

#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#define DISP_WIDTH          160U
#define DISP_HEIGHT         80U
#define DISP_PAGES          (DISP_HEIGHT / 8U)
#define DISP_COL_BYTES      (DISP_WIDTH / 8U)

static uint8_t framebuffer[DISP_PAGES][DISP_COL_BYTES];

static void display_write_cmd(uint8_t cmd)
{
    spi0_set_prescale(SPI_PSC_8);
    gpio_bit_reset(DISP_DC_PORT, DISP_DC_PIN);
    gpio_cs_low(DISP_CS_PORT, DISP_CS_PIN);
    (void)spi0_transfer(cmd);
    gpio_cs_high(DISP_CS_PORT, DISP_CS_PIN);
}

static void display_write_data(const uint8_t *data, uint32_t len)
{
    uint32_t i;
    spi0_set_prescale(SPI_PSC_8);
    gpio_bit_set(DISP_DC_PORT, DISP_DC_PIN);
    gpio_cs_low(DISP_CS_PORT, DISP_CS_PIN);
    for (i = 0U; i < len; i++) {
        (void)spi0_transfer(data[i]);
    }
    gpio_cs_high(DISP_CS_PORT, DISP_CS_PIN);
}

static void display_set_page(uint8_t page)
{
    display_write_cmd((uint8_t)(0xB0U + page));
    display_write_cmd(0x00U);
    display_write_cmd(0x10U);
}

static const uint8_t *display_glyph(char c)
{
    return display_font_glyph(c);
}

static void display_flush_page(uint8_t page)
{
    display_set_page(page);
    display_write_data(framebuffer[page], DISP_COL_BYTES);
}

int display_init(void)
{
    static const uint8_t init_seq[] = {
        0xAE, 0x00, 0x10, 0x40, 0x81, 0xCF, 0xA1, 0xC8, 0xA6,
        0xA8, 0x4F, 0xD3, 0x00, 0xD5, 0x50, 0xD9, 0x22, 0xDA,
        0x12, 0xDB, 0x35, 0xAF
    };
    uint32_t i;

    spi0_init(SPI_PSC_8);

    gpio_bit_reset(DISP_RST_PORT, DISP_RST_PIN);
    board_delay_ms(10U);
    gpio_bit_set(DISP_RST_PORT, DISP_RST_PIN);
    board_delay_ms(10U);

    for (i = 0U; i < sizeof(init_seq); i++) {
        display_write_cmd(init_seq[i]);
    }

    display_clear();
    return 1;
}

void display_clear(void)
{
    uint8_t page;
    memset(framebuffer, 0, sizeof(framebuffer));
    for (page = 0U; page < DISP_PAGES; page++) {
        display_flush_page(page);
    }
}

void display_text(uint8_t row, const char *text)
{
    uint8_t page = row;
    uint16_t pen_x = 0U;
    uint8_t cx;
    uint8_t bit;

    if (page >= DISP_PAGES || text == NULL) {
        return;
    }

    memset(framebuffer[page], 0, DISP_COL_BYTES);

    while ((*text != '\0') && ((pen_x + DISPLAY_FONT_WIDTH) < DISP_WIDTH)) {
        const uint8_t *glyph = display_glyph(*text++);

        for (cx = 0U; cx < DISPLAY_FONT_WIDTH; cx++) {
            uint16_t px = (uint16_t)(pen_x + cx);
            uint8_t column = glyph[cx];

            for (bit = 0U; bit < 8U; bit++) {
                if ((column & (uint8_t)(1U << bit)) != 0U) {
                    uint8_t fb_col = (uint8_t)(px / 8U);
                    uint8_t fb_bit = (uint8_t)(7U - (px % 8U));
                    framebuffer[page][fb_col] |= (uint8_t)(1U << fb_bit);
                }
            }
        }
        pen_x = (uint16_t)(pen_x + 7U);
    }

    display_flush_page(page);
}

void display_boot_splash(void)
{
    display_clear();
    display_text(2U, "RZD - PTA");
}

void display_printf(uint8_t row, const char *fmt, ...)
{
    char line[32];
    va_list args;
    va_start(args, fmt);
  (void)vsnprintf(line, sizeof(line), fmt, args);
    va_end(args);
    display_text(row, line);
}

#endif /* !BOARD_LONGAN_NANO */
