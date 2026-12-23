//! PSYQ=3.3 CC1=2.6.3
#include "vahamut2.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR vel;
    s16 pad14[2];
    s16 scale;
    s16 pad1A[3];
} Vahamut2DebrisEffect;

extern Vahamut2DebrisEffect g_BattleEffectSlots[];

void MagicSpawnVahamut2Debris(void) {
    Vahamut2DebrisEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    Vahamut2DebrisEffect* child;
    s32 rate;

    if (!g_BattlePaused) {
        rate = ((slot->frame * 96) & 0xFF) + 96;
        while (rate >= 0x100) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateDebris)];
            child->startFrame = slot->frame;
            child->pos.vy = -20000;
            child->pos.vx = rand() % 1000 + 5000;
            child->pos.vz = rand() % 20000 - 10000;
            child->vel.vx = rand() % 64 + 64;
            if (rand() & 0x1000) {
                child->pos.vx = -child->pos.vx;
                child->vel.vx = -child->vel.vx;
            }
            child->vel.vy = 0x400;
            child->vel.vz = 0;
            child->scale = rand() % 0x3000 + 0x5000;
            rate -= 0x100;
        }
        slot->frame++;
        if (slot->frame >= 30) {
            slot->startFrame = -1;
        }
    }
}
