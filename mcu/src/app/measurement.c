#include "drivers/adc_sensors.h"
#include "drivers/scl3300.h"
#include "drivers/display.h"
#include "drivers/sd_storage.h"
#include "drivers/esp32_uart.h"
#include "config.h"
#include "board_util.h"

#include <stdio.h>
#include <string.h>

typedef struct {
    float ktr_mm;
    float bat_pct;
    float angle_x;
    float angle_y;
    float angle_z;
} measurement_t;

static void measurement_publish(const measurement_t *m)
{
    char line[96];

    if (m == NULL) {
        return;
    }

    snprintf(line, sizeof(line),
             "{\"ktr_mm\":%.2f,\"bat\":%.1f,\"ax\":%.2f,\"ay\":%.2f,\"az\":%.2f}\n",
             m->ktr_mm, m->bat_pct, m->angle_x, m->angle_y, m->angle_z);
    esp32_send(line);
}

static void measurement_update_display(const measurement_t *m)
{
    static char shown[4][24];
    static uint32_t last_update_ms;
    char line[24];

    if (m == NULL) {
        return;
    }

    last_update_ms += MEASURE_INTERVAL_MS;
    if (last_update_ms < DISPLAY_UPDATE_MS) {
        return;
    }
    last_update_ms = 0U;

    snprintf(line, sizeof(line), "KTR%.0fmm", m->ktr_mm);
    if (strcmp(shown[0], line) != 0) {
        strncpy(shown[0], line, sizeof(shown[0]) - 1U);
        shown[0][sizeof(shown[0]) - 1U] = '\0';
        display_text(0U, shown[0]);
    }

    snprintf(line, sizeof(line), "BAT%.0f%%", m->bat_pct);
    if (strcmp(shown[1], line) != 0) {
        strncpy(shown[1], line, sizeof(shown[1]) - 1U);
        shown[1][sizeof(shown[1]) - 1U] = '\0';
        display_text(2U, shown[1]);
    }

    snprintf(line, sizeof(line), "X%.0f Y%.0f", m->angle_x, m->angle_y);
    if (strcmp(shown[2], line) != 0) {
        strncpy(shown[2], line, sizeof(shown[2]) - 1U);
        shown[2][sizeof(shown[2]) - 1U] = '\0';
        display_text(4U, shown[2]);
    }

    snprintf(line, sizeof(line), "Z%.0f", m->angle_z);
    if (strcmp(shown[3], line) != 0) {
        strncpy(shown[3], line, sizeof(shown[3]) - 1U);
        shown[3][sizeof(shown[3]) - 1U] = '\0';
        display_text(6U, shown[3]);
    }
}

void app_measurement_loop(void)
{
    measurement_t m;
    scl3300_data_t tilt;

    m.ktr_mm = adc_ktr_position_mm();
    m.bat_pct = adc_battery_percent();

    if (scl3300_read(&tilt)) {
        m.angle_x = tilt.angle_x_deg;
        m.angle_y = tilt.angle_y_deg;
        m.angle_z = tilt.angle_z_deg;
    } else {
        m.angle_x = 0.0f;
        m.angle_y = 0.0f;
        m.angle_z = 0.0f;
    }

    measurement_update_display(&m);
    measurement_publish(&m);
    (void)sd_log_measurement(m.ktr_mm, m.bat_pct, m.angle_x, m.angle_y, m.angle_z);
    esp32_poll();
}
