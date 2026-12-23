//! PSYQ=3.3 CC1=2.6.3

#include "energy.h"

extern SpriteRenderDesc g_MagicMuzzle;

// Full for six frames, then down to nothing in four.
static inline s32 MagicGetMuzzleLevel(s32 frame) {
    if (frame < 6) {
        return 4;
    }
    return 10 - frame;
}

// The flash at the hands of the caster.
void MagicDrawMuzzle(void) {
    MagicEnergyEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    SVECTOR unused;
    s32 level = MagicGetMuzzleLevel(effect->frame);

    BattleSetBillboardMatrix(&effect->pos, (s16)(0x3000 - effect->frame * 600), 0);
    g_MagicMuzzle.frameIndex = effect->frame % 2;
    g_MagicMuzzle.color.r = g_MagicMuzzle.color.g = g_MagicMuzzle.color.b = level * 32;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicMuzzle, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame == 10) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
