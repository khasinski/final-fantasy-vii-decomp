//! PSYQ=3.3 CC1=2.6.3
#include "kyogiri.h"

MATRIX* BattleSetMatrixPosition(SVECTOR* pos, s32 depth, MATRIX* matrix);

extern SpriteAnim g_MagicFirstCut;
extern SpriteAnim g_MagicSecondCut;
extern SpriteAnim g_MagicThirdCut;

void MagicDrawFlash(void) {
    MagicSlashEffect* effect = CURRENT_EFFECT;
    SpriteRenderDesc sprite;
    VECTOR scale;
    MATRIX matrix;
    SVECTOR rotation;

    sprite.frames = effect->frames;
    sprite.frameIndex = 0;
    sprite.color.r = sprite.color.g = sprite.color.b = -(effect->frame << 7) / FLASH_FRAMES + 0x80;
    sprite.color.cd = 0x2E;
    scale.vx = scale.vy = scale.vz = effect->startFrame * 0x6FFF / FLASH_COUNT + 0x1000;
    rotation.vx = rotation.vy = 0;
    rotation.vz = effect->startFrame * 256;
    RotMatrixYXZ(&rotation, &matrix);
    ScaleMatrix(&matrix, &scale);
    BattleSetMatrixPosition(&effect->pos, effect->depth, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&sprite, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame >= FLASH_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// The three cuts stay on the target until the last is made and burst together.
void MagicDrawCut(void) {
    MagicSlashEffect* effect = CURRENT_EFFECT;
    MagicSlashEffect* flash;
    SpriteRenderDesc sprite;
    VECTOR unusedScale; // the original reserves this space
    MATRIX unusedMatrix; // the original reserves this space
    SVECTOR unusedRotation; // the original reserves this space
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
            if (frame < FLASH_COUNT) {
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

void MagicUpdateCuts(void) {
    MagicSlashEffect* effect = CURRENT_EFFECT;
    MagicSlashEffect* cut;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 5) {
        cut = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawCut)];
        cut->frames = &g_MagicFirstCut;
        cut->startFrame = effect->frame;
        cut->pos = effect->pos;
        cut->depth = effect->depth;
    }
    if (effect->frame == 9) {
        BattleAkaoCommand(AKAO_PLAY_SOUND, BattlePositionToStereoPan(&effect->pos), 0x12);
    }
    if (effect->frame == 15) {
        cut = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawCut)];
        cut->frames = &g_MagicSecondCut;
        cut->startFrame = effect->frame;
        cut->pos = effect->pos;
        cut->depth = effect->depth;
    }
    if (effect->frame == 19) {
        BattleAkaoCommand(AKAO_PLAY_SOUND, BattlePositionToStereoPan(&effect->pos), 0x12);
    }
    if (effect->frame == 26) {
        cut = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawCut)];
        cut->frames = &g_MagicThirdCut;
        cut->startFrame = effect->frame;
        cut->pos = effect->pos;
        cut->depth = effect->depth;
    }
    if (effect->frame == 30) {
        BattleAkaoCommand(AKAO_PLAY_SOUND, BattlePositionToStereoPan(&effect->pos), 0x1B);
    }
    if (effect->frame == CUT_FRAMES) {
        BattleQueueTargetImpact(effect->target);
        BattleAkaoCommand(AKAO_PLAY_SOUND, BattlePositionToStereoPan(&effect->pos), 0x21);
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

void MagicSpawnCuts(s32 target, s32 caster) {
    MagicSlashEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateCuts)];

    effect->target = target;
    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &effect->pos);
    effect->depth = -g_BattleModels[target].collisionRadius;
}
