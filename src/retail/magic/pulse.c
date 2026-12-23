//! PSYQ=3.3 CC1=2.6.3

#include "effect.h"

#ifndef MAGIC_LIFETIME
#define MAGIC_LIFETIME 15
#endif

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    u8 pad[20];
} MagicPulseEffect;

extern MagicPulseEffect g_BattleEffectSlots[];
extern SVECTOR g_MagicPulseRotation;
extern ModelRenderDesc g_MagicPulseModel;

// A model that faces the camera and widens around a target while it fades, as the attack reaches this target.
// Used by daionpa, jammer, jammer2, sekika and toboe; pulse_16.c is for triangle.
void MagicDrawPulse(void) {
    MATRIX transform;
    MATRIX rotation;
    s32 flag;
    s16 i;
    MagicPulseEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];

    for (i = 0; i < 3; i++) {
        transform.m[0][i] = transform.m[1][i] = transform.m[2][i] = 0;
    }
    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    RotTrans(&effect->pos, (VECTOR*)transform.t, &flag);
    transform.m[0][0] = transform.m[1][1] = transform.m[2][2] = 2048 + effect->frame * 600;
    RotMatrixYXZ(&g_MagicPulseRotation, &rotation);
    MulMatrix(&transform, &rotation);
    SetRotMatrix(&transform);
    SetTransMatrix(&transform);
    SetFarColor(0, 0, 0);
    g_MagicPulseModel.color = effect->frame * 256;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicPulseModel, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused && ++effect->frame == MAGIC_LIFETIME) {
        effect->startFrame = EFFECT_DONE;
    }
}
