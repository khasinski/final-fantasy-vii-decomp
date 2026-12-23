#ifndef RETAIL_SUBMAR_VECTOR_INC
#define RETAIL_SUBMAR_VECTOR_INC

#include "submar.h"
#include "gte.h"

// The angle of a direction, from -2048 to 2048.
static s32 SubAtan2(s32 y, s32 x) {
    s32 a = y;
    s32 b;
    s32 swapped;
    s32 angle;

    if (y < 0) {
        a = -y;
    }
    b = x;
    if (x < 0) {
        b = -x;
    }
    if (b == 0) {
        if (a == 0) {
            return 0;
        }
        angle = 0x400;
    } else {
        swapped = 0;
        if (a >= b) {
            swapped = b;
            b = a;
            a = swapped;
            swapped = 1;
        }
        if (a <= 0x1FFFFF) {
            a <<= 10;
        } else {
            b >>= 10;
        }
        __asm__ volatile("div $0,%1,%2; nop; mflo %0" : "=r"(b) : "r"(a), "r"(b));
        b &= 0x3FF;
        angle = g_SubAtan[b];
        if (swapped == 1) {
            angle = 0x400 - angle;
        }
    }
    if (x < 0) {
        angle = 0x800 - angle;
    }
    if (y < 0) {
        angle = -angle;
    }
    return angle;
}

// Gives a vector the length 0x1000 and returns the length it had.
static s32 SubNormalize(VECTOR* v) {
    s32 xx, yy, zz;
    s32 zeros;
    s32 shift;
    s32 nx, ny, nz;
    s32 x, y, z;
    s32 factor;

    x = v->vx;
    y = v->vy;
    z = v->vz;
    gte_ldir(x, y, z);
    gte_sqr0();
    gte_readmac(xx, yy, zz);
    xx += yy;
    xx += zz;
    gte_mtc2(xx, 30);
    gte_ldir(x, y, z);
    gte_readzeros(zeros);
    zeros = (zeros >> 1) << 1;
    shift = (31 - zeros) / 2;
    if (zeros == 32) {
        xx = 0;
    }
    if (zeros < 24) {
        xx >>= 24 - zeros;
    } else {
        xx <<= zeros - 24;
    }
    factor = g_SubInvSqrt[xx - 64];
    gte_mtc2(factor, 8);
    xx = g_SubSqrt[xx - 64];
    gte_gpf0_b();
    xx = (xx << shift) >> 12;
    gte_readmac(nx, ny, nz);
    v->vx = nx >> shift;
    v->vy = ny >> shift;
    v->vz = nz >> shift;
    return xx;
}

#endif
