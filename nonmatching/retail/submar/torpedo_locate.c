//! PSYQ=3.3 CC1=2.7.2 COMM=true
#include "gte.h"
#include "submar.h"

// Where the torpedo is as seen from the player: the distance, and the products of the direction
// with the axes of the submarine for the sound.
void SubLocateTorpedo(SubTorpedo* torpedo) {
    s32 sum;
    s32 yy;
    s32 zz;
    s32 zeros;
    s32 shift;
    s32 nx;
    s32 ny;
    s32 nz;
    s32 x;
    s32 y;
    s32 z;
    s32 factor;
    s32 row;
    s32 value;

    x = (torpedo->pos.vx - g_SubPlayer.pos.vx) >> 12;
    y = (torpedo->pos.vy - g_SubPlayer.pos.vy) >> 12;
    z = (torpedo->pos.vz - g_SubPlayer.pos.vz) >> 12;
    gte_ldir(x, y, z);
    gte_sqr0();
    torpedo->relPos.vx = x;
    torpedo->relPos.vy = y;
    torpedo->relPos.vz = z;
    gte_readmac(sum, yy, zz);
    sum += yy;
    sum += zz;
    gte_mtc2(sum, 30);
    gte_ldir(x, y, z);
    gte_readzeros(zeros);
    zeros = (zeros >> 1) << 1;
    shift = (31 - zeros) / 2;
    if (zeros == 32) {
        sum = 0;
    }
    if (zeros < 24) {
        sum >>= 24 - zeros;
    } else {
        sum <<= zeros - 24;
    }
    factor = g_SubInvSqrt[sum - 64];
    gte_mtc2(factor, 8);
    sum = g_SubSqrt[sum - 64];
    gte_gpf0_b();
    sum = (sum << shift) >> 12;
    torpedo->dist = sum;
    gte_readmac(nx, ny, nz);
    nx >>= shift;
    ny >>= shift;
    nz >>= shift;
    row = (nx & 0xFFFF) | (ny << 16);
    gte_ctc2(row, 8);
    row = (nz & 0xFFFF) | (-nx << 16);
    gte_ctc2(row, 9);
    row = (-ny & 0xFFFF) | (-nz << 16);
    gte_ctc2(row, 10);
    __asm__ volatile("lwc2 $0,0(%0); lwc2 $1,4(%0)" : : "r"(&g_SubPlayer.dir));
    __asm__ volatile("nop; nop; .word 0x4A4A6012");
    __asm__ volatile("lwc2 $2,0(%0); lwc2 $3,4(%0)" : : "r"(&g_SubPlayer.right));
    __asm__ volatile("mfc2 %0,$25" : "=r"(value));
    __asm__ volatile(".word 0x4A4AE012");
    torpedo->fwdDot = value;
    __asm__ volatile("mfc2 %0,$25; nop" : "=r"(value));
    torpedo->sideDot = value;
}
