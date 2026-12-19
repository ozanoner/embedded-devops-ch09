
#include <stdint.h>
#include "esp_err.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "monitor.h"

static const char *TAG = "fan-app";

#define MONITOR_PERIOD_MS 5000
#define MONITOR_PERIOD_S  (MONITOR_PERIOD_MS / 1000)

static volatile uint32_t s_frames;

static void monitor_task(void *arg)
{
    (void)arg;

    for (;;)
    {
        vTaskDelay(pdMS_TO_TICKS(MONITOR_PERIOD_MS));
        ESP_LOGI(TAG, "incoming frames/s: %u", (unsigned)(s_frames / MONITOR_PERIOD_S));
        s_frames = 0;
    }
}

void Monitor_start(void)
{
    if (xTaskCreate(monitor_task, "frame-monitor", 3072, NULL, 3, NULL) != pdPASS)
    {
        ESP_LOGE(TAG, "cannot start the monitor task");
    }
}

void Monitor_frame(void)
{
    s_frames++;
}
