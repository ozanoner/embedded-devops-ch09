#include <stdio.h>

#include "unity.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "esp_err.h"
#include "esp_event.h"

#include "sensor_link.h"
#include "port_stub.h"

static volatile int s_events;
static int32_t s_last_id;
static int16_t s_last_temperature;
static char s_last_reason[64];
static esp_event_loop_handle_t s_loop;

static void on_sensor_link_event(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    (void)arg;
    (void)base;

    s_last_id = id;
    switch (id)
    {
    case SENSOR_LINK_EVENT_TEMPERATURE:
        s_last_temperature = *(const int16_t *)data;
        break;
    case SENSOR_LINK_EVENT_FAILED:
    {
        const char *reason = *(const char *const *)data;
        snprintf(s_last_reason, sizeof s_last_reason, "%s", reason);
        break;
    }
    default:
        break;
    }
    s_events++;
}

static void set_reply(const char *reply)
{
    s_events = 0;
    s_last_id = -1;
    s_last_temperature = 0;
    s_last_reason[0] = '\0';
    TestPort_set_reply(reply);
}

static void await_event(void)
{
    for (int i = 0; (i < 300) && (s_events == 0); i++)
    {
        vTaskDelay(pdMS_TO_TICKS(10));
    }
    TEST_ASSERT_EQUAL_INT(1, s_events);
}

static void expect_failure(const char *reason)
{
    TEST_ASSERT_EQUAL_INT(SENSOR_LINK_EVENT_FAILED, s_last_id);
    TEST_ASSERT_EQUAL_STRING(reason, s_last_reason);
}

void setUp(void)
{
    static int started;
    const esp_event_loop_args_t args = {
        .queue_size = 8,
        .task_name = "test-loop",
        .task_priority = 5,
        .task_stack_size = 3072,
    };

    if (started)
    {
        return;
    }

    TEST_ASSERT_EQUAL_INT(ESP_OK, esp_event_loop_create(&args, &s_loop));
    TEST_ASSERT_EQUAL_INT(ESP_OK, esp_event_handler_register_with(s_loop, SENSOR_LINK_EVENT,
                                                                  ESP_EVENT_ANY_ID, on_sensor_link_event, NULL));
    set_reply("$1022171");
    TEST_ASSERT_EQUAL_INT(ESP_OK, SensorLink_init(s_loop, SensorLink_port()));

    await_event(); /* the task polls as soon as it starts */
    s_events = 0;
    started = 1;
}

TEST_CASE("a silent peer posts a failure event", "[sensor_link]")
{
    set_reply(NULL);
    await_event();

    expect_failure("no reply inside the reply window");
}

TEST_CASE("a reply with a bad checksum posts a failure event", "[sensor_link]")
{
    set_reply("$1022170");
    await_event();

    expect_failure("a frame failed its length or checksum");
}
