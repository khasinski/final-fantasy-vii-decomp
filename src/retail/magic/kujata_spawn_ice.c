//! PSYQ=3.3 CC1=2.6.3
#include "kujata.h"

typedef struct {
    s16 state;
    s16 frame;
    SVECTOR pos;
    s16 rotX;
    s16 rotY;
    s16 rotZ;
    s16 pad12[7];
} KujataIceEffect;

extern KujataIceEffect g_BattleEffectSlots[];

void MagicSpawnIceShards(void) {
    KujataIceEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    KujataIceEffect* child;
    s32 i;

    if (!g_BattlePaused) {
        for (i = 0; i < 3; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateIceShard)];
            child->pos.vx = 0;
            child->pos.vy = -1000;
            child->pos.vz = 0;
            child->rotX = rand() % 1024 + 256;
            child->rotY = rand() & 0xFFF;
            child->rotZ = 0;
        }
        slot->frame++;
        if (slot->frame >= 5) {
            slot->state = -1;
        }
    }
}
