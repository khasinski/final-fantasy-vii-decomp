//! PSYQ=3.3 CC1=2.6.3
// berserk: both match, but the pointers of the initialisers are in .rodata only, where the tools do not resolve them
#include "berserk.h"

extern s32 g_MagicFaceFrames[];
extern s32 g_MagicSteamFrames[];

void MagicDrawFace(void) {
    SpriteRenderDesc sprite = {(SpriteAnim*)g_MagicFaceFrames, {0x80, 0x80, 0x80, 0x2E}, 0, 0};
    MagicBerserkEffect* effect = CURRENT_EFFECT;

    sprite.frameIndex = effect->frame & 3;
    if (effect->frame < 12) {
        sprite.color.r = sprite.color.g = sprite.color.b = 0x80;
    } else {
        sprite.color.r = sprite.color.g = sprite.color.b = 0x80 - ((effect->frame - 12) << 7) / 5;
    }
    BattleSetBillboardMatrix(&effect->pos, 0x2500, effect->depth);
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&sprite, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame >= 17) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawSteam(void) {
    SpriteRenderDesc sprite = {(SpriteAnim*)g_MagicSteamFrames, {0x80, 0x80, 0x80, 0x2E}, 0, 0};
    MagicBerserkEffect* effect = CURRENT_EFFECT;

    sprite.frameIndex = effect->frame;
    BattleSetBillboardMatrix(&effect->pos, 0x1500, 0);
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&sprite, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        effect->velocity.vy -= 8;
        if (++effect->frame >= 14) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
