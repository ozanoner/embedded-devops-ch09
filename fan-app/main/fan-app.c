
#include <stdint.h>
#include "esp_err.h"
#include "esp_event.h"
#include "esp_log.h"
#include "monitor.h"
#include "sensor_link.h"

static const char *TAG = "fan-app";

static void on_sensor_link_event(void *arg, esp_event_base_t base, int32_t id, void *data);

void app_main(void)
{
    const esp_event_loop_args_t loop_args = {
        .queue_size = 4,
        .task_name = "sensor-link",
        .task_priority = 5,
        .task_stack_size = 3072,
    };
    esp_event_loop_handle_t loop;

    ESP_ERROR_CHECK(esp_event_loop_create(&loop_args, &loop));
    ESP_ERROR_CHECK(esp_event_handler_register_with(loop, SENSOR_LINK_EVENT,
                                                    ESP_EVENT_ANY_ID,
                                                    on_sensor_link_event, NULL));
    ESP_ERROR_CHECK(SensorLink_init(loop, SensorLink_port()));
    Monitor_start();
}

static void on_sensor_link_event(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    (void)arg;
    (void)base;

    switch (id)
    {
    case SENSOR_LINK_EVENT_TEMPERATURE:
        Monitor_frame();
        // ESP_LOGI(TAG, "temperature %d C", (int)*(const int16_t *)data);
        break;
    case SENSOR_LINK_EVENT_FAILED:
        ESP_LOGW(TAG, "no reading: %s", *(const char *const *)data);
        break;
    default:
        break;
    }
}
