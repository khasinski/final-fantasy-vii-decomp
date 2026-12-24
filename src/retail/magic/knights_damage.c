//! PSYQ=3.3 CC1=2.6.3
#include "knights.h"

extern s32 g_MagicTargetCursor;

// The damage of one knight. The list has the targets of all of them, for each in rising order.
void MagicQueueKnightDamage(void) {
    BattleEvent* event;
    s32 target;

    if (!g_BattlePaused) {
        while (1) {
            target = g_BattleTargetSlots[g_MagicTargetCursor];
            if (target == TARGET_LIST_END) {
                break;
            }
            event = BattleEventQueuePush(BATTLE_EVENT_TARGET_SEQUENCE);
            event->target = target;
            event->u.hit = g_MagicTargetCursor;
            g_MagicTargetCursor++;
            if (g_BattleTargetSlots[g_MagicTargetCursor] <= g_BattleTargetSlots[g_MagicTargetCursor - 1]) {
                break;
            }
        }
    }
}
