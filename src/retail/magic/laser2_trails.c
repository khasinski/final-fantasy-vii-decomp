//! PSYQ=3.3 CC1=2.6.3
#include "laser2.h"

// Every piece of a trail is an upright band that fades out within 8 frames.
void MagicDrawLaserTrails(void) {
    s16 i;
    SVECTOR v0;
    SVECTOR v1;
    SVECTOR v2;
    SVECTOR v3;
    s32 p;
    s32 flag;
    s32 otz;
    POLY_G4* poly;
    Laser2Trail* trail;
    s16 level;

    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    for (i = 0; i < 500; i++) {
        if (g_MagicTrails[i].active != 0) {
            trail = &g_MagicTrails[i];
            v0.vx = trail->p0.vx;
            v0.vy = trail->p0.vy + 20;
            v0.vz = trail->p0.vz;
            v2.vx = trail->p0.vx;
            v2.vy = trail->p0.vy - 20;
            v2.vz = trail->p0.vz;
            v1.vx = trail->p1.vx;
            v1.vy = trail->p1.vy + 20;
            v1.vz = trail->p1.vz;
            v3.vx = trail->p1.vx;
            v3.vy = trail->p1.vy - 20;
            v3.vz = trail->p1.vz;

            poly = g_MagicPrimBuffer;
            otz = RotAverage4(&v0, &v1, &v2, &v3, (long*)&poly->x0, (long*)&poly->x1, (long*)&poly->x2,
                              (long*)&poly->x3, &p, &flag);
            if (otz > 0) {
                poly->code = 0x3A;
                poly->tag = 8 << 24;
                level = 0x80 - g_MagicTrails[i].frame * 16;
                poly->r0 = poly->r1 = poly->r2 = poly->r3 = 0;
                poly->g0 = poly->g1 = poly->g2 = poly->g3 = level >> 1;
                poly->b0 = poly->b1 = poly->b2 = poly->b3 = level;
                AddPrim(&g_cDb->ot[otz >> 2], poly);
                g_MagicPrimBuffer = poly + 1;
            }
        }
    }
}
