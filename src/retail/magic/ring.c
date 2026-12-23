//! PSYQ=3.3 CC1=2.6.3

#include "effect.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    u8 pad[20];
} MagicRingEffect;

extern MagicRingEffect g_BattleEffectSlots[];
extern SVECTOR g_MagicRingRotation;
extern MATRIX g_MagicBurstBasis;
extern ModelRenderDesc g_MagicRingModel;

// One of the rings that the flying shot of volley.c leaves behind, a new one every second frame. It is turned to the
// line of fire, appears after three frames, shrinks and fades out. Used by hadoho, re_do and shaku.
void MagicDrawRing(void) {
    MATRIX transform;
    MATRIX view;
    VECTOR scale;
    MagicRingEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];

    if (effect->frame >= 3) {
        RotMatrixYXZ(&g_MagicRingRotation, &transform);
        MulMatrix0(&g_MagicBurstBasis, &transform, &transform);
        scale.vx = scale.vy = scale.vz = 0x4000 - effect->frame * 400;
        ScaleMatrix(&transform, &scale);
        transform.t[0] = effect->pos.vx;
        transform.t[1] = effect->pos.vy;
        transform.t[2] = effect->pos.vz;
        CompMatrix(&g_BattleWorldView.m, &transform, &view);
        SetRotMatrix(&view);
        SetTransMatrix(&view);
        SetFarColor(0, 0, 0);
        g_MagicRingModel.color = effect->frame * 200;
        g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicRingModel, g_cDb->ot, 12, g_MagicPrimBuffer);
    }
    if (!g_BattlePaused && ++effect->frame == 20) {
        effect->startFrame = EFFECT_DONE;
    }
}
