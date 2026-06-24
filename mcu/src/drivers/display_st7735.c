/**
 * @file display_st7735.c
 * @brief ST7735S 160x80 — Jessinie / Sipeed Longan Nano (INITR_MINI160x80_PLUGIN)
 */
#if defined(BOARD_LONGAN_NANO)

#include "drivers/display.h"
#include "drivers/display_font.h"
#include "board_pins.h"
#include "config.h"
#include "spi_bus.h"
#include "board_util.h"

#include "gd32vf103_spi.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#define DISP_WIDTH          160U
#define DISP_HEIGHT         80U

#define ST77XX_SWRESET      0x01U
#define ST77XX_SLPOUT       0x11U
#define ST77XX_NORON        0x13U
#define ST77XX_INVON        0x21U
#define ST77XX_DISPON       0x29U
#define ST77XX_CASET        0x2AU
#define ST77XX_RASET        0x2BU
#define ST77XX_RAMWR        0x2CU
#define ST77XX_COLMOD       0x3AU
#define ST77XX_MADCTL       0x36U
#define ST7735_FRMCTR1      0xB1U
#define ST7735_FRMCTR2      0xB2U
#define ST7735_FRMCTR3      0xB3U
#define ST7735_INVCTR       0xB4U
#define ST7735_PWCTR1       0xC0U
#define ST7735_PWCTR2       0xC1U
#define ST7735_PWCTR3       0xC2U
#define ST7735_PWCTR4       0xC3U
#define ST7735_PWCTR5       0xC4U
#define ST7735_VMCTR1       0xC5U
#define ST7735_GMCTRP1      0xE0U
#define ST7735_GMCTRN1      0xE1U

#define ST77XX_MADCTL_MY    0x80U
#define ST77XX_MADCTL_MX    0x40U
#define ST77XX_MADCTL_MV    0x20U
#define ST7735_MADCTL_BGR   0x08U

#define COLOR_BLACK         0x0000U
#define COLOR_WHITE         0xFFFFU

#define DISP_SPI_PRESCALE   SPI_PSC_8
#define FONT_SCALE          2U
#define FONT_STRIDE         (7U * FONT_SCALE)
#define FONT_BAND_H         (DISPLAY_FONT_HEIGHT * FONT_SCALE)
#define TEXT_ROW_STEP       20U

static uint16_t display_rowbuf[DISP_WIDTH * FONT_BAND_H];

static void display_blit_rgb565(uint16_t x, uint16_t y, uint16_t w, uint16_t h,
                                const uint16_t *pixels);

static void display_rowbuf_clear(uint16_t band_w)
{
    uint32_t i;
    uint32_t count = (uint32_t)band_w * (uint32_t)FONT_BAND_H;

    for (i = 0U; i < count; i++) {
        display_rowbuf[i] = COLOR_BLACK;
    }
}

static void display_rowbuf_put_pixel(uint16_t band_w, uint16_t x, uint16_t y, uint16_t color)
{
    if ((x < band_w) && (y < FONT_BAND_H)) {
        display_rowbuf[(uint32_t)y * (uint32_t)band_w + (uint32_t)x] = color;
    }
}

static void display_rowbuf_draw_glyph(uint16_t band_w, uint16_t pen_x, const uint8_t *glyph,
                                      uint16_t color)
{
    uint8_t cx;
    uint8_t bit;
    uint8_t sx;
    uint8_t sy;

    for (cx = 0U; cx < DISPLAY_FONT_WIDTH; cx++) {
        uint8_t column = glyph[cx];

        for (bit = 0U; bit < DISPLAY_FONT_HEIGHT; bit++) {
            if ((column & (uint8_t)(1U << bit)) == 0U) {
                continue;
            }
            for (sy = 0U; sy < FONT_SCALE; sy++) {
                for (sx = 0U; sx < FONT_SCALE; sx++) {
                    display_rowbuf_put_pixel(band_w,
                                             (uint16_t)(pen_x + (uint16_t)cx * FONT_SCALE + sx),
                                             (uint16_t)((uint16_t)bit * FONT_SCALE + sy),
                                             color);
                }
            }
        }
    }
}

static uint16_t display_string_width(const char *text)
{
    uint16_t len = 0U;

    if (text == NULL) {
        return 0U;
    }
    while ((text[len] != '\0') && (len < 32U)) {
        len++;
    }
    return (uint16_t)(len * FONT_STRIDE);
}

static uint16_t display_draw_string(uint16_t x, uint16_t y, const char *text, uint16_t color)
{
    uint16_t pen_x = 0U;
    uint16_t text_w;

    if ((text == NULL) || (y >= DISP_HEIGHT) || (text[0] == '\0')) {
        return x;
    }

    text_w = display_string_width(text);
    if ((x + text_w) > DISP_WIDTH) {
        return x;
    }

    display_rowbuf_clear(text_w);

    while ((*text != '\0') && ((pen_x + (DISPLAY_FONT_WIDTH * FONT_SCALE)) <= text_w)) {
        display_rowbuf_draw_glyph(text_w, pen_x, display_font_glyph(*text++), color);
        pen_x = (uint16_t)(pen_x + FONT_STRIDE);
    }

    display_blit_rgb565(x, y, text_w, FONT_BAND_H, display_rowbuf);
    return (uint16_t)(x + text_w);
}

static void display_write_cmd(uint8_t cmd)
{
    gpio_bit_reset(DISP_DC_PORT, DISP_DC_PIN);
    gpio_cs_low(DISP_CS_PORT, DISP_CS_PIN);
    (void)spi0_transfer(cmd);
    gpio_cs_high(DISP_CS_PORT, DISP_CS_PIN);
}

static void display_write_data(const uint8_t *data, uint32_t len)
{
    uint32_t i;

    gpio_bit_set(DISP_DC_PORT, DISP_DC_PIN);
    gpio_cs_low(DISP_CS_PORT, DISP_CS_PIN);
    for (i = 0U; i < len; i++) {
        (void)spi0_transfer(data[i]);
    }
    gpio_cs_high(DISP_CS_PORT, DISP_CS_PIN);
}

static void display_write_cmd_data(uint8_t cmd, const uint8_t *data, uint32_t len)
{
    display_write_cmd(cmd);
    if ((data != NULL) && (len > 0U)) {
        display_write_data(data, len);
    }
}

static void display_set_window(uint16_t x, uint16_t y, uint16_t w, uint16_t h)
{
    uint16_t x0 = (uint16_t)(x + ST7735_OFFSET_X);
    uint16_t y0 = (uint16_t)(y + ST7735_OFFSET_Y);
    uint16_t x1 = (uint16_t)(x0 + w - 1U);
    uint16_t y1 = (uint16_t)(y0 + h - 1U);
    uint8_t buf[4];

    buf[0] = (uint8_t)(x0 >> 8);
    buf[1] = (uint8_t)(x0 & 0xFFU);
    buf[2] = (uint8_t)(x1 >> 8);
    buf[3] = (uint8_t)(x1 & 0xFFU);
    display_write_cmd_data(ST77XX_CASET, buf, 4U);

    buf[0] = (uint8_t)(y0 >> 8);
    buf[1] = (uint8_t)(y0 & 0xFFU);
    buf[2] = (uint8_t)(y1 >> 8);
    buf[3] = (uint8_t)(y1 & 0xFFU);
    display_write_cmd_data(ST77XX_RASET, buf, 4U);
    display_write_cmd(ST77XX_RAMWR);
}

static void display_blit_rgb565(uint16_t x, uint16_t y, uint16_t w, uint16_t h,
                                const uint16_t *pixels)
{
    uint32_t count = (uint32_t)w * (uint32_t)h;
    uint32_t i;

    if (pixels == NULL) {
        return;
    }

    display_set_window(x, y, w, h);
    gpio_bit_set(DISP_DC_PORT, DISP_DC_PIN);
    gpio_cs_low(DISP_CS_PORT, DISP_CS_PIN);
    for (i = 0U; i < count; i++) {
        uint16_t color = pixels[i];
        (void)spi0_transfer((uint8_t)(color >> 8));
        (void)spi0_transfer((uint8_t)(color & 0xFFU));
    }
    gpio_cs_high(DISP_CS_PORT, DISP_CS_PIN);
}

static void display_fill(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color)
{
    static uint16_t chunk[64];
    uint32_t count = (uint32_t)w * (uint32_t)h;
    uint32_t sent = 0U;
    uint32_t n;
    uint32_t i;

    for (i = 0U; i < (sizeof(chunk) / sizeof(chunk[0])); i++) {
        chunk[i] = color;
    }

    display_set_window(x, y, w, h);
    gpio_bit_set(DISP_DC_PORT, DISP_DC_PIN);
    gpio_cs_low(DISP_CS_PORT, DISP_CS_PIN);

    while (sent < count) {
        n = count - sent;
        if (n > (sizeof(chunk) / sizeof(chunk[0]))) {
            n = (sizeof(chunk) / sizeof(chunk[0]));
        }
        for (i = 0U; i < n; i++) {
            uint16_t c = chunk[i];
            (void)spi0_transfer((uint8_t)(c >> 8));
            (void)spi0_transfer((uint8_t)(c & 0xFFU));
        }
        sent += n;
    }

    gpio_cs_high(DISP_CS_PORT, DISP_CS_PIN);
}

static void display_hw_reset(void)
{
    gpio_bit_reset(DISP_RST_PORT, DISP_RST_PIN);
    board_delay_ms(20U);
    gpio_bit_set(DISP_RST_PORT, DISP_RST_PIN);
    board_delay_ms(120U);
}

/* Adafruit INITR_MINI160x80_PLUGIN + rotation 1 (Jessinie / Longan FPC) */
static void display_st7735_init_sequence(void)
{
    static const uint8_t frmctr1[] = {0x01, 0x2C, 0x2D};
    static const uint8_t frmctr2[] = {0x01, 0x2C, 0x2D};
    static const uint8_t frmctr3[] = {0x01, 0x2C, 0x2D, 0x01, 0x2C, 0x2D};
    static const uint8_t invctr[] = {0x07};
    static const uint8_t pwctr1[] = {0xA2, 0x02, 0x84};
    static const uint8_t pwctr2[] = {0xC5};
    static const uint8_t pwctr3[] = {0x0A, 0x00};
    static const uint8_t pwctr4[] = {0x8A, 0x2A};
    static const uint8_t pwctr5[] = {0x8A, 0xEE};
    static const uint8_t vmctr1[] = {0x0E};
    static const uint8_t madctl_r1[] = {
        (uint8_t)(ST77XX_MADCTL_MY | ST77XX_MADCTL_MV | ST7735_MADCTL_BGR)
    };
    static const uint8_t colmod[] = {0x05};
    static const uint8_t caset[] = {0x00, 0x00, 0x00, 0x4F};
    static const uint8_t raset[] = {0x00, 0x00, 0x00, 0x9F};
    static const uint8_t gmctrp1[] = {
        0x02, 0x1C, 0x07, 0x12, 0x37, 0x32, 0x29, 0x2D,
        0x29, 0x25, 0x2B, 0x39, 0x00, 0x01, 0x03, 0x10
    };
    static const uint8_t gmctrn1[] = {
        0x03, 0x1D, 0x07, 0x06, 0x2E, 0x2C, 0x29, 0x2D,
        0x2E, 0x2E, 0x37, 0x3F, 0x00, 0x00, 0x02, 0x10
    };

    display_write_cmd(ST77XX_SWRESET);
    board_delay_ms(150U);
    display_write_cmd(ST77XX_SLPOUT);
    board_delay_ms(120U);

    display_write_cmd_data(ST7735_FRMCTR1, frmctr1, sizeof(frmctr1));
    display_write_cmd_data(ST7735_FRMCTR2, frmctr2, sizeof(frmctr2));
    display_write_cmd_data(ST7735_FRMCTR3, frmctr3, sizeof(frmctr3));
    display_write_cmd_data(ST7735_INVCTR, invctr, sizeof(invctr));
    display_write_cmd_data(ST7735_PWCTR1, pwctr1, sizeof(pwctr1));
    display_write_cmd_data(ST7735_PWCTR2, pwctr2, sizeof(pwctr2));
    display_write_cmd_data(ST7735_PWCTR3, pwctr3, sizeof(pwctr3));
    display_write_cmd_data(ST7735_PWCTR4, pwctr4, sizeof(pwctr4));
    display_write_cmd_data(ST7735_PWCTR5, pwctr5, sizeof(pwctr5));
    display_write_cmd_data(ST7735_VMCTR1, vmctr1, sizeof(vmctr1));
    display_write_cmd(ST77XX_INVON);
    display_write_cmd_data(ST77XX_CASET, caset, sizeof(caset));
    display_write_cmd_data(ST77XX_RASET, raset, sizeof(raset));
    display_write_cmd_data(ST7735_GMCTRP1, gmctrp1, sizeof(gmctrp1));
    display_write_cmd_data(ST7735_GMCTRN1, gmctrn1, sizeof(gmctrn1));
    display_write_cmd(ST77XX_NORON);
    board_delay_ms(10U);
    display_write_cmd(ST77XX_DISPON);
    board_delay_ms(100U);
    display_write_cmd_data(ST77XX_MADCTL, madctl_r1, sizeof(madctl_r1));
    display_write_cmd_data(ST77XX_COLMOD, colmod, sizeof(colmod));
}

int display_init(void)
{
    spi0_init(DISP_SPI_PRESCALE);
    display_hw_reset();
    display_st7735_init_sequence();
    display_clear();
    return 1;
}

void display_clear(void)
{
    display_fill(0U, 0U, DISP_WIDTH, DISP_HEIGHT, COLOR_BLACK);
}

void display_boot_splash(void)
{
    uint16_t x;
    const uint16_t y = (uint16_t)((DISP_HEIGHT - FONT_BAND_H) / 2U);
    const uint16_t total_w = display_string_width("RZD - PTA");

    display_clear();
    x = (uint16_t)((DISP_WIDTH - total_w) / 2U);
    x = display_draw_string(x, y, "RZD", DISPLAY_COLOR_RED);
    x = display_draw_string(x, y, " - ", DISPLAY_COLOR_WHITE);
    (void)display_draw_string(x, y, "PTA", DISPLAY_COLOR_BLUE);
}

void display_text(uint8_t row, const char *text)
{
    uint16_t y = (uint16_t)((row / 2U) * TEXT_ROW_STEP);
    uint16_t pen_x = 0U;

    if ((row >= 10U) || (text == NULL) || ((y + FONT_BAND_H) > DISP_HEIGHT)) {
        return;
    }

    display_rowbuf_clear(DISP_WIDTH);

    while ((*text != '\0') && ((pen_x + (DISPLAY_FONT_WIDTH * FONT_SCALE)) <= DISP_WIDTH)) {
        display_rowbuf_draw_glyph(DISP_WIDTH, pen_x, display_font_glyph(*text++), COLOR_WHITE);
        pen_x = (uint16_t)(pen_x + FONT_STRIDE);
    }

    display_blit_rgb565(0U, y, DISP_WIDTH, FONT_BAND_H, display_rowbuf);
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

#endif /* BOARD_LONGAN_NANO */
