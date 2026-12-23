//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of the attack: where the target is
    s16 pad14;
    s16 phase;
    s16 length;
    s16 growth;
    s16 target;
    s16 pad1E;
} MagicBubbleEffect;

extern MagicBubbleEffect g_BattleEffectSlots[];
extern s16 g_MagicStreamLevel;
extern s16 g_MagicStreamScale;

void MagicDrawStream(s16 width, s16 phase, s16 step, s16 level);

void MagicUpdateStream(void) {
    MagicBubbleEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, g_MagicStreamScale, -1000);
    MagicDrawStream(8, effect->phase, 0x100, g_MagicStreamLevel);
    effect->phase += 0x100;
    if (!g_BattlePaused) {
        if (effect->frame < 15) {
            g_MagicStreamLevel += 16;
        }
        if (effect->frame >= 33) {
            g_MagicStreamScale -= 300;
            g_MagicStreamLevel -= 30;
        }
        if (++effect->frame == 40) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
