//! PSYQ=3.3 CC1=2.6.3
#include "phoenix.h"

#define FEATHERS 20

extern u8 g_MagicFeatherTaken[FEATHERS];
// Of the new feather: first the number of its place round the bird, then the direction of this place. A global, although
// only MagicAddFeathers uses it.
extern s32 g_MagicFeatherAngle;

void MagicDrawFeather(void);

// One a frame, every time in another direction until all are taken.
void MagicAddFeathers(void) {
    MagicPhoenixEffect* effect = CURRENT_EFFECT;
    MagicPhoenixEffect* feather;
    s32 i;

    if (!g_BattlePaused) {
        if (effect->frame == 0) {
            for (i = 0; i < FEATHERS; i++) {
                g_MagicFeatherTaken[i] = 0;
            }
        }
        feather = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawFeather)];
        g_MagicFeatherAngle = rand() % FEATHERS;
        while (g_MagicFeatherTaken[g_MagicFeatherAngle]) {
            g_MagicFeatherAngle = (g_MagicFeatherAngle + 1) % FEATHERS;
        }
        g_MagicFeatherTaken[g_MagicFeatherAngle] = 1;
        g_MagicFeatherAngle = g_MagicFeatherAngle * 0x1000 / FEATHERS + rand() % 153;
        feather->pos.vx = rsin(g_MagicFeatherAngle) * 1500 >> 12;
        feather->pos.vy = -500;
        feather->pos.vz = rcos(g_MagicFeatherAngle) * 1500 >> 12;
        feather->velocity.vx = 0;
        feather->velocity.vz = 0;
        feather->velocity.vy = g_MagicFeatherAngle;
        feather->scale = rand() % 250 + 50;
        feather->spin = rand() % 16 + 16;
        effect->frame++;
        if (effect->frame >= FEATHERS) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
