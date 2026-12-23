#include "hades.h"

void MagicSpawnFires(void) {
    HadesFireEffect* slot;
    HadesFireEffect* child;
    s32 i;

    if (!g_BattlePaused) {
        slot = &CURRENT_EFFECT->fire;
        for (i = 0; i < 4; i++) {
            if (slot->frame == g_MagicFireStarts[i]) {
                child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateFire)].fire;
                child->sideA = rand() % 2;
                child->sideB = child->sideA ^ 1;
                child->variant = rand() % 8;
                child->pulse = (rand() % 4) << 10;
                child->index = i;
            }
        }
        if (slot->frame >= g_MagicFireStarts[3]) {
            slot->startFrame = EFFECT_DONE;
        }
        slot->frame++;
    }
}
