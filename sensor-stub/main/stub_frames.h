#pragma once

#include "tlv.h"

void StubFrames_handle(const TlvFrame *frame);

void StubFrames_send_temperature(void);

void StubFrames_send_temperature_quiet(void);
