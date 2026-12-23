//! PSYQ=3.3 CC1=2.6.3
// mizufuki 0x5e0: one instruction differs (the frame is loaded twice)
#include "mizufuki.h"

extern SpriteRenderDesc g_MagicDrop;

void MagicDrawDrop(void) {
    MagicWaterEffect* effect = CURRENT_EFFECT;
    SVECTOR unused;
    s32 level;

    level = effect->frame;
    if (level < 12) {
        level = 8;
    } else {
        level = DROP_FRAMES - level;
    }
    BattleSetBillboardMatrix(&effect->pos, 0x800, 0);
    g_MagicDrop.color.r = g_MagicDrop.color.g = g_MagicDrop.color.b = level * 0x80 / 8;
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
