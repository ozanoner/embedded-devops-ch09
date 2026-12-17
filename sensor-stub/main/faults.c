#include "faults.h"

#include "esp_err.h"
#include "esp_log.h"

#include "stub_link.h"

static const char *TAG = "sensor-stub";

static const uint32_t s_baus[] = {
    109440,
    103680,
    97920,
};

static const char *const s_names[] = {
    "baud 95%",
    "baud 90%",
    "baud 85%",
    "data bits 7",
    "parity even",
    "stop bits 2",
    "line inverse",
};

#define BAUD_COUNT  (sizeof s_baus / sizeof s_baus[0])
#define FAULT_COUNT (sizeof s_names / sizeof s_names[0])

static bool s_active;
static size_t s_index;

static StubLinkSettings fault_settings(size_t index)
{
    StubLinkSettings settings = StubLink_normal();

    if (index < BAUD_COUNT)
    {
        settings.baud = s_baus[index];
    }
    else if (index == BAUD_COUNT)
    {
        settings.data_bits = UART_DATA_7_BITS;
    }
    else if (index == (BAUD_COUNT + 1u))
    {
        settings.parity = UART_PARITY_EVEN;
    }
    else if (index == (BAUD_COUNT + 2u))
    {
        settings.stop_bits = UART_STOP_BITS_2;
    }
    else
    {
        settings.invert = true;
    }
    return settings;
}

static void apply_index(size_t index)
{
    const StubLinkSettings settings = fault_settings(index);
    esp_err_t err;

    err = StubLink_apply(&settings);
    if (err != ESP_OK)
    {
        ESP_LOGE(TAG, "fault %u of %u could not be applied: %s",
                 (unsigned)(index + 1u), (unsigned)FAULT_COUNT, esp_err_to_name(err));
        return;
    }
    ESP_LOGI(TAG, "fault %u of %u: %s",
             (unsigned)(index + 1u), (unsigned)FAULT_COUNT, s_names[index]);
}

static void restore_normal(void)
{
    const StubLinkSettings normal = StubLink_normal();

    StubLink_apply(&normal);
    s_active = false;
    ESP_LOGI(TAG, "normal mode");
}

bool Faults_active(void)
{
    return s_active;
}

void Faults_toggle(void)
{
    if (s_active)
    {
        restore_normal();
        return;
    }

    s_active = true;
    s_index = 0u;
    ESP_LOGI(TAG, "fault mode, %u entries of 10 s each", (unsigned)FAULT_COUNT);
    for (size_t i = 0; i < FAULT_COUNT; i++)
    {
        ESP_LOGI(TAG, "  %2u: %s", (unsigned)(i + 1u), s_names[i]);
    }
    apply_index(s_index);
}

void Faults_step(void)
{
    if (!s_active)
    {
        return;
    }
    if ((s_index + 1u) == FAULT_COUNT)
    {
        restore_normal();
        return;
    }
    s_index++;
    apply_index(s_index);
}
