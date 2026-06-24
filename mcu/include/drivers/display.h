/**
 * @file display.h
 * @brief Дисплей 160x80 — CH1115 (целевая плата) или ST7735 (Longan Nano)
 */
#ifndef DISPLAY_H
#define DISPLAY_H

#include <stdint.h>

#define DISPLAY_COLOR_BLACK   0x0000U
#define DISPLAY_COLOR_WHITE   0xFFFFU
#define DISPLAY_COLOR_RED     0xF800U
#define DISPLAY_COLOR_BLUE    0x001FU

int display_init(void);
void display_clear(void);
void display_text(uint8_t row, const char *text);
void display_printf(uint8_t row, const char *fmt, ...);
void display_boot_splash(void);

#endif
