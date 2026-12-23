//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of the attack: where the target is
    s16 pad14;
    s16 picture;
    s16 length;
    s16 pad1A;
    s16 target;
    s16 pad1E;
} MagicBoltEffect;

#define FLASH_FRAMES 10
#define FULL_LEVEL 4

extern MagicBoltEffect g_BattleEffectSlots[];
extern SpriteRenderDesc g_MagicFlash;

void MagicDrawFlash(void) {
    MagicBoltEffect* effect = CURRENT_EFFECT;
    s16 level;

    if (effect->frame < FLASH_FRAMES - FULL_LEVEL) {
        level = FULL_LEVEL;
    } else {
        level = FLASH_FRAMES - effect->frame;
    }
    BattleSetBillboardMatrix(&effect->pos, (s16)(0x3000 - effect->frame * 600), 0);
    g_MagicFlash.frameIndex = effect->frame % 2;
    g_MagicFlash.color.r = g_MagicFlash.color.g = g_MagicFlash.color.b = level << 5;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicFlash, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame == FLASH_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
