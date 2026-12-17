#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "driver/uart.h"
#include "esp_err.h"

typedef struct
{
    uint32_t baud;
    uart_word_length_t data_bits;
    uart_parity_t parity;
    uart_stop_bits_t stop_bits;
    bool invert;
} StubLinkSettings;

esp_err_t StubLink_init(void);
StubLinkSettings StubLink_normal(void);
esp_err_t StubLink_apply(const StubLinkSettings *settings);
int StubLink_read(uint8_t *data, size_t max_len, uint32_t timeout_ms);
int StubLink_write(const uint8_t *data, size_t len);
