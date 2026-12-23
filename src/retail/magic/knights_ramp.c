//! PSYQ=3.3 CC1=2.6.3
#include "knights.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    s16 pad04[14];
} KnightRampEffect;

extern KnightRampEffect g_BattleEffectSlots[];

void MagicGetBoneWorldPos(void* bone, SVECTOR* out);
void MagicSpawnImpactSparks(SVECTOR* origin);

void MagicStepRamp(void) {
    KnightRampEffect* effect = CURRENT_EFFECT;

    if (!g_BattlePaused) {
        if (effect->frame == 0) {
            BattleFixedPointRampInit(1);
        } else if (effect->frame == 1) {
            BattleFixedPointRampReconfigure(7);
            effect->startFrame = EFFECT_DONE;
        }
        effect->frame++;
    }
}

void MagicSpawnImpactFromBone(KnightModel* knight) {
    SVECTOR pos;

    MagicGetBoneWorldPos(&knight->bones[knight->swordBone], &pos);
    MagicSpawnImpactSparks(&pos);
}
