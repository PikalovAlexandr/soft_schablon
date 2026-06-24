/**
 * @file config.h
 * @brief Параметры измерений и связи
 */
#ifndef CONFIG_H
#define CONFIG_H

/* UART */
#define ESP_UART_BAUD           115200U

/* ADC — KTR 4-20 мА, диапазон 5-100 мм */
#define KTR_I_MIN_MA            4.0f
#define KTR_I_MAX_MA            20.0f
#define KTR_MM_MIN              5.0f
#define KTR_MM_MAX              100.0f
/* Напряжение на ADC при шунте 250 Ом: 1.0 В @ 4 мА, 5.0 В @ 20 мА */
#define KTR_V_MIN               1.0f
#define KTR_V_MAX               5.0f

/* ADC — батарея (коэффициент делителя на плате, уточнить по схеме) */
#define BAT_VOLTAGE_DIVIDER     2.0f
#define BAT_V_FULL              4.2f
#define BAT_V_EMPTY             3.0f

/* SCL3300 SPI */
#define SCL3300_SPI_FREQ_HZ     1000000U

/* Дисплей SPI */
#define DISPLAY_SPI_FREQ_HZ     8000000U

/* ST7735 Jessinie / Longan Nano 0.96" 80x160 (INITR_MINI160x80_PLUGIN) */
#define ST7735_OFFSET_X         1U
#define ST7735_OFFSET_Y         26U
#define ST7735_ROTATION         1U   /* 1 = альбом 160x80 */

/* SD карта */
#define SD_SPI_FREQ_HZ          4000000U
#define SD_LOG_DIR              "/data"
#define SD_FIRMWARE_PATH        "/firmware.bin"

#define BOOT_SPLASH_MS          3000U

/* Цикл измерений */
#define MEASURE_INTERVAL_MS     50U
/* Дисплей обновлять реже измерений — меньше мерцания */
#define DISPLAY_UPDATE_MS       250U

#endif /* CONFIG_H */
