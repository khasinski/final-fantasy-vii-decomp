//! PSYQ=3.3 CC1=2.6.3
#include "knights.h"

typedef struct {
    s16 target;
    u8 pad02[0xE];
    s16 index;
} KnightDamageEvent;

extern u8 g_BattleTargetSlots[];
extern s32 g_MagicTargetCursor;

void MagicQueueKnightDamage(void) {
    KnightDamageEvent* event;
    u8 target;

    if (!g_BattlePaused) {
        do {
            target = g_BattleTargetSlots[g_MagicTargetCursor];
            if (target == 0xFF) {
                return;
            }
            event = (KnightDamageEvent*)BattleEventQueuePush(0xA);
            event->target = target;
            event->index = g_MagicTargetCursor;
            g_MagicTargetCursor++;
        } while (g_BattleTargetSlots[g_MagicTargetCursor - 1] < g_BattleTargetSlots[g_MagicTargetCursor]);
    }
}
