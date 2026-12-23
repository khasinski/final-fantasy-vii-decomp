#include "hades.h"

typedef struct {
    s16 state;
    s16 frame;
    s16 pad04[8];
    s16 sideA;
    s16 sideB;
    s16 variant;
    s16 angle;
    s16 index;
    s16 pad1E;
} HadesFireStart;

extern HadesFireStart g_BattleEffectSlots[];

void MagicSpawnFires(void) {
    HadesFireStart* slot;
    HadesFireStart* child;
    s32 i;

    if (!g_BattlePaused) {
        slot = &g_BattleEffectSlots[g_BattleEffectCursor];
        for (i = 0; i < 4; i++) {
            if (slot->frame == g_MagicFireStarts[i]) {
                child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateFire)];
                child->sideA = rand() % 2;
                child->sideB = child->sideA ^ 1;
                child->variant = rand() % 8;
                child->angle = (rand() % 4) << 10;
                child->index = i;
            }
        }
        if (slot->frame >= g_MagicFireStarts[3]) {
            slot->state = EFFECT_DONE;
        }
        slot->frame++;
    }
}
