//! PSYQ=3.3 CC1=2.6.3

#include "bolt.h"

#ifndef SPARK_SCALE
#define SPARK_SCALE 0x2000
#endif

extern SpriteRenderDesc g_MagicBoltSpark;
extern s32 g_MagicBoltSparkFrames; // the count at the head of the sprite's data

void MagicDrawBoltSpark(void) {
    MagicBoltEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];

    g_MagicBoltSpark.frameIndex = effect->frame >> 8;
    BattleSetBillboardMatrix(&effect->pos, SPARK_SCALE, 0);
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicBoltSpark, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame += 256;
        if (effect->frame >> 8 >= g_MagicBoltSparkFrames) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
