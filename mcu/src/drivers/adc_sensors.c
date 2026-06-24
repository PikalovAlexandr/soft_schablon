#include "drivers/adc_sensors.h"
#include "board_pins.h"
#include "board_util.h"
#include "config.h"

#include "gd32vf103_adc.h"
#include "gd32vf103_gpio.h"
#include "gd32vf103_rcu.h"

#define ADC_VREF_V          3.3f
#define ADC_MAX_COUNT       4095.0f
#define ADC_SAMPLE_COUNT    8U

static uint8_t ktr_channel = ADC_KTR_CHANNEL;

static uint16_t adc_read_channel(uint8_t channel)
{
    uint32_t sum = 0U;
    uint32_t i;

    adc_regular_channel_config(ADC0, 0U, channel, ADC_SAMPLETIME_55POINT5);
    adc_software_trigger_enable(ADC0, ADC_REGULAR_CHANNEL);

    for (i = 0U; i < ADC_SAMPLE_COUNT; i++) {
        adc_software_trigger_enable(ADC0, ADC_REGULAR_CHANNEL);
        while (RESET == adc_flag_get(ADC0, ADC_FLAG_EOC)) {
        }
        sum += adc_regular_data_read(ADC0);
    }

    return (uint16_t)(sum / ADC_SAMPLE_COUNT);
}

static float adc_counts_to_volts(uint16_t counts)
{
    return ((float)counts / ADC_MAX_COUNT) * ADC_VREF_V;
}

static float clampf(float value, float min_v, float max_v)
{
    if (value < min_v) {
        return min_v;
    }
    if (value > max_v) {
        return max_v;
    }
    return value;
}

void adc_sensors_init(void)
{
    rcu_periph_clock_enable(RCU_GPIOA);
    rcu_periph_clock_enable(RCU_ADC0);

    gpio_init(ADC_BAT_PORT, GPIO_MODE_AIN, GPIO_OSPEED_50MHZ, ADC_BAT_PIN);
    gpio_init(ADC_KTR_PORT, GPIO_MODE_AIN, GPIO_OSPEED_50MHZ, ADC_KTR_PIN);

#if defined(BOARD_LONGAN_NANO)
    gpio_init(ADC_KTR_ALT_PORT, GPIO_MODE_AIN, GPIO_OSPEED_50MHZ, ADC_KTR_ALT_PIN);
    ktr_channel = ADC_KTR_ALT_CHANNEL;
#else
    ktr_channel = ADC_KTR_CHANNEL;
#endif

    adc_deinit(ADC0);
    adc_mode_config(ADC_MODE_FREE);
    adc_data_alignment_config(ADC0, ADC_DATAALIGN_RIGHT);
    adc_channel_length_config(ADC0, ADC_REGULAR_CHANNEL, 1U);
    adc_external_trigger_source_config(ADC0, ADC_REGULAR_CHANNEL, ADC0_1_EXTTRIG_REGULAR_NONE);
    adc_external_trigger_config(ADC0, ADC_REGULAR_CHANNEL, ENABLE);
    adc_enable(ADC0);
    board_delay_ms(1U);
    adc_calibration_enable(ADC0);
}

float adc_battery_voltage(void)
{
    uint16_t counts = adc_read_channel(ADC_BAT_CHANNEL);
    return adc_counts_to_volts(counts) * BAT_VOLTAGE_DIVIDER;
}

float adc_battery_percent(void)
{
    float voltage = adc_battery_voltage();
    float percent = (voltage - BAT_V_EMPTY) / (BAT_V_FULL - BAT_V_EMPTY) * 100.0f;
    return clampf(percent, 0.0f, 100.0f);
}

float adc_ktr_current_ma(void)
{
    uint16_t counts = adc_read_channel(ktr_channel);
    float volts = adc_counts_to_volts(counts);
    float ratio = (volts - KTR_V_MIN) / (KTR_V_MAX - KTR_V_MIN);
    ratio = clampf(ratio, 0.0f, 1.0f);
    return KTR_I_MIN_MA + ratio * (KTR_I_MAX_MA - KTR_I_MIN_MA);
}

float adc_ktr_position_mm(void)
{
    float current = adc_ktr_current_ma();
    float ratio = (current - KTR_I_MIN_MA) / (KTR_I_MAX_MA - KTR_I_MIN_MA);
    ratio = clampf(ratio, 0.0f, 1.0f);
    return KTR_MM_MIN + ratio * (KTR_MM_MAX - KTR_MM_MIN);
}
