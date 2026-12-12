#pragma once

#include <stddef.h>
#include <stdint.h>

/* One frame is one printable line, so a serial monitor shows it as text:
 *
 *   $ | TYPE (one digit) | LEN (two digits) | VALUE (LEN characters) | CRC (two hex digits)
 *
 * LEN is decimal, 00 to 16. The CRC-8 covers every character from the $ up to
 * and including the last value character, and is written as two hex digits. */

#define TLV_START_CHAR    '$'
#define TLV_HEADER_LEN    4u  /* $, one type digit, two length digits */
#define TLV_MAX_VALUE_LEN 16u /* longest value the protocol carries, in characters */
#define TLV_CRC_LEN       2u  /* two hex digits */
#define TLV_MAX_FRAME_LEN (TLV_HEADER_LEN + TLV_MAX_VALUE_LEN + TLV_CRC_LEN)

typedef enum {
    TLV_OK = 0,
    TLV_INCOMPLETE,
    TLV_ERR_FORMAT,
    TLV_ERR_LENGTH,
    TLV_ERR_CRC,
} TlvResult;

/* The type field is one printable character, so the constants are characters. */
typedef enum {
    TLV_TYPE_TEMP_REPORT = '1',
    TLV_TYPE_FAN_SET = '2',
    TLV_TYPE_FAN_STATUS = '3',
    TLV_TYPE_POLL = '4',
} TlvType;

typedef struct {
    uint8_t type;   /* the type character, as received */
    uint8_t length; /* characters in value */
    uint8_t value[TLV_MAX_VALUE_LEN];
} TlvFrame;

/* Zero it before the first character: TlvParser parser = {0}; */
typedef struct {
    uint8_t buffer[TLV_MAX_FRAME_LEN];
    uint8_t position;     /* characters buffered so far */
    uint8_t frame_length; /* total characters, zero while the length digits are unread */
    uint32_t crc_errors;
    uint32_t length_errors;
} TlvParser;

/* Streaming: call once per character as characters arrive. decoded_frame is
   written only when a whole, valid frame has landed; TLV_INCOMPLETE means keep
   feeding. A frame that fails its checks is dropped and its characters are
   rescanned for the next $, so one corrupted frame does not cost the next. */
TlvResult Tlv_feed(TlvParser *parser, uint8_t next_char, TlvFrame *decoded_frame);

/* Abandons a half-received frame and keeps the error counters. The link layer
   calls this when a reply deadline passes, so the next frame starts clean. */
void Tlv_reset(TlvParser *parser);

/* Builds one frame into buffer and returns the characters written, or 0 when
   the frame does not fit. _size is the room available, _len is a character
   count. */
size_t Tlv_encode(uint8_t *buffer, size_t buffer_size,
                  uint8_t type, const uint8_t *value, uint8_t value_len);

/* Decimal text for the value field. put_decimal returns the characters used, or
   0 when the number does not fit in value_size. get_decimal returns TLV_OK and
   stores the number, or TLV_ERR_FORMAT when the text is not a decimal number or
   is wider than int16. */
uint8_t Tlv_put_decimal(uint8_t *value, uint8_t value_size, int16_t number);
TlvResult Tlv_get_decimal(const uint8_t *value, uint8_t value_len, int16_t *number);
