//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])
#define SCRATCH_MODEL ((ModelRenderDesc*)0x1F800000)

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 radius;
    s16 growth;
    s16 target;
    s16 pad12[7];
} MagicQuakeEffect;

extern MagicQuakeEffect g_BattleEffectSlots[];
extern s32 g_MagicRocks[];

// Rocks that come out of the ground and go back.
void MagicDrawRocks(void) {
    MagicQuakeEffect* effect = CURRENT_EFFECT;
    SVECTOR rotation;
    MATRIX matrix;
    VECTOR scale;

    rotation.vx = 0;
    rotation.vy = 0;
    rotation.vz = 0;
    RotMatrix(&rotation, &matrix);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    scale.vx = scale.vy = scale.vz = (effect->radius << 12) / 600;
    ScaleMatrix(&matrix, &scale);
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    SCRATCH_MODEL->model = g_MagicRocks;
    SCRATCH_MODEL->flags = 0;
    SCRATCH_MODEL->uvOffset = 0;
    SCRATCH_MODEL->color = 0x80;
    SCRATCH_MODEL->tpage = 0;
    SCRATCH_MODEL->clut = 0;
    g_MagicPrimBuffer = BattleModelAddPrims(SCRATCH_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 22) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        if (effect->frame == 14) {
            BattleQueueTargetImpact(effect->target);
        }
        if (effect->frame < 8) {
            effect->radius += effect->growth;
        } else if (effect->frame >= 14) {
            effect->radius -= effect->growth;
        }
        effect->frame++;
    }
}

void MagicSpawnRocks(s32 target, s32 caster) {
    MagicQuakeEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawRocks)];

    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &effect->pos);
    effect->pos.vy = 0;
    effect->radius = 0;
    effect->growth = g_BattleModels[target].collisionRadius + 224;
    if (effect->growth > 1900) {
        effect->growth = 1900;
    }
    effect->growth /= 8;
    effect->target = target;
}
