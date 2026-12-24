#ifndef MAGIC_BEAM_SPARK_H
#define MAGIC_BEAM_SPARK_H

#include "effect.h"

#define SPARK_COUNT 200

// A spark that circles a beam (awa, pink), or a grain of pollen (suna).
typedef struct {
    s16 active;
    s16 radius;
    s16 angle;
    s16 frame;
} MagicSpark;

extern MagicSpark g_MagicSparks[SPARK_COUNT];

MagicSpark* MagicNewSpark(void);

#endif
