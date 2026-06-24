#include "drivers/esp32_uart.h"
#include "board_pins.h"
#include "config.h"
#include "board_util.h"

#include "gd32vf103_usart.h"
#include "gd32vf103_gpio.h"
#include "gd32vf103_rcu.h"

static int esp_ready_flag = 0;

static void esp_gpio_init(void)
{
    rcu_periph_clock_enable(RCU_GPIOA);
    rcu_periph_clock_enable(RCU_GPIOB);

    gpio_init(ESP_TX_PORT, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, ESP_TX_PIN);
    gpio_init(ESP_RX_PORT, GPIO_MODE_IN_FLOATING, GPIO_OSPEED_50MHZ, ESP_RX_PIN);

    gpio_init(ESP_EN_PORT, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, ESP_EN_PIN);
    gpio_init(ESP_IO0_PORT, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, ESP_IO0_PIN);
    gpio_init(ESP_STAT_PORT, GPIO_MODE_IN_FLOATING, GPIO_OSPEED_50MHZ, ESP_STAT_PIN);
    gpio_init(ESP_PWRC_PORT, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, ESP_PWRC_PIN);

    gpio_bit_set(ESP_EN_PORT, ESP_EN_PIN);
    gpio_bit_set(ESP_IO0_PORT, ESP_IO0_PIN);
    gpio_bit_set(ESP_PWRC_PORT, ESP_PWRC_PIN);
}

static void esp_uart_init_hw(void)
{
    rcu_periph_clock_enable(RCU_USART0);

    usart_deinit(ESP_USART);
    usart_baudrate_set(ESP_USART, ESP_UART_BAUD);
    usart_word_length_set(ESP_USART, USART_WL_8BIT);
    usart_stop_bit_set(ESP_USART, USART_STB_1BIT);
    usart_parity_config(ESP_USART, USART_PM_NONE);
    usart_hardware_flow_rts_config(ESP_USART, USART_RTS_DISABLE);
    usart_hardware_flow_cts_config(ESP_USART, USART_CTS_DISABLE);
    usart_receive_config(ESP_USART, USART_RECEIVE_ENABLE);
    usart_transmit_config(ESP_USART, USART_TRANSMIT_ENABLE);
    usart_enable(ESP_USART);
}

void esp32_init(void)
{
    esp_gpio_init();
    esp_uart_init_hw();
    esp_ready_flag = 0;
    board_delay_ms(100U);
}

void esp32_reset(void)
{
    gpio_bit_reset(ESP_EN_PORT, ESP_EN_PIN);
    board_delay_ms(50U);
    gpio_bit_set(ESP_EN_PORT, ESP_EN_PIN);
    board_delay_ms(200U);
    esp_ready_flag = 0;
}

int esp32_is_ready(void)
{
    if (gpio_input_bit_get(ESP_STAT_PORT, ESP_STAT_PIN) == SET) {
        esp_ready_flag = 1;
    }
    return esp_ready_flag ? 1 : 0;
}

void esp32_send(const char *data)
{
    if (data == NULL) {
        return;
    }

    while (*data != '\0') {
        while (RESET == usart_flag_get(ESP_USART, USART_FLAG_TBE)) {
        }
        usart_data_transmit(ESP_USART, (uint16_t)(*data++));
    }
}

void esp32_poll(void)
{
    while (SET == usart_flag_get(ESP_USART, USART_FLAG_RBNE)) {
        (void)usart_data_receive(ESP_USART);
    }
}
