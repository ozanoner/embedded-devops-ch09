/* The port the test image links in place of the UART: answers each poll with
 * the frame the test set, or stays silent. */

#include <string.h>

#include "sensor_link.h"
#include "port_stub.h"

static const char *s_reply;
static size_t s_reply_pos;

static esp_err_t port_open(void)
{
    s_reply_pos = 0u;
    return ESP_OK;
}

static size_t port_send(const uint8_t *data, size_t len)
{
    (void)data;

    s_reply_pos = 0u;
    return len;
}

static int port_read(uint8_t *data, size_t max_len, int timeout_ms)
{
    size_t left = (s_reply == NULL) ? 0u : (strlen(s_reply) - s_reply_pos);
    size_t take;

    (void)timeout_ms;

    if ((left == 0u) || (max_len == 0u)) {
        return 0;
    }
    take = (left < max_len) ? left : max_len;
    memcpy(data, &s_reply[s_reply_pos], take);
    s_reply_pos += take;
    return (int)take;
}

const SensorLinkPort *SensorLink_port(void)
{
    static const SensorLinkPort port = { port_open, port_send, port_read };

    return &port;
}

void TestPort_set_reply(const char *reply)
{
    s_reply = reply;
    s_reply_pos = 0u;
}
