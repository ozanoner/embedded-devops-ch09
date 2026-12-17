#include "stub_link.h"

#include "freertos/FreeRTOS.h"
#include "esp_log.h"

static const char *TAG = "sensor-stub";

#define STUB_UART     UART_NUM_1
#define STUB_TX_GPIO  4
#define STUB_RX_GPIO  5
#define STUB_BAUD     115200
#define STUB_RX_BUF   256

#define INVERT_MASK UART_SIGNAL_TXD_INV

StubLinkSettings StubLink_normal(void)
{
    const StubLinkSettings settings = {
        .baud = STUB_BAUD,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .invert = false,
    };

    return settings;
}

esp_err_t StubLink_apply(const StubLinkSettings *settings)
{
    const uart_config_t config = {
        .baud_rate = (int)settings->baud,
        .data_bits = settings->data_bits,
        .parity = settings->parity,
        .stop_bits = settings->stop_bits,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };
    esp_err_t err;

    err = uart_param_config(STUB_UART, &config);
    if (err != ESP_OK)
    {
        return err;
    }
    err = uart_set_line_inverse(STUB_UART, settings->invert ? INVERT_MASK : 0u);
    if (err != ESP_OK)
    {
        return err;
    }
    uart_flush_input(STUB_UART);
    return ESP_OK;
}

esp_err_t StubLink_init(void)
{
    const StubLinkSettings normal = StubLink_normal();
    esp_err_t err;

    err = uart_driver_install(STUB_UART, STUB_RX_BUF, 0, 0, NULL, 0);
    if (err != ESP_OK)
    {
        return err;
    }
    err = uart_set_pin(STUB_UART, STUB_TX_GPIO, STUB_RX_GPIO,
                       UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
    if (err != ESP_OK)
    {
        return err;
    }
    err = StubLink_apply(&normal);
    if (err != ESP_OK)
    {
        return err;
    }

    ESP_LOGI(TAG, "ready on UART%d, TX %d, RX %d, %d baud",
             (int)STUB_UART, STUB_TX_GPIO, STUB_RX_GPIO, STUB_BAUD);
    return ESP_OK;
}

int StubLink_read(uint8_t *data, size_t max_len, uint32_t timeout_ms)
{
    return uart_read_bytes(STUB_UART, data, max_len, pdMS_TO_TICKS(timeout_ms));
}

int StubLink_write(const uint8_t *data, size_t len)
{
    return uart_write_bytes(STUB_UART, data, len);
}
