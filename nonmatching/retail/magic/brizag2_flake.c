//! PSYQ=3.3 CC1=2.6.3
// brizag2 0x3d94. One register differs.
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 pad0C[7];
    s16 first;
    s16 pad1C[2];
} MagicIceEffect;

extern MagicIceEffect g_BattleEffectSlots[];
typedef struct {
    SVECTOR pos;
    s16 velocity[3];
    s16 rise;
} MagicFlake;

#define FLAKE_COUNT 222

extern MagicFlake g_MagicFlakes[FLAKE_COUNT];
extern SpriteRenderDesc g_MagicFlake;

// Eight of them, rising more and more slowly.
void MagicDrawRisingFlakes(void) {
    MagicIceEffect* effect = CURRENT_EFFECT;
    s32 i;
    s32 j;
    s32 rise;

    g_MagicFlake.frameIndex = effect->frame;
    i = effect->first;
    for (j = 0; j < 8; j++) {
        BattleSetBillboardMatrix(&g_MagicFlakes[i].pos, g_MagicFlakes[i].pos.pad, -(g_MagicFlakes[i].pos.pad >> 3));
        g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicFlake, g_cDb->ot, 12, g_MagicPrimBuffer);
        if (!g_BattlePaused) {
            rise = g_MagicFlakes[i].rise;
            g_MagicFlakes[i].pos.vy += rise;
            g_MagicFlakes[i].rise = rise - (rise >> 4);
        }
        if (++i >= FLAKE_COUNT) {
            i = 0;
        }
    }
    if (effect->frame >= 7) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->frame++;
    }
}
