//! PSYQ=3.3 CC1=2.6.3
#include "tifa.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 scale;
    s16 pad0E[5];
    s16 palette;
    s16 pad1A[3];
} TifaHitEffect;

extern TifaHitEffect g_BattleEffectSlots[];
extern s32 g_MagicCaster;
extern SpriteRenderDesc g_MagicHitBurstA;
extern SpriteRenderDesc g_MagicHitBurstB;

void BattleSpawnSparkleEffect(SVECTOR* pos, s32 scaleX, s32 scaleY);

void MagicSpawnHandSparkles(s32 rightHand) {
    SVECTOR pos;

    if (rightHand != 0) {
        BattleGetPartPosition(g_MagicCaster, 0x17, &pos);
    } else {
        BattleGetPartPosition(g_MagicCaster, 0x10, &pos);
    }
    BattleSpawnSparkleEffect(&pos, 0x1000, 0x1000);
    pos.vx += (rand() % 100) - 50;
    pos.vy += rand() % 30;
    pos.vz += (rand() % 100) - 50;
    BattleSpawnSparkleEffect(&pos, 0x1000, 0x1000);
}

void MagicDrawHitBurstA(void) {
    TifaHitEffect* effect = CURRENT_EFFECT;

    g_MagicHitBurstA.frameIndex = effect->frame | 0x8000;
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

    g_MagicHitBurstB.frameIndex = effect->frame | 0x8000;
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
