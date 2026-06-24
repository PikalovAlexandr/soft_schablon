#ifndef SPI_BUS_H
#define SPI_BUS_H

#include <stdint.h>

void spi0_init(uint32_t prescale);
void spi0_set_prescale(uint32_t prescale);
void spi1_init(uint32_t prescale);

uint8_t spi0_transfer(uint8_t byte);
void spi0_write(const uint8_t *data, uint32_t len);
void spi0_read(uint8_t *data, uint32_t len);

uint8_t spi1_transfer(uint8_t byte);
void spi1_write(const uint8_t *data, uint32_t len);
void spi1_read(uint8_t *data, uint32_t len);

void gpio_cs_low(uint32_t port, uint32_t pin);
void gpio_cs_high(uint32_t port, uint32_t pin);

#endif
