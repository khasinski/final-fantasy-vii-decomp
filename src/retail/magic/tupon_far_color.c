//! PSYQ=3.3 CC1=2.6.3
#include "tupon.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    s16 pad04[14];
} TuponFarColorEffect;

extern TuponFarColorEffect g_BattleEffectSlots[];

#define FAR_COLOR_COUNT 6
#define FAR_COLOR_FRAMES 16

// Blends the stage's far colour through a cycle of six colours, 16 frames each.
void MagicCycleFarColor(void) {
    TuponFarColorEffect* effect = CURRENT_EFFECT;
    s16 frame;
    s32 t;
    s16 from;
    s32 to;

    if (!g_BattlePaused) {
        frame = effect->frame;
        t = ((s16)(frame % FAR_COLOR_FRAMES) << 12) / FAR_COLOR_FRAMES;
        from = frame / FAR_COLOR_FRAMES;
        from %= FAR_COLOR_COUNT;
        to = (from + 1) % FAR_COLOR_COUNT;
        g_BattleStageFarColor.r =
            g_MagicFarColors[from].r + (((g_MagicFarColors[to].r - g_MagicFarColors[from].r) * t) >> 12);
        g_BattleStageFarColor.g =
            g_MagicFarColors[from].g + (((g_MagicFarColors[to].g - g_MagicFarColors[from].g) * t) >> 12);
        g_BattleStageFarColor.b =
            g_MagicFarColors[from].b + (((g_MagicFarColors[to].b - g_MagicFarColors[from].b) * t) >> 12);
        effect->frame++;
        if (effect->frame >= 405) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
