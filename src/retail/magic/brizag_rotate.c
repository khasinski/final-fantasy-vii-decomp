//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

extern s16 g_MagicSines[1025]; // a quarter of the circle

s32 MagicSine(s16 angle) {
    s32 sine;

    angle &= 0xFFF;
    if (angle < 0x800) {
        if (angle < 0x400) {
            sine = g_MagicSines[angle];
        } else {
            sine = g_MagicSines[0x800 - angle];
        }
    } else {
        if (angle < 0xC00) {
            sine = -g_MagicSines[angle - 0x800];
        } else {
            sine = -g_MagicSines[0x1000 - angle];
        }
    }
    return sine;
}

s32 MagicCosine(s16 angle) {
    s32 cosine;

    angle &= 0xFFF;
    if (angle < 0x800) {
        if (angle < 0x400) {
            cosine = g_MagicSines[0x400 - angle];
        } else {
            cosine = -g_MagicSines[angle - 0x400];
        }
    } else {
        if (angle < 0xC00) {
            cosine = -g_MagicSines[0xC00 - angle];
        } else {
            cosine = g_MagicSines[angle - 0xC00];
        }
    }
    return cosine;
}

// Rotation around the three axes, then a scale for each column.
void MagicRotateScale(s16* angles, MATRIX* matrix, VECTOR* scale) {
    s32 cosX = MagicCosine(angles[0]);
    s32 cosY = MagicCosine(angles[1]);
    s32 cosZ = MagicCosine(angles[2]);
    s32 sinX = MagicSine(angles[0]);
    s32 sinY = MagicSine(angles[1]);
    s32 sinZ = MagicSine(angles[2]);
    s32 m00 = (((cosZ * cosY) >> 12) * scale->vx) >> 12;
    s32 m10 = ((((sinZ * cosX) >> 12) - ((((cosZ * -sinY) >> 12) * sinX) >> 12)) * scale->vx) >> 12;
    s32 m20 = ((((sinZ * sinX) >> 12) + ((((cosZ * -sinY) >> 12) * cosX) >> 12)) * scale->vx) >> 12;
    s32 m01 = (((-sinZ * cosY) >> 12) * scale->vy) >> 12;
    s32 m11 = ((((cosZ * cosX) >> 12) + ((((sinZ * -sinY) >> 12) * sinX) >> 12)) * scale->vy) >> 12;
    s32 m21 = ((((cosZ * sinX) >> 12) - ((((sinZ * -sinY) >> 12) * cosX) >> 12)) * scale->vy) >> 12;
    s32 m02 = (sinY * scale->vz) >> 12;
    s32 m12 = (((-cosY * sinX) >> 12) * scale->vz) >> 12;
    s32 m22 = (((cosY * cosX) >> 12) * scale->vz) >> 12;

    matrix->m[0][0] = m00;
    matrix->m[1][0] = m10;
    matrix->m[2][0] = m20;
    matrix->m[0][1] = m01;
    matrix->m[1][1] = m11;
    matrix->m[2][1] = m21;
    matrix->m[0][2] = m02;
    matrix->m[1][2] = m12;
    matrix->m[2][2] = m22;
}
