/**
 * @file board_pins.h
 * @brief Единая распиновка: Longan Nano (отладка) = целевая плата SH_V14
 *
 * Эталон: Sipeed Longan Nano (GD32VF103CBT6)
 * Схема целевой платы: SH_V14 (см. docs/KICAD_CHECKLIST.md)
 */
#ifndef BOARD_PINS_H
#define BOARD_PINS_H

#include <stdint.h>

/* -------------------------------------------------------------------------- */
/* Выбор платы                                                                 */
/* -------------------------------------------------------------------------- */
#if defined(BOARD_RZD_TARGET)
#define BOARD_NAME "RZD_TARGET"
#elif defined(BOARD_LONGAN_NANO)
#define BOARD_NAME "LONGAN_NANO"
#else
#define BOARD_NAME "LONGAN_NANO"
#define BOARD_LONGAN_NANO 1
#endif

/* -------------------------------------------------------------------------- */
/* SPI0 — дисплей CH1115 (P1) + SCL3300-D01 (общая шина, разные CS)           */
/* -------------------------------------------------------------------------- */
#define SPI0_SCK_PORT   GPIOA
#define SPI0_SCK_PIN    GPIO_PIN_5   /* LQFP-48 pin 15, Longan: TFT SCL  */

#define SPI0_MISO_PORT  GPIOA
#define SPI0_MISO_PIN   GPIO_PIN_6   /* LQFP-48 pin 16, SCL3300 MISO     */

#define SPI0_MOSI_PORT  GPIOA
#define SPI0_MOSI_PIN   GPIO_PIN_7   /* LQFP-48 pin 17, Longan: TFT SDA  */

#define DISP_CS_PORT    GPIOB
#define DISP_CS_PIN     GPIO_PIN_2   /* LQFP-48 pin 20, Longan: TFT CS   */

#define DISP_DC_PORT    GPIOB
#define DISP_DC_PIN     GPIO_PIN_0   /* LQFP-48 pin 18, Longan: TFT RS   */

#define DISP_RST_PORT   GPIOB
#define DISP_RST_PIN    GPIO_PIN_1   /* LQFP-48 pin 19, Longan: TFT RST  */

#define SCL3300_CS_PORT GPIOA
#define SCL3300_CS_PIN  GPIO_PIN_4   /* LQFP-48 pin 14                   */

/* -------------------------------------------------------------------------- */
/* SPI1 — microSD (FatFS: логи измерений, firmware.bin)                       */
/* -------------------------------------------------------------------------- */
#define SD_CS_PORT      GPIOB
#define SD_CS_PIN       GPIO_PIN_12  /* LQFP-48 pin 25, Longan: TF CS    */

#define SD_SCK_PORT     GPIOB
#define SD_SCK_PIN      GPIO_PIN_13  /* LQFP-48 pin 26, Longan: TF CLK   */

#define SD_MISO_PORT    GPIOB
#define SD_MISO_PIN     GPIO_PIN_14  /* LQFP-48 pin 27, Longan: TF MISO  */

#define SD_MOSI_PORT    GPIOB
#define SD_MOSI_PIN     GPIO_PIN_15  /* LQFP-48 pin 28, Longan: TF MOSI  */

/* -------------------------------------------------------------------------- */
/* ADC                                                                         */
/* -------------------------------------------------------------------------- */
#define ADC_BAT_PORT    GPIOA
#define ADC_BAT_PIN     GPIO_PIN_0   /* LQFP-48 pin 10, ADC0 — заряд АКБ  */
#define ADC_BAT_CHANNEL ADC_CHANNEL_0

#define ADC_KTR_PORT    GPIOA
#define ADC_KTR_PIN     GPIO_PIN_1   /* LQFP-48 pin 11, ADC1 — KTR 4-20mA */
#define ADC_KTR_CHANNEL ADC_CHANNEL_1

#if defined(BOARD_LONGAN_NANO)
/* На Longan PA1 = зелёный LED; для раннего bring-up можно использовать PA3 */
#define ADC_KTR_ALT_PORT  GPIOA
#define ADC_KTR_ALT_PIN   GPIO_PIN_3
#define ADC_KTR_ALT_CHANNEL ADC_CHANNEL_3
#endif

/* -------------------------------------------------------------------------- */
/* USART0 — ESP32-WROOM-32-E (WiFi + BLE мост)                                */
/* -------------------------------------------------------------------------- */
#define ESP_USART       USART0
#define ESP_TX_PORT     GPIOA
#define ESP_TX_PIN      GPIO_PIN_9   /* LQFP-48 pin 30, Longan: UART TX    */
#define ESP_RX_PORT     GPIOA
#define ESP_RX_PIN      GPIO_PIN_10  /* LQFP-48 pin 31, Longan: UART RX    */

#define ESP_EN_PORT     GPIOA
#define ESP_EN_PIN      GPIO_PIN_8   /* LQFP-48 pin 29, Longan: BOOT btn   */

#define ESP_IO0_PORT    GPIOB
#define ESP_IO0_PIN     GPIO_PIN_10  /* Bootloader ESP32 (опционально)     */

#define ESP_STAT_PORT   GPIOB
#define ESP_STAT_PIN    GPIO_PIN_6   /* WiFi/BT ready                      */

#define ESP_PWRC_PORT   GPIOB
#define ESP_PWRC_PIN    GPIO_PIN_7   /* Управление питанием ESP32          */

/* -------------------------------------------------------------------------- */
/* USB Full-Speed — Type-C (CDC / DFU)                                        */
/* -------------------------------------------------------------------------- */
#define USB_DM_PORT     GPIOA
#define USB_DM_PIN      GPIO_PIN_11  /* LQFP-48 pin 32, Longan: USB D-   */
#define USB_DP_PORT     GPIOA
#define USB_DP_PIN      GPIO_PIN_12  /* LQFP-48 pin 33, Longan: USB D+   */

/* -------------------------------------------------------------------------- */
/* SWD / JTAG — НЕ ИСПОЛЬЗОВАТЬ КАК GPIO                                      */
/* -------------------------------------------------------------------------- */
#define SWDIO_PORT      GPIOA
#define SWDIO_PIN       GPIO_PIN_13  /* JTMS, LQFP-48 pin 34             */
#define SWCLK_PORT      GPIOA
#define SWCLK_PIN       GPIO_PIN_14  /* JTCK, LQFP-48 pin 37             */

#define JTAG_TDI_PORT   GPIOA
#define JTAG_TDI_PIN    GPIO_PIN_15  /* LQFP-48 pin 38                     */
#define JTAG_TDO_PORT   GPIOB
#define JTAG_TDO_PIN    GPIO_PIN_3   /* LQFP-48 pin 39                     */
#define JTAG_NTRST_PORT GPIOB
#define JTAG_NTRST_PIN  GPIO_PIN_4   /* LQFP-48 pin 40 — только JTAG!      */

/* -------------------------------------------------------------------------- */
/* BOOT-страпы                                                                 */
/* -------------------------------------------------------------------------- */
#define BOOT0_PORT      GPIOB
#define BOOT0_PIN       GPIO_PIN_8   /* LQFP-48 pin 44 (BOOT0)             */
#define BOOT1_PORT      GPIOB
#define BOOT1_PIN       GPIO_PIN_2   /* LQFP-48 pin 20 — совпадает с DISP_CS */

/* -------------------------------------------------------------------------- */
/* Индикация (Longan Nano)                                                    */
/* -------------------------------------------------------------------------- */
#if defined(BOARD_LONGAN_NANO)
#define LED_GREEN_PORT  GPIOA
#define LED_GREEN_PIN   GPIO_PIN_1
#define LED_BLUE_PORT   GPIOA
#define LED_BLUE_PIN    GPIO_PIN_2
#define LED_RED_PORT    GPIOC
#define LED_RED_PIN     GPIO_PIN_13
#endif

#endif /* BOARD_PINS_H */
