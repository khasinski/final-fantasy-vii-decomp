//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR rotation;
    s16 pad14[5];
    s16 caster;
} MagicGlowEffect;

extern MagicGlowEffect g_BattleEffectSlots[];
extern SVECTOR g_MagicDomeRotation;
extern ModelRenderDesc g_MagicDome;
extern s16 g_MagicDomeLevel;
extern s16 g_MagicDomeScale;
extern SVECTOR g_MagicRingRotation;
extern ModelRenderDesc g_MagicRing;
extern s16 g_MagicRingLevel;

void MagicDrawDome(void) {
    MATRIX matrix;
    MATRIX view;
    VECTOR scale;
    MagicGlowEffect* effect = CURRENT_EFFECT;

    g_MagicDomeRotation.vy = effect->frame << 7;
    RotMatrix(&g_MagicDomeRotation, &matrix);
    scale.vx = scale.vy = scale.vz = g_MagicDomeScale;
    ScaleMatrix(&matrix, &scale);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    SetFarColor(0, 0, 0);
    g_MagicDome.color = 0x1000 - g_MagicDomeLevel * 512;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicDome, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (effect->frame < 30) {
            g_MagicDomeScale += 600;
        } else {
            effect->pos.vy -= 300;
        }
        if (effect->frame < 8) {
            g_MagicDomeLevel++;
        }
        if (effect->frame >= 43) {
            g_MagicDomeLevel--;
        }
        if (++effect->frame == 50) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawRing(void) {
    MATRIX matrix;
    MATRIX view;
    VECTOR scale;
    MagicGlowEffect* effect = CURRENT_EFFECT;

    g_MagicRingRotation.vy = effect->frame << 5;
    RotMatrix(&g_MagicRingRotation, &matrix);
    scale.vx = scale.vy = scale.vz = effect->frame * 200 + 0x800;
    ScaleMatrix(&matrix, &scale);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    SetFarColor(0, 0, 0);
    g_MagicRing.color = 0x1000 - g_MagicRingLevel * 256;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicRing, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (effect->frame < 8) {
            g_MagicRingLevel += 2;
        }
        if (effect->frame >= 44) {
            g_MagicRingLevel--;
        }
        if (++effect->frame == 60) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
