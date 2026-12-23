//! PSYQ=3.3 CC1=2.6.3

#include "card.h"

// Swing the card away from the caster, then accelerate it upwards.
void MagicCardDraw(void) {
    SVECTOR angles;
    SVECTOR facing;
    SVECTOR offset;
    MATRIX transform;
    MATRIX rotation;
    VECTOR scale;
    s32 turn;
    ModelRenderDesc* desc;
    MagicCardEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];

    turn = effect->frame < 9 ? effect->frame << 7 : 1024;
    facing.vx = 0;
    facing.vy = g_MagicCardOrigin.pad;
    facing.vz = 0;
    RotMatrix(&facing, &transform);
    MagicRotateAboutAxis(-turn, &rotation, &g_MagicCardAxis);
    MulMatrix2(&transform, &rotation);
    offset.vx = 0;
    offset.vy = effect->pos.pad;
    offset.vz = 0;
    ApplyMatrixSV(&rotation, &offset, &offset);
    angles.vx = 0;
    angles.vy = 0;
    angles.vz = 2048;
    RotMatrix(&angles, &transform);
    MulMatrix2(&rotation, &transform);
    transform.t[0] = effect->pos.vx + offset.vx;
    transform.t[1] = effect->pos.vy + offset.vy;
    transform.t[2] = effect->pos.vz + offset.vz;
    scale.vx = scale.vy = scale.vz = effect->scale;
    ScaleMatrix(&transform, &scale);
    CompMatrix(&g_BattleWorldView.m, &transform, &transform);
    SetRotMatrix(&transform);
    SetTransMatrix(&transform);
    desc = (ModelRenderDesc*)getScratchAddr(0);
    desc->model = g_MagicCardModel;
    desc->flags = 0;
    desc->uvOffset = 0;
    desc->color = 128;
    desc->tpage = 32;
    desc->clut = 0;
    g_MagicPrimBuffer = BattleModelAddPrims(desc, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 18) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        if (effect->frame >= 8) {
            effect->pos.vy += effect->velocity.vy;
            effect->velocity.vy += effect->velocity.vy / 6;
        }
        effect->frame++;
    }
}

// Show the card in camera space before launching it at the target.
void MagicCardTurn(void) {
    SVECTOR tilt;
    SVECTOR facing;
    SVECTOR unused; // Same reserved stack slots as the other card passes.
    MATRIX transform;
    MATRIX rotation;
    VECTOR unusedScale; // the original reserves this space
    ModelRenderDesc* desc;
    MagicCardEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];

    tilt.vx = 1024;
    tilt.vy = 0;
    tilt.vz = 0;
    RotMatrix(&tilt, &transform);
    transform.t[0] = 0;
    transform.t[1] = effect->pos.vy - 40;
    transform.t[2] = 896;
    facing.vx = 0;
    facing.vy = effect->yaw;
    facing.vz = 0;
    RotMatrix(&facing, &rotation);
    MulMatrix2(&rotation, &transform);
    SetRotMatrix(&transform);
    SetTransMatrix(&transform);
    desc = (ModelRenderDesc*)getScratchAddr(0);
    desc->model = g_MagicCardModel;
    desc->flags = 0;
    desc->uvOffset = 0;
    desc->color = 128;
    desc->tpage = 32;
    desc->clut = 0;
    g_MagicPrimBuffer = BattleModelAddPrims(desc, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 48) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        if (effect->frame < 8) {
            effect->pos.vy += effect->velocity.vy;
            effect->velocity.vy -= effect->velocity.vy >> 5;
            if (effect->velocity.vy < 2) {
                effect->velocity.vy = 1;
            }
        } else if (effect->frame < 40) {
            effect->pos.vy = (u32)(rsin((effect->frame - 8) << 7) * 3) >> 9;
            if (effect->frame >= 22 && effect->frame < 34) {
                effect->yaw -= 170;
            }
        } else {
            effect->pos.vy += effect->velocity.vy;
            effect->velocity.vy += effect->velocity.vy >> 2;
        }
        effect->frame++;
    }
}

void MagicCardStrike(void) {
    SVECTOR angles;
    SVECTOR unusedFacing; // the original reserves this space
    SVECTOR unusedOffset; // the original reserves this space
    MATRIX transform;
    MATRIX unusedRotation; // the original reserves this space
    VECTOR scale;
    s32 pan;
    ModelRenderDesc* desc;
    MagicCardEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];

    angles.vx = 0;
    angles.vy = effect->yaw;
    angles.vz = 2048;
    RotMatrix(&angles, &transform);
    transform.t[0] = effect->pos.vx;
    transform.t[1] = effect->pos.vy;
    transform.t[2] = effect->pos.vz;
    scale.vx = scale.vy = scale.vz = effect->scale;
    ScaleMatrix(&transform, &scale);
    CompMatrix(&g_BattleWorldView.m, &transform, &transform);
    SetRotMatrix(&transform);
    SetTransMatrix(&transform);
    desc = (ModelRenderDesc*)getScratchAddr(0);
    desc->model = g_MagicCardModel;
    desc->flags = 0;
    desc->uvOffset = 0;
    desc->color = 128;
    desc->tpage = 32;
    desc->clut = 0;
    if (effect->frame >= 12) {
        desc->flags = MODEL_SEMI_TRANS;
        desc->color = 128 - (effect->frame - 12) * 16;
    }
    g_MagicPrimBuffer = BattleModelAddPrims(desc, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 20) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        if (effect->frame == 10) {
            pan = BattlePositionToStereoPan(&effect->pos);
            if (pan > 64) {
                BattleSpawnFloatingIcon(g_MagicFirstTarget, 0x118);
            } else {
                BattleSpawnFloatingIcon(g_MagicFirstTarget, 0x18);
            }
            BattleAkaoCommand(AKAO_PLAY_SOUND, pan, 0x1D8);
        }
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vz += effect->velocity.vz;
        effect->frame++;
        effect->velocity.vx += effect->velocity.vx >> 4;
        effect->velocity.vz += effect->velocity.vz >> 4;
    }
}

void MagicCardSequence(void) {
    SVECTOR unused; // Reserved stack space in the original function.
    MATRIX rotation;
    VECTOR direction;
    VECTOR axis;
    s32 distance;
    s32 angle;
    MagicCardEffect* child;
    MagicCardEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];

    // The three tasks start on separate frames of the same unpaused timeline.
    if (!g_BattlePaused) {
        if (effect->frame == 2) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicCardDraw)];
            child->pos = g_MagicCardOrigin;
            distance = g_BattleModels[g_MagicCaster].rootTrans.vy - g_MagicCardOrigin.vy;
            if (distance < 0) {
                distance = -distance;
            }
            child->pos.pad = distance;
            child->velocity.vy = -300;
            child->scale = 0x2000;
            BattleAkaoCommand(AKAO_PLAY_SOUND, BattlePositionToStereoPan(&g_MagicCardOrigin), 0x1D5);
        }
        if (effect->frame == 24) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicCardTurn)];
            child->pos.vy = -266;
            child->velocity.vy = 33;
            child->yaw = 0;
            BattleAkaoCommand(AKAO_PLAY_SOUND, 64, 0x1D6);
        }
        if (effect->frame == 72) {
            BattleGetPartPosition(g_MagicFirstTarget, g_BattleModels[g_MagicFirstTarget].boneIndices[0], &effect->pos);
            direction.vx = effect->pos.vx - g_BattleCameraPos.vx;
            direction.vy = 0;
            direction.vz = effect->pos.vz - g_BattleCameraPos.vz;
            distance = SquareRoot0(VectorNormal(&direction, &direction)) / 12;
            angle = MagicGetRotationAxis(&g_MagicCardForward, &direction, &axis);
            MagicRotateAboutAxis(angle, &rotation, &axis);
            ApplyMatrixLV(&rotation, &g_MagicCardForward, &direction);
            if (axis.vy < 0) {
                angle = -angle;
            }
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicCardStrike)];
            child->pos.vx = g_BattleCameraPos.vx;
            child->pos.vy = effect->pos.vy;
            child->pos.vz = g_BattleCameraPos.vz;
            child->velocity.vx = (distance * direction.vx) >> 12;
            child->velocity.vy = 0;
            child->velocity.vz = (distance * direction.vz) >> 12;
            child->yaw = angle;
            child->scale = 0x2666;
            BattleAkaoCommand(AKAO_PLAY_SOUND, BattlePositionToStereoPan(&effect->pos), 0x1D7);
        }
        if (effect->frame >= 90) {
            effect->startFrame = EFFECT_DONE;
        }
        effect->frame++;
    }
}

void MagicCardSetOrigin(void) {
    SVECTOR angles;
    MATRIX rotation;

    BattleGetPartPosition(g_MagicCaster, g_BattleModels[g_MagicCaster].boneIndices[10], &g_MagicCardOrigin);
    g_MagicCardOrigin.vy -= 224;
    g_MagicCardOrigin.pad = g_BattleModels[g_MagicCaster].rootRot.vy;
    angles.vx = 0;
    angles.vy = g_MagicCardOrigin.pad;
    angles.vz = 0;
    RotMatrix(&angles, &rotation);
    ApplyMatrixLV(&rotation, &g_MagicCardForward, &g_MagicCardWorldForward);
    ApplyMatrixLV(&rotation, &g_MagicCardAxis, &g_MagicCardWorldAxis);
}
