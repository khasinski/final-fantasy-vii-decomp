//! PSYQ=3.3 CC1=2.6.3
#include "phoenix.h"

void MagicDrawEmber(void);

// Three embers a frame, somewhere under the bird.
void MagicAddEmbers(void) {
    MagicSpriteEffect* effect = CURRENT_EFFECT;
    MagicSpriteEffect* ember;
    s32 radius;
    s32 angle;
    s32 i;

    if (!g_BattlePaused) {
        for (i = 0; i < 3; i++) {
            ember = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawEmber)];
            ember->scale = rand() % 1536 + 512;
            radius = rand() % 1000 + 500;
            angle = rand() & 0xFFF;
            ember->pos.vx = rsin(angle) * radius >> 12;
            ember->pos.vy = -500;
            ember->pos.vz = rcos(angle) * radius >> 12;
            ember->velocity.vy = -(rand() % 500 + 500);
        }
        effect->frame++;
        if (effect->frame >= 45) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
