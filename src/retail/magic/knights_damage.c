//! PSYQ=3.3 CC1=2.6.3
#include "knights.h"

typedef struct {
    s16 target;
    s16 pad2[7];
    s16 index;
} MagicSequenceEvent;

extern u8 g_BattleTargetSlots[]; // targets in the order they are hit
extern s32 g_MagicTargetCursor;

// The damage of one knight. The list has the targets of all of them, for each in rising order.
void MagicQueueKnightDamage(void) {
    MagicSequenceEvent* event;
    s32 target;

    if (!g_BattlePaused) {
        while (1) {
            target = g_BattleTargetSlots[g_MagicTargetCursor];
            if (target == 0xFF) {
                break;
            }
            event = (MagicSequenceEvent*)BattleEventQueuePush(BATTLE_EVENT_TARGET_SEQUENCE);
            event->target = target;
            event->index = g_MagicTargetCursor;
            g_MagicTargetCursor++;
            if (g_BattleTargetSlots[g_MagicTargetCursor] <= g_BattleTargetSlots[g_MagicTargetCursor - 1]) {
                break;
            }
        }
    }
}
