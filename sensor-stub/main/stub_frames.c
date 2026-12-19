#include "stub_frames.h"

#include <stdbool.h>

#include "esp_log.h"

#include "sensor.h"
#include "stub_link.h"

static const char *TAG = "sensor-stub";

static bool s_fan_on;

static void send_number(uint8_t type, int16_t number, bool log)
{
    uint8_t value[TLV_MAX_VALUE_LEN];
    uint8_t value_len = Tlv_put_decimal(value, sizeof value, number);
    uint8_t frame[TLV_MAX_FRAME_LEN];
    size_t frame_len = Tlv_encode(frame, sizeof frame, type, value, value_len);

    if (frame_len == 0u)
    {
        ESP_LOGE(TAG, "cannot encode type %c", type);
        return;
    }
    StubLink_write(frame, frame_len);
    if (log)
    {
        ESP_LOGI(TAG, "sent %.*s", (int)frame_len, (const char *)frame);
    }
}

void StubFrames_send_temperature(void)
{
    send_number((uint8_t)TLV_TYPE_TEMP_REPORT, Sensor_temperature(s_fan_on), true);
}

void StubFrames_send_temperature_quiet(void)
{
    send_number((uint8_t)TLV_TYPE_TEMP_REPORT, Sensor_temperature(s_fan_on), false);
}

void StubFrames_handle(const TlvFrame *frame)
{
    ESP_LOGI(TAG, "received type %c, value %.*s",
             frame->type, (int)frame->length, (const char *)frame->value);

    if (frame->type == TLV_TYPE_POLL)
    {
        StubFrames_send_temperature();
        return;
    }

    if (frame->type == TLV_TYPE_FAN_SET)
    {
        int16_t command = 0;

        if (Tlv_get_decimal(frame->value, frame->length, &command) != TLV_OK)
        {
            ESP_LOGW(TAG, "fan command is not a number, ignoring it");
            return;
        }
        s_fan_on = (command != 0);
        ESP_LOGI(TAG, "fan is %s", s_fan_on ? "on" : "off");
        send_number((uint8_t)TLV_TYPE_FAN_STATUS, s_fan_on ? 1 : 0, true);
        return;
    }

    ESP_LOGW(TAG, "type %c is not mine, ignoring it", frame->type);
}
