//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 pad14;
    s16 phase;
    s16 phaseStep;
    s16 radius;
    s16 target;
    s16 pad1E;
} MagicSickleEffect;

extern MagicSickleEffect g_BattleEffectSlots[];
extern s32 g_MagicPuffFrameCount; // of its animation
extern SpriteRenderDesc g_MagicPuff;

void MagicDrawPuff(void) {
    MagicSickleEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, 0x1600, 0);
    g_MagicPuff.frameIndex = effect->frame;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicPuff, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->pos.vy -= 50;
        if (++effect->frame >= g_MagicPuffFrameCount) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
