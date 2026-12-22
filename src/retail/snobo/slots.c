//! PSYQ=3.6 CC1=2.6.3 COMM=true

#include <common.h>

typedef struct {
    s32 active;
    s32 pad[7];
} SnowSlot;

extern SnowSlot g_SnowSlots[8];
extern s16 g_SnowNextSlot;

void SnowClearSlots(void) {
    SnowSlot* slot;
    s32 i;

    g_SnowNextSlot = 0;
    slot = g_SnowSlots;
    for (i = LEN(g_SnowSlots) - 1; i != -1; --i) {
        slot->active = 0;
        slot++;
    }
}
