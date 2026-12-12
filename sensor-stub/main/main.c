/* Sensor stub for the Chapter 9 bench.
 *
 * The stub plays a fan controller with a temperature sensor. It answers a poll
 * with a temperature and applies a fan command. Flash it once and leave it
 * alone: every failure the chapter produces belongs to the application, the link
 * or the test, never to this file.
 *
 * Wiring, crossed with fan-app:
 *   stub TX, GPIO4 -> fan-app RX
 *   stub RX, GPIO5 <- fan-app TX
 *   ground to ground
 */

#include <stdbool.h>

#include "freertos/FreeRTOS.h"
#include "driver/uart.h"
#include "esp_err.h"
#include "esp_log.h"

#include "tlv.h"

static const char *TAG = "sensor-stub";

#define STUB_UART         UART_NUM_1
#define STUB_TX_GPIO      4
#define STUB_RX_GPIO      5
#define STUB_BAUD         115200
#define STUB_RX_BUF       256
#define STUB_READ_MS      10
#define STUB_IDLE_READS   20 /* 200 ms of silence, then a half frame is dropped */

#define STUB_MIN_DEGREES   17 /* reached while the fan runs */
#define STUB_MAX_DEGREES   26 /* reached while the fan is off */
#define STUB_START_DEGREES 21 /* so the first poll can go either way */

static bool fan_on;

/* The fan cools and the room warms. With the fan on, the reading falls one
 * degree per poll until STUB_MIN_DEGREES and then holds. With the fan off, it
 * climbs one degree per poll until STUB_MAX_DEGREES. The reading only moves when
 * the stub is polled, because the stub speaks only when it is spoken to. */
static int16_t simulated_temperature(void)
{
    static int16_t degrees = STUB_START_DEGREES;

    if (fan_on) {
        if (degrees > STUB_MIN_DEGREES) {
            degrees--;
        }
    } else if (degrees < STUB_MAX_DEGREES) {
        degrees++;
    }
    return degrees;
}

static void send_number(uint8_t type, int16_t number)
{
    uint8_t value[TLV_MAX_VALUE_LEN];
    uint8_t value_len = Tlv_put_decimal(value, sizeof value, number);
    uint8_t frame[TLV_MAX_FRAME_LEN];
    size_t frame_len = Tlv_encode(frame, sizeof frame, type, value, value_len);

    if (frame_len == 0u) {
        ESP_LOGE(TAG, "cannot encode type %c", type);
        return;
    }
    uart_write_bytes(STUB_UART, frame, frame_len);
    ESP_LOGI(TAG, "sent %.*s", (int)frame_len, (const char *)frame);
}

static void handle_frame(const TlvFrame *frame)
{
    ESP_LOGI(TAG, "received type %c, value %.*s",
             frame->type, (int)frame->length, (const char *)frame->value);

    if (frame->type == TLV_TYPE_POLL) {
        send_number((uint8_t)TLV_TYPE_TEMP_REPORT, simulated_temperature());
        return;
    }

    if (frame->type == TLV_TYPE_FAN_SET) {
        int16_t command = 0;

        if (Tlv_get_decimal(frame->value, frame->length, &command) != TLV_OK) {
            ESP_LOGW(TAG, "fan command is not a number, ignoring it");
            return;
        }
        fan_on = (command != 0);
        ESP_LOGI(TAG, "fan is %s", fan_on ? "on" : "off");
        send_number((uint8_t)TLV_TYPE_FAN_STATUS, fan_on ? 1 : 0);
        return;
    }

    ESP_LOGW(TAG, "type %c is not mine, ignoring it", frame->type);
}

void app_main(void)
{
    const uart_config_t config = {
        .baud_rate = STUB_BAUD,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };

    ESP_ERROR_CHECK(uart_driver_install(STUB_UART, STUB_RX_BUF, 0, 0, NULL, 0));
    ESP_ERROR_CHECK(uart_param_config(STUB_UART, &config));
    ESP_ERROR_CHECK(uart_set_pin(STUB_UART, STUB_TX_GPIO, STUB_RX_GPIO,
                                 UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE));

    ESP_LOGI(TAG, "ready on UART%d, TX %d, RX %d, %d baud",
             (int)STUB_UART, STUB_TX_GPIO, STUB_RX_GPIO, STUB_BAUD);

    TlvParser parser = {0};
    TlvFrame frame;
    uint8_t chunk[64];
    uint32_t crc_seen = 0u;
    uint32_t length_seen = 0u;
    int idle_reads = 0;

    for (;;) {
        int received = uart_read_bytes(STUB_UART, chunk, sizeof chunk,
                                       pdMS_TO_TICKS(STUB_READ_MS));

        if (received <= 0) {
            idle_reads++;
            if (idle_reads == STUB_IDLE_READS) {
                /* A sender that stopped mid frame must not eat the next one. */
                Tlv_reset(&parser);
            }
            continue;
        }
        idle_reads = 0;

        for (int i = 0; i < received; i++) {
            if (Tlv_feed(&parser, chunk[i], &frame) == TLV_OK) {
                handle_frame(&frame);
            }
        }

        if ((parser.crc_errors != crc_seen) || (parser.length_errors != length_seen)) {
            crc_seen = parser.crc_errors;
            length_seen = parser.length_errors;
            ESP_LOGW(TAG, "link errors so far: crc %u, length %u",
                     (unsigned)crc_seen, (unsigned)length_seen);
        }
    }
}
