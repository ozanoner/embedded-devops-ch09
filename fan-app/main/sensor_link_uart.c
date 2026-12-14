/* The ESP32 port of the sensor link: UART1, crossed with sensor-stub.
 *
 *   fan-app TX, GPIO5 -> stub RX
 *   fan-app RX, GPIO4 <- stub TX
 *   ground to ground
 */

#include "sensor_link.h"

#include "freertos/FreeRTOS.h"
#include "driver/uart.h"

#define PORT_UART    UART_NUM_1
#define PORT_TX_GPIO 5
#define PORT_RX_GPIO 4
#define PORT_BAUD    115200
#define PORT_RX_BUF  256

static size_t uart_send(const uint8_t *data, size_t len)
{
    int written = uart_write_bytes(PORT_UART, data, len);

    return (written < 0) ? 0u : (size_t)written;
}

static int uart_read(uint8_t *data, size_t max_len, int timeout_ms)
{
    return uart_read_bytes(PORT_UART, data, max_len, pdMS_TO_TICKS(timeout_ms));
}

static esp_err_t uart_open(void)
{
    const uart_config_t config = {
        .baud_rate = PORT_BAUD,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };
    esp_err_t err = uart_driver_install(PORT_UART, PORT_RX_BUF, 0, 0, NULL, 0);

    if (err != ESP_OK) {
        return err;
    }
    err = uart_param_config(PORT_UART, &config);
    if (err != ESP_OK) {
        return err;
    }
    return uart_set_pin(PORT_UART, PORT_TX_GPIO, PORT_RX_GPIO,
                        UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
}

const SensorLinkPort *SensorLink_port(void)
{
    static const SensorLinkPort port = { uart_open, uart_send, uart_read };

    return &port;
}
