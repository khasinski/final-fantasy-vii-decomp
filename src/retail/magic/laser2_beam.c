//! PSYQ=3.3 CC1=2.6.3
#include "laser2.h"

extern Laser2BeamEffect g_BattleEffectSlots[];
extern void MagicDrawLaserTrails(void);
extern Laser2Trail* MagicAllocLaserTrail(void);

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
    SVECTOR unused0; // the original reserves this space
    SVECTOR unused1; // the original reserves this space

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
