//! PSYQ=3.3 CC1=2.6.3
#include "kujata.h"

typedef struct {
    s16 state;
    s16 frame;
    SVECTOR pos;
    SVECTOR rot;
    s16 pad14[6];
} KujataPillarEffect;

extern KujataPillarEffect g_BattleEffectSlots[];

void MagicSpawnKujataPillars(void) {
    KujataPillarEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    KujataPillarEffect* child;
    s32 angle;
    s32 radius;

    if (!g_BattlePaused) {
        if ((slot->frame & 1) == 0) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdatePillar)];
            angle = rand() & 0xFFF;
            radius = rand() % 500 + 1000;
            child->pos.vx = (radius * rsin(angle)) >> 12;
            child->pos.vy = 0;
            child->pos.vz = (radius * rcos(angle)) >> 12;
            child->rot.vx = child->rot.vy = child->rot.vz = 0;
        }
        slot->frame++;
        if (slot->frame >= 30) {
            slot->state = -1;
            slot->rot.vy += 0x40;
        }
    }
}
