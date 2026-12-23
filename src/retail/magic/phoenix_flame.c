//! PSYQ=3.3 CC1=2.6.3
#include "phoenix.h"

extern SpriteRenderDesc g_MagicFlame;

void MagicDrawSparkle(void);

// The falling flame leaves three sparks every four frames.
void MagicDrawFlame(void) {
    MagicPhoenixEffect* effect = CURRENT_EFFECT;
    MagicPhoenixEffect* spark;
    s32 count;

    MagicSetSpriteMatrix(&effect->pos, 0x400, 0);
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicFlame, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        for (count = ((effect->frame * 192) & 0xFF) + 192; count >= 256; count -= 256) {
            spark = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSparkle)];
            spark->pos.vx = effect->pos.vx + rand() % 400 - 200;
            spark->pos.vy = effect->pos.vy + rand() % 400 - 200;
            spark->pos.vz = effect->pos.vz + rand() % 400 - 200;
            spark->scale = 0x1000;
        }
        effect->frame++;
        if (effect->frame >= 20) {
            effect->startFrame = EFFECT_DONE;
        } else {
            effect->pos.vy += effect->velocity.vy;
        }
    }
}
