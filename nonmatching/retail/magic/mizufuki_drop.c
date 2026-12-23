//! PSYQ=3.3 CC1=2.6.3
// mizufuki 0x5e0: one operand differs (slti takes the copy of the frame instead of the loaded one)
#include "mizufuki.h"

extern SpriteRenderDesc g_MagicDrop;

// Full for 12 frames, then fades.
static inline s32 GetDropLevel(s32 frame) {
    if (frame < 12) {
        return 8;
    }
    return DROP_FRAMES - frame;
}

void MagicDrawDrop(void) {
    MagicWaterEffect* effect = CURRENT_EFFECT;
    SVECTOR unused;
    s32 level = GetDropLevel(effect->frame);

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
