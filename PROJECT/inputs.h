#pragma once
#include <stdint.h>

enum { S2_KEY = 1, S3_KEY = 2, KNOB_KEY = 4 };
typedef struct {
    uint32_t changed[3];
    uint8_t stable, candidate, ab;
    int8_t phase;
    int16_t steps;
    uint16_t presses[3];
} Inputs;

void Inputs_Init(Inputs *s, unsigned ab);
/* Bits 0..2 are pressed-high logical keys. Returns debounced rising edges. */
unsigned Inputs_Update(Inputs *s, uint32_t now, unsigned keys, unsigned ab);
