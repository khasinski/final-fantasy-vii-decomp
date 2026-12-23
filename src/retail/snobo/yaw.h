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

    mat->m[0][1] = 0;
    mat->m[1][0] = 0;
    mat->m[1][1] = 0x1000;
    mat->m[1][2] = 0;
    mat->m[0][2] = sinVal;
    sinVal = -sinVal;
    mat->m[0][0] = cosVal;
    mat->m[2][0] = sinVal;
    mat->m[2][1] = 0;
    mat->m[2][2] = cosVal;
}

// Builds a rotation around the Y axis from the table of the executable.
static inline void SnowYawMatrix(s16 angle, MATRIX* mat) {
    SnowYawMatrixAt(&g_SnowSinCos[angle & 0xFFF], mat);
}

#endif
