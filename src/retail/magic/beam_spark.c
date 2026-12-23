//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define SPARK_COUNT 200

typedef struct {
    s16 active;
    s16 radius;
    s16 angle;
    s16 frame;
} MagicSpark;

extern MagicSpark g_MagicSparks[SPARK_COUNT];

// A free spark, or NULL when all are in use.
MagicSpark* MagicNewSpark(void) {
    s16 i;

    for (i = 0; i < SPARK_COUNT; i++) {
        if (g_MagicSparks[i].active == 0) {
            g_MagicSparks[i].active = 1;
            g_MagicSparks[i].frame = 0;
            return &g_MagicSparks[i];
        }
    }
    return NULL;
}
