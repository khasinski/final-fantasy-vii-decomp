//! PSYQ=3.3 CC1=2.6.3
// odin1 0x5088: the original leaves the delay slot of the pause test empty.
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    s16 from;
    s16 to;
    s16 frames;
    s16 pad[11];
} MagicZoomEffect;

extern MagicZoomEffect g_BattleEffectSlots[];
extern s16 g_BattleProjection;

void MagicUpdateZoom(void) {
    MagicZoomEffect* effect = CURRENT_EFFECT;
    s32 progress = (effect->frame << 12) / effect->frames;

    g_BattleProjection = effect->from + (((effect->to - effect->from) * progress) >> 12);
    if (!g_BattlePaused && ++effect->frame >= effect->frames) {
        effect->startFrame = EFFECT_DONE;
    }
}
