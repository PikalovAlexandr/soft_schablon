/**
 * @file main.c
 * @brief Инициализация периферии и цикл измерений
 */
#include "board_pins.h"
#include "config.h"
#include "board_util.h"
#include "app_measurement.h"

#include "drivers/adc_sensors.h"
#include "drivers/scl3300.h"
#include "drivers/display.h"
#include "drivers/sd_storage.h"
#include "drivers/esp32_uart.h"

#include "gd32vf103.h"
#include "gd32vf103_gpio.h"
#include "gd32vf103_rcu.h"
#include <stdint.h>

static void board_led_init(void)
{
#if defined(BOARD_LONGAN_NANO)
    rcu_periph_clock_enable(RCU_GPIOA);
    rcu_periph_clock_enable(RCU_GPIOC);

    gpio_init(LED_GREEN_PORT, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, LED_GREEN_PIN);
    gpio_init(LED_BLUE_PORT, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, LED_BLUE_PIN);
    gpio_init(LED_RED_PORT, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, LED_RED_PIN);
    gpio_bit_set(LED_RED_PORT, LED_RED_PIN);
#endif
}

static void board_led_ok(void)
{
#if defined(BOARD_LONGAN_NANO)
    gpio_bit_reset(LED_RED_PORT, LED_RED_PIN);
    gpio_bit_set(LED_GREEN_PORT, LED_GREEN_PIN);
#endif
}

int main(void)
{
    SystemCoreClockUpdate();
    board_led_init();

    adc_sensors_init();
    esp32_init();
    (void)display_init();
    (void)scl3300_init();
    (void)sd_init();

    display_boot_splash();
    board_delay_ms(BOOT_SPLASH_MS);
    display_clear();

    board_led_ok();

    while (1) {
        app_measurement_loop();
        board_delay_ms(MEASURE_INTERVAL_MS);
    }

    return 0;
}
