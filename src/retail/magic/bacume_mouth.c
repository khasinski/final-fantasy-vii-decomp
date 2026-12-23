//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 pad0C[4];
    SVECTOR rotation;
    s16 pad1C[2];
} MagicMouthEffect;

extern MagicMouthEffect g_BattleEffectSlots[];
extern s16 g_MagicMouthLevel;
extern VECTOR g_MagicMouthScale;
extern ModelRenderDesc g_MagicMouth;

// Fades in and out, and shakes the camera.
void MagicDrawMouth(void) {
    MATRIX matrix;
    MATRIX view;
    MagicMouthEffect* effect = CURRENT_EFFECT;

    RotMatrixYXZ(&effect->rotation, &matrix);
    ScaleMatrix(&matrix, &g_MagicMouthScale);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    g_MagicMouth.clut = effect->frame % 5 * 192;
    g_MagicMouth.color = g_MagicMouthLevel * 112 / 6;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicMouth, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (effect->frame < 6) {
            g_MagicMouthLevel++;
        }
        if (effect->frame >= 31) {
            g_MagicMouthLevel--;
        }
        g_BattleCameraTarget.vy += effect->frame % 2 * 64 - 32;
        if (++effect->frame == 36) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
