//! PSYQ=3.3 CC1=2.6.3
#include "catastro.h"

extern MagicSpriteEffect g_BattleEffectSlots[];
extern SpriteRenderDesc g_MagicFlash;
extern SpriteAnim g_MagicFlashFrames;

void MagicDrawFlash(void) {
    MagicSpriteEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, 0x5000, 0);
    g_MagicFlash.frameIndex = effect->frame;
    g_BattlePrim = BattleSpriteAnimAdd(&g_MagicFlash, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->frame++;
        if (effect->frame >= (u8)g_MagicFlashFrames.frameCount) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
