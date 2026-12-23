//! PSYQ=3.3 CC1=2.6.3
#include "deadsef.h"

typedef struct {
    s32 pad[4];
    MATRIX matrix;
} MagicRayWork;

extern ModelRenderDesc g_MagicRayDesc;
extern MATRIX g_MagicRayView;
extern MATRIX g_MagicRayScale;
extern MagicRayWork* g_MagicRayWork;
extern SVECTOR g_MagicLight;
extern s32 g_MagicRayTimer;
extern s32 g_MagicRayAngle;

void MagicAddRayPrims(s32 fade) {
    SetFarColor(0, 0, 0);
    g_MagicRayDesc.color = fade;
    g_BattlePrim = BattleModelAddPrims(&g_MagicRayDesc, &g_cDb->ot[2], 0, g_BattlePrim);
}

void MagicDrawRay(void) {
    MagicEffectSlot* effect = CURRENT_EFFECT;
    s32 frame;
    s32 fade;

    frame = effect->frame;
    if (frame < 20) {
        fade = 0x1000 - frame * 0x1000 / 20;
    } else if ((frame -= 20) < 5) {
        fade = 0;
    } else if ((frame -= 5) < 20) {
        fade = frame * 0x1000 / 20;
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    BattleSetMatrixPosition(&g_MagicLight, 0, &g_MagicRayView);
    RotMatrixYXZ(&effect->angles, &g_MagicRayWork->matrix);
    g_MagicRayWork->matrix.t[0] = g_MagicRayWork->matrix.t[1] = g_MagicRayWork->matrix.t[2] = 0;
    CompMatrix(&g_MagicRayView, &g_MagicRayWork->matrix, &g_MagicRayWork->matrix);
    g_MagicRayScale.m[0][0] = effect->size;
    g_MagicRayScale.t[1] = effect->spin;
    CompMatrix(&g_MagicRayWork->matrix, &g_MagicRayScale, &g_MagicRayWork->matrix);
    SetRotMatrix(&g_MagicRayWork->matrix);
    SetTransMatrix(&g_MagicRayWork->matrix);
    MagicAddRayPrims(fade);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

void MagicAddRays(void) {
    MagicEffectSlot* effect = CURRENT_EFFECT;
    MagicEffectSlot* ray;

    if (!g_BattlePaused) {
        for (g_MagicRayTimer += 160; g_MagicRayTimer >= 256; g_MagicRayTimer -= 256) {
            ray = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawRay)];
            ray->angles.vx = 0;
            ray->angles.vy = 0;
            ray->angles.vz = g_MagicRayAngle += 1024 + (rand() & 0x7FF);
            ray->size = rand() % 1024 + 1024;
            ray->spin = -(rand() % 200 + 100);
        }
        effect->frame++;
        if (effect->frame >= 140) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
