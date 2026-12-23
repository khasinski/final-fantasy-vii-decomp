//! PSYQ=3.3 CC1=2.6.3
#include "mizufuki.h"

extern SpriteRenderDesc g_MagicDrop;

// Falls in an arc, at full brightness for 12 frames and then darker.
void MagicDrawDrop(void) {
    MagicWaterEffect* effect = CURRENT_EFFECT;
    s16 frame = effect->frame;
    s16 level;

    if (frame < 12) {
        level = 8;
    } else {
        level = DROP_FRAMES - frame;
    }
    BattleSetBillboardMatrix(&effect->pos, 0x800, 0);
    g_MagicDrop.color.r = g_MagicDrop.color.g = g_MagicDrop.color.b = level << 4;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicDrop, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        effect->velocity.vy += 10;
        effect->frame++;
        if (effect->frame == DROP_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
