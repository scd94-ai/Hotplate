#pragma once
#include <stdbool.h>
#include <stdint.h>

/* Simulation only. Output is requested permille for a virtual load.
   All temperatures in tenths of a degree C. */
typedef enum { IDLE, RAMP, HOLD, COOLING, TRIPPED } Phase;
typedef enum { OK, SENSOR, LIMIT, LATE, NO_RISE, TIMEOUT, INTERLOCK } Fault;
typedef struct {
    Phase phase;
    Fault fault;
    int target, demand, baseline, integral;
    uint32_t last, start, check, held;
} Controller;
typedef struct {
    int temp;
    bool valid, permit, start, stop;
} Sample;

void Control_Init(Controller *c);
int Control_Step(Controller *c, uint32_t now_ms, Sample s);
