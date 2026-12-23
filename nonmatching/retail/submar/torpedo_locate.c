//! PSYQ=3.3 CC1=2.7.2 COMM=true

#include "submar.h"
#include "gte.h"

// 12 lines differ: the original loads the Z of the player before its Y, and the Z of the torpedo last.
// With the Z computed before the Y, in one expression, all loads stand right and only registers differ.
// Finds how far a torpedo is from the player, and where along the axes of the player.
void SubLocateTorpedo(SubTorpedo* torpedo) {
    s32 x, y, z;
    s32 xx, yy, zz;
    s32 zeros;
    s32 shift;
    s32 factor;
    s32 nx, ny, nz;
    s32 row;
    s32 dot;
    s32 py;
    s32 origin;

    shift = torpedo->pos.vx;
    origin = g_SubPlayer.pos.vx;
    x = shift - origin;
    x >>= 12;
    y = torpedo->pos.vy;
    py = g_SubPlayer.pos.vy;
    y -= py;
    y >>= 12;
    origin = g_SubPlayer.pos.vz;
    z = torpedo->pos.vz;
    z -= origin;
    z >>= 12;
    gte_ldir(x, y, z);
    gte_sqr0();
    torpedo->relPos.vx = x;
    torpedo->relPos.vy = y;
    torpedo->relPos.vz = z;
    gte_readmac(xx, yy, zz);
    xx += yy;
    xx += zz;
    gte_mtc2(xx, 30);
    gte_ldir(x, y, z);
    gte_readzeros(zeros);
    zeros = (zeros >> 1) << 1;
    shift = (31 - zeros) / 2;
    SUB_ROOT_PLACE(xx, zeros);
    factor = g_SubInvSqrt[xx - 64];
    gte_mtc2(factor, 8);
    xx = g_SubSqrt[xx - 64];
    gte_gpf0_b();
    xx = (xx << shift) >> 12;
    torpedo->dist = xx;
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
    gte_ldv0(&g_SubPlayer.dir);
    gte_llv0();
    gte_ldv1(&g_SubPlayer.right);
    gte_mfc2(dot, 25);
    gte_llv1_b();
    torpedo->fwdDot = dot;
    __asm__ volatile("mfc2 %0,$25; nop" : "=r"(dot));
    torpedo->sideDot = dot;
}
