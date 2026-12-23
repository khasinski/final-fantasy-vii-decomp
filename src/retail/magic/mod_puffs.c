//! PSYQ=3.3 CC1=2.6.3

#include "mod.h"

// Clouds of dust around the target, higher and higher.
void MagicUpdatePuffs(void) {
    MagicSerpentEffect* effect = CURRENT_EFFECT;
    MagicSerpentEffect* puff;
    s16 angle;
    s16 i;
    s32 offset;
    s32 height;

    if (!g_BattlePaused) {
        for (i = 0; i < 2; i++) {
            angle = rand() % 0x1000;
            puff = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawPuff)];
            puff->pos.vx = effect->pos.vx + ((rsin(angle) * 400) >> 12);
            offset = rand();
            height = (u16)effect->pos.vy + effect->frame * 30;
            puff->pos.vy = offset % 600 + height - 800;
            puff->pos.vz = effect->pos.vz + ((rcos(angle) * 400) >> 12);
            puff->type = effect->type;
        }
        effect->frame++;
        if (effect->frame == PUFF_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
