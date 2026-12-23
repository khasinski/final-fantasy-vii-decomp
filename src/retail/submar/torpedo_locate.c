//! PSYQ=3.3 CC1=2.7.2 COMM=true

#include "submar.h"
#include "gte.h"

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

    x = (torpedo->pos.vx - g_SubPlayer.pos.vx) >> 12;
    y = (torpedo->pos.vy - g_SubPlayer.pos.vy) >> 12;
    z = (torpedo->pos.vz - g_SubPlayer.pos.vz) >> 12;
    gte_ldir(x, y, z);
    gte_sqr0();
    torpedo->relPos.vx = x;
    torpedo->relPos.vy = y;
    torpedo->relPos.vz = z;
    gte_mfc2(xx, 25);
    gte_mfc2(yy, 26);
    gte_mfc2(zz, 27);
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
    gte_mfc2(nx, 25);
    gte_mfc2(ny, 26);
    gte_mfc2(nz, 27);
    nx >>= shift;
    ny >>= shift;
    nz >>= shift;

    // The way from the player as a matrix, whose first line is multiplied with the axes.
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
    gte_mfc2_n(dot, 25);
    torpedo->sideDot = dot;
}
