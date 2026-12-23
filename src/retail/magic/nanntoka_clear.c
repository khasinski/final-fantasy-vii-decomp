//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

typedef struct NanntokaParticle {
    s16 pad[7];
    s16 active;
    s16 pad2[2];
} NanntokaParticle;

extern NanntokaParticle g_MagicParticles[400];

void MagicClearNanntokaParticles(void) {
    s32 i;

    for (i = 0; i < 400; i++) {
        g_MagicParticles[i].active = 0;
    }
}
