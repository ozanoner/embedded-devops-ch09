/* Unit test for the TLV parser, run on the ESP32. */

#include "unity.h"

#include "tlv.h"

TEST_CASE("a temperature report encodes to $102246A and reads back as 24", "[tlv]")
{
    const uint8_t value[] = "24";
    uint8_t frame[TLV_MAX_FRAME_LEN];
    TlvParser parser = {0};
    TlvFrame decoded;
    TlvResult result = TLV_INCOMPLETE;
    int16_t degrees = 0;
    size_t length;
    size_t i;

    length = Tlv_encode(frame, sizeof frame, (uint8_t)TLV_TYPE_TEMP_REPORT, value, 2u);
    TEST_ASSERT_EQUAL_UINT32(8u, (uint32_t)length);
    TEST_ASSERT_EQUAL_STRING_LEN("$102246A", (const char *)frame, length);

    for (i = 0; i < length; i++) {
        result = Tlv_feed(&parser, frame[i], &decoded);
        if (i < (length - 1u)) {
            TEST_ASSERT_EQUAL_INT(TLV_INCOMPLETE, result);
        }
    }

    TEST_ASSERT_EQUAL_INT(TLV_OK, result);
    TEST_ASSERT_EQUAL_UINT8((uint8_t)TLV_TYPE_TEMP_REPORT, decoded.type);
    TEST_ASSERT_EQUAL_UINT8(2u, decoded.length);
    TEST_ASSERT_EQUAL_STRING_LEN("24", (const char *)decoded.value, decoded.length);
    TEST_ASSERT_EQUAL_INT(TLV_OK, Tlv_get_decimal(decoded.value, decoded.length, &degrees));
    TEST_ASSERT_EQUAL_INT16(24, degrees);
}
