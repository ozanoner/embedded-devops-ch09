#include "stress.h"

#include "esp_log.h"

static const char *TAG = "sensor-stub";

#define PASS_MS 10u

/* One main loop pass takes PASS_MS, so a rate is sent as rate / (1000 / PASS_MS)
 * frames per pass. Every rate is a multiple of that step. */
static const uint32_t s_rates[] = {100, 200, 400, 800, 1400};

#define STEP_COUNT (sizeof s_rates / sizeof s_rates[0])

static bool s_active;
static size_t s_index;

static void report_mode(void)
{
    ESP_LOGI(TAG, "stress %u of %u: %u frames/s", (unsigned)(s_index + 1u),
             (unsigned)STEP_COUNT, (unsigned)s_rates[s_index]);
}

bool Stress_active(void)
{
    return s_active;
}

void Stress_toggle(void)
{
    if (s_active)
    {
        s_active = false;
        ESP_LOGI(TAG, "normal mode");
        return;
    }

    s_active = true;
    s_index = 0u;
    ESP_LOGI(TAG, "stress mode, %u steps of 10 s each", (unsigned)STEP_COUNT);
    for (size_t i = 0; i < STEP_COUNT; i++)
    {
        ESP_LOGI(TAG, "  %2u: %u frames/s", (unsigned)(i + 1u), (unsigned)s_rates[i]);
    }
    report_mode();
}

void Stress_step(void)
{
    if (!s_active)
    {
        return;
    }
    if ((s_index + 1u) == STEP_COUNT)
    {
        s_active = false;
        ESP_LOGI(TAG, "normal mode");
        return;
    }
    s_index++;
    report_mode();
}

uint32_t Stress_frames_per_pass(void)
{
    return s_rates[s_index] / (1000u / PASS_MS);
}
