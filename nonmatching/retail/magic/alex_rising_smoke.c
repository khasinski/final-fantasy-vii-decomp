//! PSYQ=3.3 CC1=2.6.3
#include "alex.h"

typedef struct {
    s16 state;
    s16 frame;
    s16 pad04[14];
} AlexSmokeSpawnEffect;

extern AlexSmokeSpawnEffect g_BattleEffectSlots[];

void MagicUpdateRisingSmoke(AlexSubSlot* slot) {
    MagicDrawAlexSmoke(&slot->pos, slot->frame, slot->scale);
    if (!g_BattlePaused) {
        slot->frame++;
        if (slot->frame >= g_MagicSmokeMaxFrame) {
            slot->state = -1;
        } else {
            slot->pos.vy += 130;
        }
    }
}

void MagicSpawnRisingSmoke(void) {
    AlexSmokeSpawnEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    AlexSubSlot* child;
    s32 i;
    s32 angle;

    if (!g_BattlePaused) {
        for (i = 0; i < 4; i++) {
            child = MagicSubAlloc200((void (*)(void*))MagicUpdateRisingSmoke);
            angle = rand() & 0x7FF;
            child->pos.vx = (rcos(angle) * 3000) >> 12;
            child->pos.vy = rand() % 5000 - 6000;
            child->pos.vz = ((rsin(angle) * 1500) >> 12) - 500;
            child->scale = rand() % 0x3000 + 0x1000;
        }
        slot->frame++;
        if (slot->frame >= 45) {
            slot->state = -1;
        }
    }
}
