//! PSYQ=3.3 CC1=2.6.3

#include <common.h>
#include <battle/battle.h>
#include <magic/magic_private.h>

#ifndef IMPACT_SCALE
#define IMPACT_SCALE 0x2000
#endif

// An overlay can run a second impact animation with a different descriptor.
#ifdef IMPACT_BATTLE_BUFFER
#define IMPACT_BUFFER g_BattlePrim
#define MagicDrawImpact MagicDrawBattleImpact
#define g_MagicImpact g_MagicBattleImpact
#define g_MagicImpactFrameCount g_MagicBattleImpactFrameCount
#else
extern void* g_MagicPrimBuffer;
#define IMPACT_BUFFER g_MagicPrimBuffer
#ifdef IMPACT_EXACT_END
#define MagicDrawImpact MagicDrawImpactExact
#define g_MagicImpact g_MagicImpactExact
#define g_MagicImpactFrameCount g_MagicImpactExactFrameCount
#endif
#endif

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    u8 pad[20];
} MagicImpactEffect;

#ifdef IMPACT_DETACHED
extern MagicImpactEffect g_BattleDetachedSlots[];
extern s16 g_BattleDetachedCursor;
#else
extern MagicImpactEffect g_BattleEffectSlots[];
#endif
extern SpriteRenderDesc g_MagicImpact;
// The animation header stores this word four bytes after its start.
extern s32 g_MagicImpactFrameCount;

void MagicDrawImpact(void) {
#ifdef IMPACT_DETACHED
    MagicImpactEffect* effect = &g_BattleDetachedSlots[g_BattleDetachedCursor];
#else
    MagicImpactEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
#endif

    BattleSetBillboardMatrix(&effect->pos, IMPACT_SCALE, 0);
    g_MagicImpact.frameIndex = effect->frame;
    IMPACT_BUFFER = BattleSpriteAnimAdd(&g_MagicImpact, g_cDb->ot, 12, IMPACT_BUFFER);
    if (g_BattlePaused == 0) {
        effect->frame++;
#ifdef IMPACT_EXACT_END
        if (effect->frame == g_MagicImpactFrameCount) {
#else
        if (effect->frame >= g_MagicImpactFrameCount) {
#endif
            effect->startFrame = EFFECT_DONE;
        }
    }
}
