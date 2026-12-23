//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 angle;
    s16 radius;
    s16 scale;
    s16 kind;
    s16 target;
    s16 caster;
} MagicPowderEffect;

extern MagicPowderEffect g_BattleEffectSlots[];
extern ModelRenderDesc g_MagicRing;
extern SVECTOR g_MagicRingRotation;

void MagicDrawPuff(void);

// Widens while puffs come out of its edge.
void MagicDrawRing(void) {
    MATRIX matrix;
    MATRIX turn;
    s32 flag;
    s16 i;
    MagicPowderEffect* effect = CURRENT_EFFECT;
    MagicPowderEffect* child;
    s16 angle;

    for (i = 0; i < 3; i++) {
        matrix.m[2][i] = 0;
        matrix.m[1][i] = 0;
        matrix.m[0][i] = 0;
    }
    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    RotTrans(&effect->pos, (VECTOR*)matrix.t, &flag);
    matrix.m[0][0] = matrix.m[1][1] = matrix.m[2][2] = effect->frame * 300 + 0x800;
    RotMatrixYXZ(&g_MagicRingRotation, &turn);
    MulMatrix(&matrix, &turn);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    SetFarColor(0, 0, 0);
    g_MagicRing.color = effect->frame * 128;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicRing, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (effect->frame < 20) {
            for (i = 0; i < 2; i++) {
                angle = rand() % 4096;
                child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawPuff)];
                child->pos.vx = effect->pos.vx + ((rsin(angle) * 600) >> 12);
                child->pos.vy = rand() % 800 + (effect->pos.vy + effect->frame * 50) - 1000;
                child->pos.vz = effect->pos.vz + ((rcos(angle) * 600) >> 12);
                child->kind = 0;
            }
        }
        if (++effect->frame == 30) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
