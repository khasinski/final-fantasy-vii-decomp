//! PSYQ=3.3 CC1=2.6.3
#include "kujata.h"

typedef struct {
    s16 state;
    s16 frame;
    SVECTOR pos;
    SVECTOR rot;
    s16 pad14[6];
} KujataBoltEffect;

extern KujataBoltEffect g_BattleEffectSlots[];

void MagicDrawKujataBolt(void);

void MagicSpawnKujataBolts(void) {
    KujataBoltEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    KujataBoltEffect* child;
    s32 i;
    s32 angle;

    if (!g_BattlePaused) {
        for (i = 0; i < 1; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawKujataBolt)];
            angle = rand() & 0xFFF;
            child->pos.vx = (rsin(angle) * 4380) >> 12;
            child->pos.vz = (rcos(angle) * 4380) >> 12;
            child->rot.vx = -0x100;
            child->rot.vy = angle;
            child->rot.vz = 0;
        }
        slot->frame++;
        if (slot->frame >= 20) {
            slot->state = -1;
        }
    }
}
