#include "spi_bus.h"
#include "board_pins.h"

#include "gd32vf103_spi.h"
#include "gd32vf103_gpio.h"
#include "gd32vf103_rcu.h"

static void spi_periph_init(uint32_t spi_periph, uint32_t prescale)
{
    spi_parameter_struct spi_init_struct;

    spi_struct_para_init(&spi_init_struct);
    spi_init_struct.device_mode = SPI_MASTER;
    spi_init_struct.trans_mode = SPI_TRANSMODE_FULLDUPLEX;
    spi_init_struct.frame_size = SPI_FRAMESIZE_8BIT;
    spi_init_struct.nss = SPI_NSS_SOFT;
    spi_init_struct.endian = SPI_ENDIAN_MSB;
    spi_init_struct.clock_polarity_phase = SPI_CK_PL_LOW_PH_1EDGE;
    spi_init_struct.prescale = prescale;

    spi_init(spi_periph, &spi_init_struct);
    spi_enable(spi_periph);
}

static uint8_t spi_transfer_byte(uint32_t spi_periph, uint8_t byte)
{
    while (RESET == spi_i2s_flag_get(spi_periph, SPI_FLAG_TBE)) {
    }
    spi_i2s_data_transmit(spi_periph, byte);
    while (RESET == spi_i2s_flag_get(spi_periph, SPI_FLAG_RBNE)) {
    }
    return (uint8_t)spi_i2s_data_receive(spi_periph);
}

void spi0_init(uint32_t prescale)
{
    rcu_periph_clock_enable(RCU_GPIOA);
    rcu_periph_clock_enable(RCU_SPI0);

    gpio_init(SPI0_SCK_PORT, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ,
              SPI0_SCK_PIN | SPI0_MOSI_PIN);
    gpio_init(SPI0_MISO_PORT, GPIO_MODE_IN_FLOATING, GPIO_OSPEED_50MHZ,
              SPI0_MISO_PIN);

    gpio_init(SCL3300_CS_PORT, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, SCL3300_CS_PIN);
    gpio_init(DISP_CS_PORT, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, DISP_CS_PIN);
    gpio_init(DISP_DC_PORT, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, DISP_DC_PIN);
    gpio_init(DISP_RST_PORT, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, DISP_RST_PIN);

    gpio_bit_set(SCL3300_CS_PORT, SCL3300_CS_PIN);
    gpio_bit_set(DISP_CS_PORT, DISP_CS_PIN);

    spi_periph_init(SPI0, prescale);
}

void spi0_set_prescale(uint32_t prescale)
{
    spi_disable(SPI0);
    spi_periph_init(SPI0, prescale);
}

void spi1_init(uint32_t prescale)
{
    rcu_periph_clock_enable(RCU_GPIOB);
    rcu_periph_clock_enable(RCU_SPI1);

    gpio_init(SD_SCK_PORT, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ,
              SD_SCK_PIN | SD_MOSI_PIN);
    gpio_init(SD_MISO_PORT, GPIO_MODE_IN_FLOATING, GPIO_OSPEED_50MHZ, SD_MISO_PIN);
    gpio_init(SD_CS_PORT, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, SD_CS_PIN);
    gpio_bit_set(SD_CS_PORT, SD_CS_PIN);

    spi_periph_init(SPI1, prescale);
}

uint8_t spi0_transfer(uint8_t byte)
{
    return spi_transfer_byte(SPI0, byte);
}

void spi0_write(const uint8_t *data, uint32_t len)
{
    uint32_t i;
    for (i = 0; i < len; i++) {
        (void)spi0_transfer(data[i]);
    }
}

void spi0_read(uint8_t *data, uint32_t len)
{
    uint32_t i;
    for (i = 0; i < len; i++) {
        data[i] = spi0_transfer(0xFFU);
    }
}

uint8_t spi1_transfer(uint8_t byte)
{
    return spi_transfer_byte(SPI1, byte);
}

void spi1_write(const uint8_t *data, uint32_t len)
{
    uint32_t i;
    for (i = 0; i < len; i++) {
        (void)spi1_transfer(data[i]);
    }
}

void spi1_read(uint8_t *data, uint32_t len)
{
    uint32_t i;
    for (i = 0; i < len; i++) {
        data[i] = spi1_transfer(0xFFU);
    }
}

void gpio_cs_low(uint32_t port, uint32_t pin)
{
    gpio_bit_reset(port, pin);
}

void gpio_cs_high(uint32_t port, uint32_t pin)
{
    gpio_bit_set(port, pin);
}
