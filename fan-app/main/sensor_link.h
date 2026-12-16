#pragma once

#include <stddef.h>
#include <stdint.h>
#include "esp_err.h"
#include "esp_event.h"

#define SENSOR_LINK_POLL_MS 1000
#define SENSOR_LINK_REPLY_MS 50

typedef struct
{
    esp_err_t (*open)(void);
    size_t (*send)(const uint8_t *data, size_t len);
    int (*read)(uint8_t *data, size_t max_len, int timeout_ms);
} SensorLinkPort;

const SensorLinkPort *SensorLink_port(void);

ESP_EVENT_DECLARE_BASE(SENSOR_LINK_EVENT);

typedef enum
{
    SENSOR_LINK_EVENT_TEMPERATURE = 0,
    SENSOR_LINK_EVENT_FAILED,
} SensorLinkEvent;

esp_err_t SensorLink_init(esp_event_loop_handle_t loop, const SensorLinkPort *port);
