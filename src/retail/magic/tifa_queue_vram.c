//! PSYQ=3.3 CC1=2.6.3
#include "tifa.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    s16 pad04[14];
} TifaQueueEffect;

typedef struct {
    u8 pad00[0xC];
    void* data;
    s16 mode;
} TifaVramEvent;

extern TifaQueueEffect g_BattleEffectSlots[];
extern u_long g_MagicTexture[];

void MagicQueueVramReload(void) {
    TifaQueueEffect* effect = CURRENT_EFFECT;
    TifaVramEvent* event;

    if (effect->frame >= 5) {
        event = (TifaVramEvent*)BattleEventQueuePush(7);
        event->mode = 0x1A;
        event->data = g_MagicTexture;
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}
