#include "tlv.h"

#include <string.h>

/* CRC-8, polynomial 0x07, initial value 0x00, one character at a time. */

static uint8_t crc8_byte(uint8_t crc, uint8_t ch)
{
    crc ^= ch;
    for (int bit = 0; bit < 8; bit++) {
        if ((crc & 0x80u) != 0u) {
            crc = (uint8_t)((crc << 1) ^ 0x07u);
        } else {
            crc = (uint8_t)(crc << 1);
        }
    }
    return crc;
}

static uint8_t crc8(const uint8_t *text, size_t size)
{
    uint8_t crc = 0;

    for (size_t i = 0; i < size; i++) {
        crc = crc8_byte(crc, text[i]);
    }
    return crc;
}

/* 0 to 15, or 0xFF when the character is not a hex digit. */
static uint8_t hex_value(uint8_t ch)
{
    if ((ch >= '0') && (ch <= '9')) {
        return (uint8_t)(ch - '0');
    }
    if ((ch >= 'A') && (ch <= 'F')) {
        return (uint8_t)(ch - 'A' + 10u);
    }
    if ((ch >= 'a') && (ch <= 'f')) {
        return (uint8_t)(ch - 'a' + 10u);
    }
    return 0xFFu;
}

/* 0 to 9, or 0xFF when the character is not a digit. */
static uint8_t digit_value(uint8_t ch)
{
    if ((ch >= '0') && (ch <= '9')) {
        return (uint8_t)(ch - '0');
    }
    return 0xFFu;
}

void Tlv_reset(TlvParser *parser)
{
    if (parser == NULL) {
        return;
    }

    /* The counters survive: they describe the link, not the frame we drop. */
    parser->position = 0u;
    parser->frame_length = 0u;
}

/* Moves buffer[from..position) to the front and returns how many are left. */
static uint8_t compact_from(TlvParser *parser, uint8_t from)
{
    uint8_t kept = (uint8_t)(parser->position - from);

    if (kept != 0u) {
        memmove(parser->buffer, &parser->buffer[from], (size_t)kept);
    }
    return kept;
}

/* After a failed frame, the characters already consumed may hold the start of
   the frame behind it. Keep them, so one corrupted frame does not cost the next. */
static uint8_t drop_to_start_char(TlvParser *parser)
{
    for (uint8_t i = 1u; i < parser->position; i++) {
        if (parser->buffer[i] == TLV_START_CHAR) {
            return compact_from(parser, i);
        }
    }
    return 0u;
}

TlvResult Tlv_feed(TlvParser *parser, uint8_t next_char, TlvFrame *decoded_frame)
{
    if ((parser == NULL) || (decoded_frame == NULL)) {
        return TLV_ERR_FORMAT;
    }

    /* Wait for the start character; anything else is line noise and is dropped. */
    if ((parser->position == 0u) && (next_char != TLV_START_CHAR)) {
        return TLV_INCOMPLETE;
    }

    parser->buffer[parser->position] = next_char;
    parser->position++;

    TlvResult pending = TLV_INCOMPLETE;

    /* One character can leave a whole frame behind, after a failed frame is rescanned. */
    for (;;) {
        if (parser->position < TLV_HEADER_LEN) {
            return pending;
        }

        if (parser->frame_length == 0u) {
            uint8_t high = digit_value(parser->buffer[2]);
            uint8_t low = digit_value(parser->buffer[3]);
            uint8_t value_len = 0xFFu; /* invalid until both digits check out */

            if ((high != 0xFFu) && (low != 0xFFu)) {
                value_len = (uint8_t)((high * 10u) + low);
            }
            if (value_len > TLV_MAX_VALUE_LEN) {
                parser->length_errors++;
                pending = TLV_ERR_LENGTH;
                parser->position = drop_to_start_char(parser);
                continue;
            }
            parser->frame_length = (uint8_t)(TLV_HEADER_LEN + value_len + TLV_CRC_LEN);
        }

        if (parser->position < parser->frame_length) {
            return pending;
        }

        uint8_t value_len = (uint8_t)((digit_value(parser->buffer[2]) * 10u) +
                                      digit_value(parser->buffer[3]));
        uint8_t high = hex_value(parser->buffer[parser->frame_length - 2u]);
        uint8_t low = hex_value(parser->buffer[parser->frame_length - 1u]);
        uint8_t received_crc = (uint8_t)((high << 4) | low);
        uint8_t expected_crc = crc8(parser->buffer,
                                    (size_t)(parser->frame_length - TLV_CRC_LEN));

        if (((high != 0xFFu) && (low != 0xFFu)) && (received_crc == expected_crc)) {
            decoded_frame->type = parser->buffer[1];
            decoded_frame->length = value_len;
            memcpy(decoded_frame->value, &parser->buffer[TLV_HEADER_LEN], (size_t)value_len);

            uint8_t consumed = parser->frame_length;

            parser->frame_length = 0u;
            parser->position = compact_from(parser, consumed);
            return TLV_OK;
        }

        parser->crc_errors++;
        pending = TLV_ERR_CRC;
        parser->position = drop_to_start_char(parser);
        parser->frame_length = 0u;
    }
}

size_t Tlv_encode(uint8_t *buffer, size_t buffer_size,
                  uint8_t type, const uint8_t *value, uint8_t value_len)
{
    static const char hex_digits[] = "0123456789ABCDEF";

    if (buffer == NULL) {
        return 0u;
    }
    if (value_len > TLV_MAX_VALUE_LEN) {
        return 0u;
    }
    if ((value == NULL) && (value_len != 0u)) {
        return 0u;
    }

    size_t frame_len = (size_t)TLV_HEADER_LEN + (size_t)value_len + (size_t)TLV_CRC_LEN;

    if (buffer_size < frame_len) {
        return 0u;
    }

    buffer[0] = (uint8_t)TLV_START_CHAR;
    buffer[1] = type;
    buffer[2] = (uint8_t)('0' + (value_len / 10u));
    buffer[3] = (uint8_t)('0' + (value_len % 10u));
    if (value_len != 0u) {
        memcpy(&buffer[TLV_HEADER_LEN], value, (size_t)value_len);
    }

    uint8_t crc = crc8(buffer, (size_t)TLV_HEADER_LEN + (size_t)value_len);

    buffer[frame_len - 2u] = (uint8_t)hex_digits[crc >> 4];
    buffer[frame_len - 1u] = (uint8_t)hex_digits[crc & 0x0Fu];
    return frame_len;
}

uint8_t Tlv_put_decimal(uint8_t *value, uint8_t value_size, int16_t number)
{
    char reversed[5]; /* five digits carry the widest int16 */
    int32_t magnitude = (number < 0) ? -(int32_t)number : (int32_t)number;
    uint8_t digits = 0u;
    uint8_t used;

    do {
        reversed[digits] = (char)('0' + (magnitude % 10));
        magnitude /= 10;
        digits++;
    } while (magnitude > 0);

    used = (uint8_t)(digits + ((number < 0) ? 1u : 0u));
    if ((value == NULL) || (used > value_size)) {
        return 0u;
    }

    uint8_t at = 0u;

    if (number < 0) {
        value[at] = (uint8_t)'-';
        at++;
    }
    for (uint8_t i = digits; i > 0u; i--) {
        value[at] = (uint8_t)reversed[i - 1u];
        at++;
    }
    return used;
}

TlvResult Tlv_get_decimal(const uint8_t *value, uint8_t value_len, int16_t *number)
{
    uint8_t at = 0u;
    int32_t magnitude = 0;
    int negative = 0;

    if ((value == NULL) || (number == NULL) || (value_len == 0u)) {
        return TLV_ERR_FORMAT;
    }

    if (value[0] == (uint8_t)'-') {
        negative = 1;
        at = 1u;
    }
    if (at == value_len) {
        return TLV_ERR_FORMAT; /* a sign on its own */
    }

    for (; at < value_len; at++) {
        uint8_t digit = digit_value(value[at]);

        if (digit == 0xFFu) {
            return TLV_ERR_FORMAT;
        }
        magnitude = (magnitude * 10) + (int32_t)digit;
        if (magnitude > 32768L) {
            return TLV_ERR_FORMAT; /* wider than int16, stop before the maths wraps */
        }
    }

    if (negative) {
        *number = (int16_t)(-magnitude);
    } else if (magnitude > 32767L) {
        return TLV_ERR_FORMAT;
    } else {
        *number = (int16_t)magnitude;
    }
    return TLV_OK;
}
