//! PSYQ=3.3 CC1=2.6.3
#include "vahamut0.h"

typedef struct {
    s16 state;
    s16 frame;
    SVECTOR pos;
    SVECTOR rot;
    s16 pad14[4];
    s16 scale;
    s16 spin;
} Vahamut0SparkEffect;

extern Vahamut0SparkEffect g_BattleEffectSlots[];

void MagicSpawnVahamutSparks(void) {
    Vahamut0SparkEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    Vahamut0SparkEffect* child;
    s32 rem;

    if (!g_BattlePaused) {
        rem = 0x100;
        if (rem != 0) {
            do {
                child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateSpark)];
                child->pos.vy = 150;
                child->pos.vx = 0;
                child->pos.vz = -750;
                child->rot.vy = 0;
                child->rot.vx = 0;
                child->state = slot->frame;
                g_MagicSparkAngle += (rand() & 0x7FF) + 0x400;
                child->rot.vz = g_MagicSparkAngle;
                child->spin = rand() % 32 + 32;
                if (rand() & 0x800) {
                    child->spin = -child->spin;
                }
                rem -= 0x100;
                child->scale = rand() % 2560 + 0x600;
            } while (rem >= 0x100);
        }
        slot->frame++;
        if (slot->frame >= 63) {
            slot->state = -1;
        }
    }
}
