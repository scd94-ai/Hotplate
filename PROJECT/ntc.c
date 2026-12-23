#include "ntc.h"
#include <stdint.h>

/* B57550G1103F000, TDK R/T 8307, 0..250 C in 5 C steps.
   Expected ADC counts x256 = round(4095 * 256 * ratio / (1 + ratio)).
   ratio is R(T)/R25. Assumes R7 = R25 and VREF = divider supply.
   Fractional knots avoid turning adjacent high-temperature points into
   identical codes. They cannot recover resolution lost in the ADC. */
static const uint32_t knots[] = {
    772620u, 725958u, 676786u, 626070u, 574867u, 524160u,
    474897u, 427843u, 383577u, 342499u, 304831u, 270623u,
    239824u, 212286u, 187800u, 166119u, 146981u, 130142u,
    115336u, 102336u, 90927u, 80914u, 72122u, 64398u,
    57604u, 51623u, 46350u, 41694u, 37578u, 33932u,
    30698u, 27823u, 25263u, 22982u, 20943u, 19119u,
    17484u, 16015u, 14694u, 13503u, 12430u, 11458u,
    10579u, 9781u, 9057u, 8397u, 7797u, 7249u,
    6748u, 6290u, 5871u,
};

bool Ntc_DeciC(int code, int *out)
{
    if (!out || code < 0 || code > 4095) return false;
    uint32_t sample = (uint32_t)code * 256u;
    if (sample > knots[0]) return false;
    for (unsigned i = 1; i < sizeof knots / sizeof knots[0]; ++i) {
        if (sample >= knots[i]) {
            uint32_t width = knots[i-1] - knots[i];
            uint32_t part = (50u * (knots[i-1] - sample) + width / 2u) / width;
            *out = (int)(50u * (i - 1u) + part);
            return true;
        }
    }
    return false;
}
