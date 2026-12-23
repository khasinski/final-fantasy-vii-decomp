//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 heading;
    s16 pad16[2];
    s16 picture;
    s16 pad1C;
    s16 caster;
} MagicBombEffect;

extern MagicBombEffect g_BattleEffectSlots[];
extern SVECTOR g_MagicStickRotation;
extern VECTOR g_MagicStickScale;
extern ModelRenderDesc g_MagicStick;

void MagicDrawFuse(SVECTOR* pos, SVECTOR* rotation, s16 heading);

// Tumbles in an arc to the target.
void MagicDrawStick(void) {
    MATRIX unused;
    MATRIX matrix;
    MATRIX view;
    MagicBombEffect* effect = CURRENT_EFFECT;

    g_MagicStickRotation.vz = -effect->frame * 512;
    g_MagicStickRotation.vy = effect->heading + 0x400;
    RotMatrix(&g_MagicStickRotation, &matrix);
    ScaleMatrix(&matrix, &g_MagicStickScale);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicStick, g_cDb->ot, 12, g_MagicPrimBuffer);
    MagicDrawFuse(&effect->pos, &g_MagicStickRotation, 0);
    if (!g_BattlePaused) {
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        effect->velocity.vy += 20;
        if (++effect->frame == 20) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
