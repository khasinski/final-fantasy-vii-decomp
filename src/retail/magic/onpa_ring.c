//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#ifdef RETAIL_JP
#define STAR_END 24
#else
#define STAR_END 25
#endif
#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of the attack: where the target is
    s16 scale;
    s16 pad16;
    s16 target;
    s16 pad1A[3];
} MagicWaveEffect;

extern MagicWaveEffect g_BattleEffectSlots[];
extern ModelRenderDesc g_MagicRing;
extern SVECTOR g_MagicRingRotation;

void BattleMatrixFromDirection(SVECTOR* direction, MATRIX* matrix);
void MulMatrix0(MATRIX* a, MATRIX* b, MATRIX* out);

// Grows on its way.
void MagicDrawRing(void) {
    MagicWaveEffect* effect = CURRENT_EFFECT;
    MATRIX matrix;
    MATRIX view;
    MATRIX facing;
    VECTOR scale;

    BattleMatrixFromDirection(&effect->velocity, &facing);
    RotMatrixYXZ(&g_MagicRingRotation, &matrix);
    MulMatrix0(&facing, &matrix, &matrix);
    scale.vx = scale.vy = scale.vz = effect->scale;
    ScaleMatrix(&matrix, &scale);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicRing, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        effect->scale += 400;
        if (++effect->frame == 20) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
