#include "sensor_link.h"

#include <stdbool.h>
#include <stdint.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "tlv.h"

ESP_EVENT_DEFINE_BASE(SENSOR_LINK_EVENT);

#define READ_STEP_MS 10 /* one port read, so the reply window is measured in steps */
#define LINK_TASK_STACK 3072
#define LINK_TASK_PRIO 4

/* Everything the poll task needs, kept here so the application never sees it. */
typedef struct
{
    const SensorLinkPort *port;
    esp_event_loop_handle_t loop;
    TlvParser parser;
} SensorLink;

/* The port comes from the caller, so one image holds one link. */
static SensorLink s_link;

static bool send_poll(SensorLink *link);
static void link_task(void *arg);

static void post_temperature(SensorLink *link, int16_t degrees)
{
    esp_event_post_to(link->loop, SENSOR_LINK_EVENT, SENSOR_LINK_EVENT_TEMPERATURE,
                      &degrees, sizeof degrees, portMAX_DELAY);
}

static void post_failure(SensorLink *link, const char *reason)
{
    esp_event_post_to(link->loop, SENSOR_LINK_EVENT, SENSOR_LINK_EVENT_FAILED,
                      &reason, sizeof reason, portMAX_DELAY);
}

esp_err_t SensorLink_init(esp_event_loop_handle_t loop, const SensorLinkPort *port)
{
    esp_err_t err;

    if ((loop == NULL) || (port == NULL))
    {
        return ESP_ERR_INVALID_ARG;
    }

    s_link.port = port;
    s_link.loop = loop;
    s_link.parser = (TlvParser){0};

    err = s_link.port->open();
    if (err != ESP_OK)
    {
        return err;
    }

    if (xTaskCreate(link_task, "sensor-poll", LINK_TASK_STACK, &s_link, LINK_TASK_PRIO, NULL) != pdPASS)
    {
        return ESP_ERR_NO_MEM;
    }

    return ESP_OK;
}

static bool send_poll(SensorLink *link)
{
    uint8_t request[TLV_MAX_FRAME_LEN];
    size_t request_len;

    request_len = Tlv_encode(request, sizeof request, (uint8_t)TLV_TYPE_POLL, NULL, 0u);
    if ((request_len == 0u) || (link->port->send(request, request_len) != request_len))
    {
        post_failure(link, "the port did not take the poll");
        return false;
    }
    return true;
}

/* The link's own task: it reads the port all the time and sends a poll every
 * SENSOR_LINK_POLL_MS, so the application is never held by the sensor. */
static void link_task(void *arg)
{
    SensorLink *link = arg;
    uint8_t chunk[64];
    TlvFrame decoded;
    TickType_t next_poll = xTaskGetTickCount();
    TickType_t deadline = 0;
    bool waiting = false;

    for (;;)
    {
        TickType_t now = xTaskGetTickCount();

        if ((int32_t)(now - next_poll) >= 0)
        {
            next_poll = now + pdMS_TO_TICKS(SENSOR_LINK_POLL_MS);
            waiting = send_poll(link);
            deadline = now + pdMS_TO_TICKS(SENSOR_LINK_REPLY_MS);
        }

        int received = link->port->read(chunk, sizeof chunk, READ_STEP_MS);

        for (int i = 0; (received > 0) && (i < received); i++)
        {
            TlvResult result = Tlv_feed(&link->parser, chunk[i], &decoded);
            int16_t degrees = 0;

            if (result == TLV_INCOMPLETE)
            {
                continue;
            }
            if (result != TLV_OK)
            {
                post_failure(link, "a frame failed its length or checksum");
                Tlv_reset(&link->parser);
                waiting = false;
                continue;
            }
            if (decoded.type != (uint8_t)TLV_TYPE_TEMP_REPORT)
            {
                post_failure(link, "the frame was not a temperature report");
                continue;
            }
            if (Tlv_get_decimal(decoded.value, decoded.length, &degrees) != TLV_OK)
            {
                post_failure(link, "the reading is not a decimal number");
                continue;
            }
            post_temperature(link, degrees);
            waiting = false;
        }

        if (waiting && ((int32_t)(xTaskGetTickCount() - deadline) >= 0))
        {
            post_failure(link, "no reply inside the reply window");
            Tlv_reset(&link->parser);
            waiting = false;
        }
    }
}
