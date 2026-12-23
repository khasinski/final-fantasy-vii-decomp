//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of the attack: where the target is
    s16 angle;
    s16 kind;
    s16 scale;
    s16 speed;
    s16 target;
    s16 pad1E;
} MagicBlastEffect;

extern MagicBlastEffect g_BattleEffectSlots[];
extern s16 g_MagicBeamLevel;
extern SVECTOR g_MagicBeamRotation;
extern ModelRenderDesc g_MagicBeam;
extern MATRIX g_MagicBurstBasis;

void MulMatrix0(MATRIX* a, MATRIX* b, MATRIX* out);

// Reaches the target after six frames.
void MagicDrawBeam(void) {
    MATRIX matrix;
    MATRIX view;
    VECTOR scale;
    MagicBlastEffect* effect = CURRENT_EFFECT;
    s16 frame = effect->frame > 6 ? 6 : effect->frame;

    RotMatrixYXZ(&g_MagicBeamRotation, &matrix);
    MulMatrix0(&g_MagicBurstBasis, &matrix, &matrix);
    scale.vx = scale.vz = 0x4000 - (frame << 10);
    scale.vy = effect->scale * frame / 6;
    ScaleMatrix(&matrix, &scale);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    SetFarColor(0, 0, 0);
    g_MagicBeam.color = 0x1000 - g_MagicBeamLevel * 128;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicBeam, g_cDb->ot, 12, g_MagicPrimBuffer);
    RotMatrixYXZ(&g_MagicBeamRotation, &matrix);
    MulMatrix0(&g_MagicBurstBasis, &matrix, &matrix);
    scale.vx = scale.vz = 0x2000 - (frame << 9);
    scale.vy = effect->scale * frame / 6;
    ScaleMatrix(&matrix, &scale);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicBeam, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (effect->frame >= 7) {
            g_MagicBeamLevel -= 2;
        }
        if (++effect->frame == 10) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
