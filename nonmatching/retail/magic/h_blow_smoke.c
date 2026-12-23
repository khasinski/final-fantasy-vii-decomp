//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame; // of the trail of rings: how many there are
    s16 frame;
    SVECTOR pos;
    SVECTOR rotation;
    s16 pad14[4];
    s16 scale;
    s16 pad1E;
} MagicBlowEffect;

extern MagicBlowEffect g_BattleEffectSlots[];
void MagicDrawSmoke(void);

void MagicSpawnSmoke(void) {
    MagicBlowEffect* effect = CURRENT_EFFECT;
    MagicBlowEffect* child;
    s32 angle;
    s32 i;

    if (!g_BattlePaused) {
        for (i = 0x200; i >= 0x100; i -= 0x100) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSmoke)];
            angle = rand() & 0xFFF;
            child->pos.vx = (rsin(angle) * 100) >> 12;
            child->pos.vy = ((rcos(angle) * 100) >> 12) - 500;
            child->pos.vz = -500;
            child->rotation.vx = rand() % 128 - 0x240;
            child->rotation.vy = 0;
            child->rotation.vz = angle;
            child->scale = 0x2000;
        }
        if (++effect->frame >= 5) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
