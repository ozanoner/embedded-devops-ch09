#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "button.h"
#include "faults.h"
#include "stress.h"
#include "stub_frames.h"
#include "stub_link.h"
#include "tlv.h"

static const char *TAG = "sensor-stub";

#define STUB_READ_MS     10
#define STUB_IDLE_READS  20 /* 200 ms of silence, then a half frame is dropped */
#define FAULT_SLOT_TICKS pdMS_TO_TICKS(10000)

void app_main(void)
{
    TlvParser parser = {0};
    TlvFrame frame;
    uint8_t chunk[64];
    uint32_t crc_seen = 0u;
    uint32_t length_seen = 0u;
    int idle_reads = 0;
    TickType_t slot_start;

    ESP_ERROR_CHECK(StubLink_init());
    Button_init();
    slot_start = xTaskGetTickCount();

    for (;;)
    {
        if (Button_take_toggle() && !Stress_active())
        {
            Faults_toggle();
            Tlv_reset(&parser);
            slot_start = xTaskGetTickCount();
        }

        if (Button_take_long_press() && !Faults_active())
        {
            Stress_toggle();
            slot_start = xTaskGetTickCount();
        }

        if (Faults_active() && ((xTaskGetTickCount() - slot_start) >= FAULT_SLOT_TICKS))
        {
            Faults_step();
            Tlv_reset(&parser);
            slot_start = xTaskGetTickCount();
        }

        if (Stress_active())
        {
            if ((xTaskGetTickCount() - slot_start) >= FAULT_SLOT_TICKS)
            {
                Stress_step();
                slot_start = xTaskGetTickCount();
            }
            if (Stress_active())
            {
                for (uint32_t i = 0u; i < Stress_frames_per_pass(); i++)
                {
                    StubFrames_send_temperature_quiet();
                }
            }
        }

        int received = StubLink_read(chunk, sizeof chunk, STUB_READ_MS);

        if (Faults_active())
        {
            if (received > 0)
            {
                StubFrames_send_temperature();
            }
            continue;
        }

        if (received <= 0)
        {
            idle_reads++;
            if (idle_reads == STUB_IDLE_READS)
            {
                Tlv_reset(&parser);
            }
            continue;
        }
        idle_reads = 0;

        for (int i = 0; i < received; i++)
        {
            if (Tlv_feed(&parser, chunk[i], &frame) == TLV_OK)
            {
                StubFrames_handle(&frame);
            }
        }

        if ((parser.crc_errors != crc_seen) || (parser.length_errors != length_seen))
        {
            crc_seen = parser.crc_errors;
            length_seen = parser.length_errors;
            ESP_LOGW(TAG, "link errors so far: crc %u, length %u",
                     (unsigned)crc_seen, (unsigned)length_seen);
        }
    }
}
