//! PSYQ=3.3 CC1=2.6.3
#include "tifa.h"

extern TifaHitEffect g_BattleEffectSlots[];

// Reads the textures of the effect again, some frames after the start.
void MagicQueueVramReload(void) {
    TifaHitEffect* effect = CURRENT_EFFECT;
    LoadFileEvent* event;

    if (effect->frame >= 5) {
        event = (LoadFileEvent*)BattleEventQueuePush(BATTLE_EVENT_LOAD_FILE);
        event->file = 0x1A;
        event->buffer = g_MagicTexture;
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}
