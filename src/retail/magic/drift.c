//! PSYQ=3.3 CC1=2.6.3

#include <common.h>
#include <battle/battle.h>
#include <magic/magic_private.h>

#ifndef DRIFT_SCALE
#define DRIFT_SCALE 0x4000
#endif

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    u8 pad[12];
} MagicDriftEffect;

#ifdef DRIFT_ATTACHED
extern MagicDriftEffect g_BattleEffectSlots[];
extern void* g_MagicPrimBuffer;
#define DRIFT_BUFFER g_MagicPrimBuffer
#else
#define DRIFT_BUFFER g_BattlePrim
extern MagicDriftEffect g_BattleDetachedSlots[];
extern s16 g_BattleDetachedCursor;
#endif
extern SpriteRenderDesc g_MagicDrift;
extern SpriteAnim g_MagicDriftFrames;

void MagicDrawDrift(void) {
#ifdef DRIFT_ATTACHED
    MagicDriftEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
#else
    MagicDriftEffect* effect = &g_BattleDetachedSlots[g_BattleDetachedCursor];
#endif

    BattleSetBillboardMatrix(&effect->pos, DRIFT_SCALE, 0);
    g_MagicDrift.frameIndex = effect->frame;
    DRIFT_BUFFER = BattleSpriteAnimAdd(&g_MagicDrift, g_cDb->ot, 12, DRIFT_BUFFER);
    if (!g_BattlePaused) {
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        if (++effect->frame >= g_MagicDriftFrames.frameCount) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
