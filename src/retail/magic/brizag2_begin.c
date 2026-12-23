//! PSYQ=3.3 CC1=2.6.3
#include "brizag2.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 pad0C[2];
    s16 scale;
    s16 growth;
    s16 height;
    s16 fall;
    s16 pad18;
    s16 step;
    s16 pad1C[2];
} MagicIceEffect;

extern MagicIceEffect g_BattleEffectSlots[];
extern s32 g_MagicTargets;
extern SVECTOR g_MagicCenter;

s32 BattleEntityGetStereoPan(s32 targets);
void MagicUpdateAttack(void);

void MagicBeginAttack(void) {
    MagicIceEffect* effect;

    effect = CURRENT_EFFECT;
    effect->startFrame = EFFECT_DONE;
    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateAttack)];
    BattleEntityGetCenter(g_MagicTargets, &effect->pos);
    effect->pos.vy = -0x600;
    effect->scale = 0x900;
    g_MagicCenter = effect->pos;
    BattleAkaoCommand(0x29, BattleEntityGetStereoPan(g_MagicTargets), 0xA3);
}
