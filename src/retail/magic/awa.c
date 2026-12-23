//! PSYQ=3.3 CC1=2.6.3
#include "awa.h"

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
