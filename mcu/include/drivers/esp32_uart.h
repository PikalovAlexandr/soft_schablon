/**
 * @file esp32_uart.h
 * @brief ESP32-WROOM-32-E — USART0
 */
#ifndef ESP32_UART_H
#define ESP32_UART_H

#include <stdint.h>

void esp32_init(void);
void esp32_reset(void);
int esp32_is_ready(void);
void esp32_send(const char *data);
void esp32_poll(void);

#endif
