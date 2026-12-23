#include "control.h"

/* Illustrative low-temperature experiment for host tests. These constants
   are deliberately independent of any real heater's rating or calibration. */
enum { SETPOINT = 600, CEILING = 750, COLD = 350, MAX_OUTPUT = 400 };

void Control_Init(Controller *c)
{
    *c = (Controller){.phase=IDLE, .target=SETPOINT};
}

static int trip(Controller *c, Fault fault)
{
    c->phase = TRIPPED;
    c->fault = fault;
    c->demand = 0;
    return 0;
}

int Control_Step(Controller *c, uint32_t now, Sample s)
{
    uint32_t dt = now - c->last;
    c->last = now;
    c->demand = 0;
    if (c->phase == TRIPPED) return 0;
    if (!s.valid || s.temp < 0) return trip(c, SENSOR);
    if (s.temp >= CEILING) return trip(c, LIMIT);
    if (s.stop) {
        c->phase = COOLING;
        return 0;
    }
    if (c->phase == COOLING) {
        if (s.temp <= COLD) c->phase = IDLE;
        return 0;
    }
    if (c->phase == IDLE) {
        /* start is a one-shot edge supplied by the caller. */
        if (!s.start || s.temp > COLD) return 0;
        c->start = c->check = now;
        c->baseline = s.temp;
        c->integral = 0;
        c->phase = RAMP;
        dt = 0;
    }
    if (!s.permit) return trip(c, INTERLOCK);
    if (dt > 300u) return trip(c, LATE);
    if (now - c->start >= 180000u) return trip(c, TIMEOUT);

    int error = c->target - s.temp;
    if (error <= 10 && error >= -10) {
        if (c->phase == RAMP) {
            c->phase = HOLD;
            c->held = now;
        }
        if (now - c->held >= 30000u) {
            c->phase = COOLING;
            return 0;
        }
    } else {
        c->phase = RAMP;
    }
    if (error < 50) {
        c->check = now;
        c->baseline = s.temp;
    } else if (now - c->check >= 10000u) {
        if (s.temp < c->baseline + 10) return trip(c, NO_RISE);
        c->check = now;
        c->baseline = s.temp;
    }

    /* Bounded PI, integral in tenths-of-degree milliseconds. Stop
       accumulating positive error while the output is saturated. */
    int p = 3 * error;
    if (error < 0 || p + c->integral / 2000 < MAX_OUTPUT) {
        c->integral += error * (int)dt;
        if (c->integral < 0) c->integral = 0;
        if (c->integral > MAX_OUTPUT * 2000) c->integral = MAX_OUTPUT * 2000;
    }
    int out = p + c->integral / 2000;
    if (out > MAX_OUTPUT) out = MAX_OUTPUT;
    if (out < 0 || error < -10) out = 0;
    c->demand = out;
    return out;
}
