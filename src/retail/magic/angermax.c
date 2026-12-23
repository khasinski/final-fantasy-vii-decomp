//! PSYQ=3.3 CC1=2.6.3
#include "angermax.h"
#include "weapon_model.h"

extern ModelRenderDesc g_MagicHit;
extern SpriteRenderDesc g_MagicFlash;
extern SpriteAnim g_MagicFlashFrames;

void MagicDrawHit(void) {
    MagicSlashEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, 0x800, effect->depthBias);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicHit, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicDrawFlash(void) {
    MagicSlashEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, 0x2000, effect->depthBias);
    g_MagicFlash.frameIndex = effect->frame;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicFlash, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame >= (u8)g_MagicFlashFrames.frameCount) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
