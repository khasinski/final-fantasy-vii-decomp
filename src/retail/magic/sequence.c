//! PSYQ=3.3 CC1=2.6.3

#include <common.h>
#include <battle/battle.h>
#include <magic/magic_private.h>
#include "hit_draw.h"

#ifndef SEQUENCE_SCALE
#define SEQUENCE_SCALE 0x2000
#endif
#ifndef SEQUENCE_INDEX
#define SEQUENCE_INDEX 0x16
#endif

// The selected sprite can have a different number of frames on each slot.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    u8 pad0C[SEQUENCE_INDEX - 12];
    s16 index;
    u8 tail[30 - SEQUENCE_INDEX];
} MagicSequenceEffect;

#ifdef SEQUENCE_DETACHED
extern MagicSequenceEffect g_BattleDetachedSlots[];
extern s16 g_BattleDetachedCursor;
#else
extern MagicSequenceEffect g_BattleEffectSlots[];
#endif
#ifdef SEQUENCE_LOCAL
extern void* g_MagicPrimBuffer;
#define SEQUENCE_BUFFER g_MagicPrimBuffer
#else
#define SEQUENCE_BUFFER g_BattlePrim
#endif
extern SpriteRenderDesc g_MagicSequence;
extern SpriteAnim* g_MagicAnimations[];

void MagicDrawSequence(void) {
#ifdef SEQUENCE_DETACHED
    MagicSequenceEffect* effect = &g_BattleDetachedSlots[g_BattleDetachedCursor];
#else
    MagicSequenceEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
#endif

#ifdef SEQUENCE_FIRST_SCALE
    BattleSetBillboardMatrix(&effect->pos, effect->index == 0 ? SEQUENCE_FIRST_SCALE : SEQUENCE_SCALE, 0);
#else
    BattleSetBillboardMatrix(&effect->pos, SEQUENCE_SCALE, 0);
#endif
#ifdef SEQUENCE_SELECT_FIRST
    g_MagicSequence.frames = g_MagicAnimations[effect->index];
    g_MagicSequence.frameIndex = effect->frame;
#else
    g_MagicSequence.frameIndex = effect->frame;
    g_MagicSequence.frames = g_MagicAnimations[effect->index];
#endif
    SEQUENCE_BUFFER = BattleSpriteAnimAdd(&g_MagicSequence, g_cDb->ot, 12, SEQUENCE_BUFFER);
    if (!g_BattlePaused) {
        effect->frame++;
#ifdef SEQUENCE_EXACT_END
        if (effect->frame == g_MagicAnimations[effect->index]->frameCount) {
#else
        if (effect->frame >= g_MagicAnimations[effect->index]->frameCount) {
#endif
            effect->startFrame = EFFECT_DONE;
        }
    }
}
