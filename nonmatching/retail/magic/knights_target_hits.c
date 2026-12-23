//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

typedef struct KnightsTargetHitSlot {
    s16 state;
    s16 frame;
    s16 pad[14];
} KnightsTargetHitSlot;

extern KnightsTargetHitSlot g_BattleEffectSlots[];
extern s16 g_MagicKnightsTargetMask;
extern SVECTOR g_MagicKnightsTargetPos[10];

extern void MagicGetActorBonePos(s32 actor, s32 bone, SVECTOR* out);
extern void MagicKnightsImpactCb(void);

void MagicKnightsTargetHits(void) {
    KnightsTargetHitSlot* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 i;

    if (g_BattlePaused != 0) {
        return;
    }

    if (slot->frame == 0) {
        for (i = 0; i < 10; i++) {
            if ((g_MagicKnightsTargetMask >> i) & 1) {
                MagicGetActorBonePos(i, g_BattleModels[i].boneIndices[0], &g_MagicKnightsTargetPos[i]);
            }
        }
    }

    MagicAnimationRegister(g_MagicKnightsTargetMask, 0, 0, MagicKnightsImpactCb);

    slot->frame++;
    if (slot->frame > 0) {
        slot->state = -1;
    }
}
