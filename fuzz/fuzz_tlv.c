#include <stddef.h>
#include <stdint.h>
#include "tlv.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    TlvParser parser = {0};
    TlvFrame frame;

    for (size_t i = 0; i < size; i++)
    {
        if (Tlv_feed(&parser, data[i], &frame) == TLV_OK)
        {
            if (frame.type == (uint8_t)TLV_TYPE_TEMP_REPORT)
            {
                int16_t degrees;
                Tlv_get_decimal(frame.value, frame.length, &degrees);
            }
        }
    }
    return 0;
}
