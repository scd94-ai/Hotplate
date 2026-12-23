#include "inputs.h"

void Inputs_Init(Inputs *s, unsigned ab)
{
    *s = (Inputs){.ab = ab & 3u};
}

unsigned Inputs_Update(Inputs *s, uint32_t now, unsigned keys, unsigned ab)
{
    unsigned down = 0;
    for (unsigned i = 0; i < 3; ++i) {
        uint8_t bit = (uint8_t)(1u << i);
        if ((keys ^ s->candidate) & bit) {
            s->candidate ^= bit;
            s->changed[i] = now;
        } else if (((s->candidate ^ s->stable) & bit) && now - s->changed[i] >= 20u) {
            s->stable ^= bit;
            if (s->stable & bit) {
                ++s->presses[i];
                down |= bit;
            }
        }
    }
    /* A full quadrature cycle is four transitions. Backtracking cancels
       switch bounce. Discard a partial cycle if both lines changed at once. */
    static const int8_t delta[16] = {0,1,-1,0, -1,0,0,1, 1,0,0,-1, 0,-1,1,0};
    ab &= 3u;
    if ((s->ab ^ ab) == 3u) s->phase = 0;
    else s->phase += delta[4u * s->ab + ab];
    s->ab = (uint8_t)ab;
    if (s->phase == 4 || s->phase == -4) {
        if (s->phase > 0 && s->steps < 9999) ++s->steps;
        if (s->phase < 0 && s->steps > -9999) --s->steps;
        s->phase = 0;
    }
    return down;
}
