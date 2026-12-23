//! PSYQ=3.3 CC1=2.6.3
#include "laser2.h"

extern Laser2BeamEffect g_BattleEffectSlots[];

Laser2Trail* MagicAllocLaserTrail(void) {
    s16 i;

    for (i = 0; i < 500; i++) {
        if (g_MagicTrails[i].active == 0) {
            g_MagicTrails[i].active = 1;
            g_MagicTrails[i].frame = 0;
            return &g_MagicTrails[i];
        }
    }
    return NULL;
}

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
    u32 c;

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

            poly = (POLY_G4*)g_MagicPrim;
            otz = RotAverage4(
                &v0, &v1, &v2, &v3,
                (u_long*)&poly->x0, (u_long*)&poly->x1, (u_long*)&poly->x2, (u_long*)&poly->x3,
                &p, &flag
            );
            if (otz > 0) {
                poly->code = 0x3A;
                poly->tag = 0x08000000;
                c = 0x80 - g_MagicTrails[i].frame * 16;
                poly->r0 = poly->r1 = poly->r2 = poly->r3 = 0;
                poly->g0 = poly->g1 = poly->g2 = poly->g3 = (u16)c >> 1;
                poly->b0 = poly->b1 = poly->b2 = poly->b3 = c;
                AddPrim(&g_cDb->ot[otz >> 2], poly);
                g_MagicPrim = poly + 1;
            }
        }
    }
}

void MagicUpdateLaserTrails(void) {
    Laser2BeamEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    s16 i;

    MagicDrawLaserTrails();
    if (!g_BattlePaused) {
        for (i = 0; i < 500; i++) {
            if (g_MagicTrails[i].active != 0) {
                if (++g_MagicTrails[i].frame == 8) {
                    g_MagicTrails[i].active = 0;
                }
            }
        }
        if (++slot->frame == 30) {
            slot->state = -1;
        }
    }
}

void MagicComputeLaserPoint(Laser2BeamEffect* slot, SVECTOR* out) {
    out->vx = slot->pos.vx + ((rcos(slot->angle) * slot->radius) >> 12);
    out->vy = slot->pos.vy;
    out->vz = slot->pos.vz + ((rsin(slot->angle) * slot->radius) >> 12);
}

void MagicUpdateLaserBeam(void) {
    Laser2BeamEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    Laser2Trail* trail;
    SVECTOR unused0;
    SVECTOR unused1;

    if (!g_BattlePaused) {
        trail = MagicAllocLaserTrail();
        if (trail != NULL) {
            MagicComputeLaserPoint(slot, &trail->p0);
        }
        if (slot->frame < 10) {
            slot->pos.vx += slot->vel.vx;
            slot->pos.vy += slot->vel.vy;
            slot->pos.vz += slot->vel.vz;
            slot->radius = (rsin(slot->frame * 200) * slot->maxRadius) >> 12;
        } else {
            slot->angle += slot->angleSpeed;
            slot->radius -= slot->radius / 16;
        }
        if (trail != NULL) {
            MagicComputeLaserPoint(slot, &trail->p1);
        }
        if (++slot->frame == 16) {
            slot->state = -1;
        }
    }
}
