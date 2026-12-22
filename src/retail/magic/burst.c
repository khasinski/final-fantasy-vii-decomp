//! PSYQ=3.3 CC1=2.6.3

#include <common.h>
#include <battle/battle.h>
#include <magic/magic_private.h>

#ifndef MAGIC_LIFETIME
#define MAGIC_LIFETIME 20
#endif

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    u8 pad[20];
} MagicBurstEffect;

extern MagicBurstEffect g_BattleEffectSlots[];
extern SVECTOR g_MagicBurstRotation;
extern MATRIX g_MagicBurstBasis;
extern ModelRenderDesc g_MagicBurstModel;
extern void* g_MagicPrimBuffer;

void MagicDrawBurst(void) {
    MATRIX transform;
    MATRIX view;
    VECTOR scale;
    MagicBurstEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];

    RotMatrixYXZ(&g_MagicBurstRotation, &transform);
    MulMatrix0(&g_MagicBurstBasis, &transform, &transform);
    scale.vx = scale.vy = scale.vz = effect->frame * 1500;
    ScaleMatrix(&transform, &scale);
    transform.t[0] = effect->pos.vx;
    transform.t[1] = effect->pos.vy;
    transform.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &transform, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    SetFarColor(0, 0, 0);
    g_MagicBurstModel.color = effect->frame * 256;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicBurstModel, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused && ++effect->frame == MAGIC_LIFETIME) {
        effect->startFrame = EFFECT_DONE;
    }
}
