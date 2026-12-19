#pragma once

#include <stdbool.h>
#include <stdint.h>

bool Stress_active(void);
void Stress_toggle(void);
void Stress_step(void);
uint32_t Stress_frames_per_pass(void);
