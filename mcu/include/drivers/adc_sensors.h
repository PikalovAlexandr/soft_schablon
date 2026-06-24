/**
 * @file adc_sensors.h
 * @brief ADC: батарея (PA0) и KTR 4-20 мА (PA1)
 */
#ifndef ADC_SENSORS_H
#define ADC_SENSORS_H

#include <stdint.h>

void adc_sensors_init(void);
float adc_battery_voltage(void);
float adc_battery_percent(void);
float adc_ktr_current_ma(void);
float adc_ktr_position_mm(void);

#endif
