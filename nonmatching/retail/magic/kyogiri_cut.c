//! PSYQ=3.3 CC1=2.6.3
// kyogiri
#include "kyogiri.h"

// Not matching: one jump. When the battle is paused, the original jumps to the second test of g_BattlePaused, this
// one past it.
// The three cuts stay on the target until the last is made and burst together.
void MagicDrawCut(void) {
    MagicSlashEffect* effect = CURRENT_EFFECT;
    MagicSlashEffect* flash;
    SpriteRenderDesc sprite;
    VECTOR unusedScale;
    MATRIX unusedMatrix;
    SVECTOR unusedRotation;
    s32 frame;

    sprite.frames = effect->frames;
    sprite.frameIndex = 0;
    if (effect->frame < 4) {
        sprite.color.r = sprite.color.g = sprite.color.b = effect->frame * 32;
        sprite.color.cd = 0x2E;
        BattleSetBillboardMatrix(&effect->pos, (s16)(-(effect->frame * 0x3000) / 4 + 0x4000), effect->depth);
        g_MagicPrimBuffer = BattleSpriteAnimAdd(&sprite, g_cDb->ot, 12, g_MagicPrimBuffer);
    } else {
        frame = effect->frame + effect->startFrame;
        if (frame < CUT_FRAMES) {
            sprite.color.r = sprite.color.g = sprite.color.b = 0x80;
            sprite.color.cd = 0x2E;
            BattleSetBillboardMatrix(&effect->pos, 0x1000, effect->depth);
            g_MagicPrimBuffer = BattleSpriteAnimAdd(&sprite, g_cDb->ot, 12, g_MagicPrimBuffer);
        } else {
            frame -= CUT_FRAMES;
            if (frame < 8) {
                if (!g_BattlePaused) {
                    flash = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawFlash)];
                    flash->frame = frame * 3 / 4;
                    flash->pos = effect->pos;
                    flash->frames = effect->frames;
                    flash->startFrame = frame;
                    flash->depth = effect->depth;
                }
            } else {
                effect->startFrame = EFFECT_DONE;
                return;
            }
        }
    }
    if (!g_BattlePaused) {
        effect->frame++;
    }
}
