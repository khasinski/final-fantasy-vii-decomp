//! PSYQ=3.3 CC1=2.6.3
#include "scope.h"

extern SpriteRenderDesc g_MagicFlash;
extern s16 g_MagicBeamLevel;
extern s32 g_MagicBeamInner[];
extern s32 g_MagicBeamOuter[];
extern ModelRenderDesc g_MagicBeam;

// The two sprite animations of the flash follow the model of the inner beam. They are written relative to it,
// because only the table below points at them and no code confirms names of their own.
#define FLASH_START_FRAMES ((SpriteAnim*)&g_MagicBeamInner[0x141])
#define FLASH_END_FRAMES ((SpriteAnim*)&g_MagicBeamInner[0x173])

// The flash at the end of a beam: one animation after the other.
void MagicDrawSightFlash(void) {
    SpriteAnim* animations[2] = {FLASH_START_FRAMES, FLASH_END_FRAMES};
    MagicSightEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, 0x2400, 0);
    g_MagicFlash.frames = animations[effect->animation];
    g_MagicFlash.frameIndex = effect->frame;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicFlash, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame >= animations[effect->animation]->frameCount) {
            if (effect->animation == 0) {
                effect->animation = 1;
                effect->frame = 0;
            } else {
                effect->startFrame = EFFECT_DONE;
            }
        }
    }
}

// One beam of a pair. The odd ones are the wide outer beams, the even ones leave a flash where they end.
s32 MagicDrawSight(void) {
    MATRIX matrix;
    MATRIX view; // unused: the view replaces the matrix in place
    SVECTOR rotation;
    SVECTOR flashRotation;
    SVECTOR end;
    VECTOR scale;
    s32 flag;
    MagicSightEffect* effect = CURRENT_EFFECT;
    MagicSightEffect* child;
    s16 side = (effect->index >> 1) * 2 - 1;

    flashRotation.vx = rotation.vx = rsin(effect->frame << 8) / 40 * side;
    flashRotation.vy = rotation.vy = (rsin(effect->frame << 7) >> 4) * side;
    flashRotation.vz = rotation.vz = 0;
    rotation.vx -= 0x400;
    RotMatrixYXZ(&rotation, &matrix);
    MulMatrix0(&g_MagicBeamBasis, &matrix, &matrix);
    scale.vy = effect->scale;
    scale.vx = scale.vz = !(effect->index & 1) ? 0x3000 : 0x4000;
    ScaleMatrix(&matrix, &scale);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    SetFarColor(0, 0, 0);
    g_MagicBeam.model = !(effect->index & 1) ? g_MagicBeamInner : g_MagicBeamOuter;
    g_MagicBeam.color = !(effect->index & 1) ? 0x1000 - g_MagicBeamLevel * 32 : 0x1000 - g_MagicBeamLevel * 24;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicBeam, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (!(effect->index & 1)) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSightFlash)];
            child->pos.vx = effect->pos.vx;
            child->pos.vy = effect->pos.vy;
            child->pos.vz = effect->pos.vz;
            end.vx = 0;
            end.vy = 0;
            end.vz = effect->length;
            RotMatrixYXZ(&flashRotation, &matrix);
            MulMatrix0(&g_MagicBeamBasis, &matrix, &matrix);
            matrix.t[0] = child->pos.vx;
            matrix.t[1] = child->pos.vy;
            matrix.t[2] = child->pos.vz;
            SetRotMatrix(&matrix);
            SetTransMatrix(&matrix);
            RotTransSV(&end, &child->pos, &flag);
            child->targetPos.vx = 0;
            child->targetPos.vy = effect->targetPos.vy;
            child->targetPos.vz = 0;
            child->animation = 0;
        }
        if (effect->frame < 8) {
            g_MagicBeamLevel++;
        }
        if (effect->frame >= 25) {
            g_MagicBeamLevel--;
        }
        if (++effect->frame == 32) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
