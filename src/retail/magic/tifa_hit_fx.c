//! PSYQ=3.3 CC1=2.6.3
#include "tifa.h"

extern TifaHitEffect g_BattleEffectSlots[];
extern SpriteRenderDesc g_MagicHitBurstA;
extern SpriteRenderDesc g_MagicHitBurstB;

void BattleSpawnSparkleEffect(SVECTOR* pos, s32 scaleX, s32 scaleY);

void MagicSpawnFootSparkles(s32 kickingFoot) {
    SVECTOR pos;

    if (kickingFoot != 0) {
        BattleGetPartPosition(g_MagicCaster, TIFA_KICKING_FOOT, &pos);
    } else {
        BattleGetPartPosition(g_MagicCaster, TIFA_STANDING_FOOT, &pos);
    }
    BattleSpawnSparkleEffect(&pos, 0x1000, 0x1000);
    pos.vx += (rand() % 100) - 50;
    pos.vy += rand() % 30;
    pos.vz += (rand() % 100) - 50;
    BattleSpawnSparkleEffect(&pos, 0x1000, 0x1000);
}

void MagicDrawHitBurstA(void) {
    TifaHitEffect* effect = CURRENT_EFFECT;

    g_MagicHitBurstA.frameIndex = effect->frame | SPRITE_CLUT_BIAS;
    g_MagicHitBurstA.clutBias = effect->palette << 6;
    BattleSetBillboardMatrix(&effect->pos, effect->scale, -(effect->scale >> 3));
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicHitBurstA, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 7) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

void MagicDrawHitBurstB(void) {
    TifaHitEffect* effect = CURRENT_EFFECT;

    g_MagicHitBurstB.frameIndex = effect->frame | SPRITE_CLUT_BIAS;
    g_MagicHitBurstB.clutBias = effect->palette << 6;
    BattleSetBillboardMatrix(&effect->pos, effect->scale, -(effect->scale >> 3));
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicHitBurstB, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 7) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->frame++;
    }
}
