//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"


typedef struct {
    s16 startFrame;
    s16 frame;
    s16 target;
    s16 pad06;
    SVECTOR pos;
    s16 pad10[8];
} MagicSparkleEffect;

extern MagicSparkleEffect g_BattleEffectSlots[];
extern s32 g_MagicSparkleCount;
extern s32 g_MagicTargets;
extern u_long g_MagicTexture[];

s32 BattleCountSetBits(s32 mask);
void MagicUpdateSparkles(void);

// Around the caster if they are one of the targets, else around the middle one.
void MagicStart(s32 targets, s32 caster) {
    MagicSparkleEffect* effect;
    s32 count;
    s32 center;
    s32 i;

    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    BattleEffectRegister(MagicFlipPage);
    count = BattleCountSetBits(targets);
    g_MagicSparkleCount = count == 1 ? 6 : 3;
    g_MagicTargets = targets;
    if ((targets >> caster) & 1) {
        center = caster;
    } else {
        count = (count - 1) / 2;
        for (i = 0; i < 10; i++) {
            if ((targets >> i) & 1) {
                if (count == 0) {
                    center = i;
                    break;
                }
                count--;
            }
        }
    }
    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateSparkles)];
    effect->target = center;
    BattleGetPartPosition(center, g_BattleModels[center].boneIndices[0], &effect->pos);
    effect->pos.vy = 0;
    BattleAkaoCommand(0x20, BattleEntityGetStereoPan(targets), 0x81);
}
