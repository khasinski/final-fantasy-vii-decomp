//! PSYQ=3.5
//! GUIDE: PSYQ=4.0 CC1=2.6.3 O=1 G=8 COMM=true
#include "libspu_private.h"

u_long SpuSetNoiseVoice(long on_off, u_long voice_bit) {
    return _SpuSetAnyVoice(on_off, voice_bit, 0xCA, 0xCB);
}
