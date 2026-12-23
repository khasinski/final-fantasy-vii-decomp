//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 pad14;
    s16 caster;
    s16 pad18;
    s16 heading;
    s16 pad1C[2];
} MagicBladeEffect;

extern MagicBladeEffect g_BattleEffectSlots[];
extern s16 g_MagicBladeLevel;
extern ModelRenderDesc g_MagicBlade;

// Opens up on its way to the target, then fades. Declared to return a value, but never does.
s32 MagicDrawBlade(void) {
    MATRIX matrix;
    SVECTOR rotation;
    VECTOR scale;
    MagicBladeEffect* effect = CURRENT_EFFECT;
    s32 step;

    step = effect->frame;
    if (step >= 13) {
        step = 12;
    }
    rotation.vx = step * 1024 / 12 + 0x400;
    rotation.vy = effect->heading;
    rotation.vz = -effect->frame << 9;
    RotMatrixYXZ(&rotation, &matrix);
    step <<= 8;
    step += 0x800;
    scale.vx = scale.vy = scale.vz = step * g_BattleModels[effect->caster].collisionRadius / 600;
    ScaleMatrix(&matrix, &scale);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    SetFarColor(0, 0, 0);
    g_MagicBlade.color = g_MagicBladeLevel * 600;
    g_MagicBlade.flags = g_MagicBladeLevel != 0 ? 0x88 : 0x80;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicBlade, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        if (effect->frame >= 13) {
            g_MagicBladeLevel++;
        }
        if (++effect->frame == 18) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
