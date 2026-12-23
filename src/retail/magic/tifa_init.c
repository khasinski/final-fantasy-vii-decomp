//! PSYQ=3.3 CC1=2.6.3
#include "tifa.h"

extern TifaHitEffect g_BattleEffectSlots[];

extern RECT g_MagicClutRect;
extern u_long g_MagicClutData[];

void BattleEnqueueLoadImage(RECT* rect, u_long* data);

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

s32 MagicTifaFirstTarget(s32 mask) {
    s32 i;
    s32 count;
    s32 result;

    for (i = 0, count = 0; i < NUM_BATTLE_ACTOR; i++) {
        if ((mask >> i) & 1) {
            count++;
            if (count == 1) {
                result = i;
            }
        }
    }
    return result;
}

void MagicStart(void) {
    u_long* tex = g_MagicTexture;

    g_MagicPrimBase = (u8*)tex;
    g_MagicTexEnd = tex + 0x2400;
    BattleSetLoadTimToVram(tex, 0, 0, 0);
    BattleEnqueueLoadImage(&g_MagicClutRect, g_MagicClutData);
    MagicBuildCircle(8, 0x100);
    MagicBuildCircleTo(32, 0x200, g_MagicOuterRing);
    MagicBuildCircleTo(32, 0x180, g_MagicInnerRing);
}
