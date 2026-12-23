//! PSYQ=3.3 CC1=2.6.3
#include "vahamut0.h"

typedef struct {
    s16 state;
    s16 frame;
    s16 pad04[14];
} Vahamut0RaySpawnEffect;

extern Vahamut0RaySpawnEffect g_BattleEffectSlots[];

typedef struct {
    s16 state;
    s16 frame;
    s16 speed;
    s16 pad06;
    s16 distance;
    s16 pad0A;
    SVECTOR rot;
    s16 pad14[6];
} Vahamut0Ray;

// A ray that leaves the middle of the blast, gets longer and fades.
void MagicUpdateRay(Vahamut0Ray* ray) {
    s32 frame;
    s32 t;

    if (g_MagicRayModel.model == NULL) {
        g_MagicRayModel.model = (s32*)FILE_PART(g_MagicFile, 3);
    }

    frame = ray->frame;
    if (frame < 10) {
        g_MagicRayModel.color = 0;
    } else {
        frame -= 10;
        if (frame < 5) {
            g_MagicRayModel.color = (frame << 12) / 5;
        } else {
            ray->state = -1;
            return;
        }
    }

    RotMatrixYXZ(&ray->rot, g_MagicRayWork);
    g_MagicRayWork->t[0] = g_MagicRayWork->t[1] = g_MagicRayWork->t[2] = 0;
    CompMatrix(&g_MagicView, g_MagicRayWork, g_MagicRayWork);
    t = (ray->frame << 12) / 15;
    g_MagicRayMat.m[0][0] = g_MagicRayMat.m[1][1] = 0x1000;
    g_MagicRayMat.m[2][2] = t;
    g_MagicRayMat.t[2] = ray->distance + 2000;
    CompMatrix(g_MagicRayWork, &g_MagicRayMat, g_MagicRayWork);
    SetRotMatrix(g_MagicRayWork);
    SetTransMatrix(g_MagicRayWork);
    SetFarColor(0, 0, 0);
    g_BattlePrim = BattleModelAddPrims(&g_MagicRayModel, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        ray->frame++;
        ray->distance += ray->speed;
    }
}

// Starts ten rays per frame at first and two at the end. The budget is in 1/256 rays.
void MagicSpawnRays(void) {
    Vahamut0RaySpawnEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    Vahamut0Ray* ray;
    s32 budget;

    if (!g_BattlePaused) {
        budget = (-(((slot->frame << 12) / 30) * 0x800) >> 12) + 0xA00;
        budget += (budget * slot->frame) & 0xFF;
        while (budget >= 0x100) {
            budget -= 0x100;
            ray = (Vahamut0Ray*)MagicSubEffectAlloc((void (*)(void*))MagicUpdateRay);
            ray->rot.vx = -rand() & 0x3FF;
            ray->rot.vy = rand() & 0xFFF;
            ray->rot.vz = 0;
            ray->distance = 0;
            ray->speed = rand() % 200 + 800;
        }
        slot->frame++;
        if (slot->frame >= 30) {
            slot->state = -1;
        }
    }
}
