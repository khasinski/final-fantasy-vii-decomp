#ifndef RETAIL_SNOW_YAW_H
#define RETAIL_SNOW_YAW_H

#include <common.h>
#include <libgte.h>

typedef struct {
    u16 sin;
    u16 cos;
} SnowSinCos;

extern SnowSinCos g_SnowSinCos[4096];

static inline void SnowYawMatrixAt(SnowSinCos* entry, MATRIX* mat) {
    s32 sinVal = entry->sin;
    s32 cosVal = entry->cos;
    s16* m = (s16*)mat;

    m[1] = 0;
    m[3] = 0;
    m[4] = 0x1000;
    m[5] = 0;
    m[0] = cosVal;
    m[2] = sinVal;
    m[6] = -sinVal;
    m[7] = 0;
    m[8] = cosVal;
}

// Builds a rotation around the Y axis from the table of the executable.
static inline void SnowYawMatrix(s16 angle, MATRIX* mat) {
    SnowYawMatrixAt(&g_SnowSinCos[angle & 0xFFF], mat);
}

#endif
