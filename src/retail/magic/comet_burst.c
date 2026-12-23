//! PSYQ=3.3 CC1=2.6.3

#include <common.h>
#include <battle/battle.h>
#include <magic/magic_private.h>

#ifndef BURST_SCALE
#define BURST_SCALE 0x2800
#endif

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    u8 pad[20];
} MagicBurstEffect;

extern MagicBurstEffect g_BattleEffectSlots[];
extern void* g_MagicPrimBuffer;
extern SpriteRenderDesc g_MagicBurst;
extern s32 g_MagicBurstFrameCount;

void MagicDrawBurst(void) {
    MagicBurstEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];

    g_MagicBurst.frameIndex = effect->frame;
    BattleSetBillboardMatrix(&effect->pos, BURST_SCALE, 0);
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicBurst, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame >= g_MagicBurstFrameCount) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
