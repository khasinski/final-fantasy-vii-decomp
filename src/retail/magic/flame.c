//! PSYQ=3.3 CC1=2.6.3
#include "flame.h"

extern s32 g_MagicStyle;
extern MagicFlame g_MagicFlames[FLAME_COUNT];
extern SpriteRenderDesc g_MagicFire;
extern SVECTOR* g_MagicFirePos;
extern s32 g_MagicMixedClut;
extern MagicStreamWork* g_MagicStreamWork;
extern SVECTOR g_MagicRightMuzzle;
extern SVECTOR g_MagicLeftMuzzle;
extern MagicHandWork* g_MagicHandWork;

void MagicStart(s32 targets, s32 caster) {
    g_MagicStyle = MAGIC_FLAME_RED;
    MagicStartRight(targets, caster);
    BattleAkaoCommand(AKAO_PLAY_SOUND, BattleEntityGetStereoPan(targets), 0x1DE);
}

void MagicStartRightBlue(s32 targets, s32 caster) {
    g_MagicStyle = MAGIC_FLAME_BLUE;
    MagicStartRight(g_BattleCurrentTargetMask, caster);
    BattleAkaoCommand(AKAO_PLAY_SOUND, BattleEntityGetStereoPan(g_BattleCurrentTargetMask), 0x1FA);
}

void MagicStartLeftBlue(s32 targets, s32 caster) {
    g_MagicStyle = MAGIC_FLAME_BLUE;
    MagicStartLeft(g_BattleCurrentTargetMask, caster);
    BattleAkaoCommand(AKAO_PLAY_SOUND, BattleEntityGetStereoPan(g_BattleCurrentTargetMask), 0x1FA);
}

void MagicStartBothRed(s32 targets, s32 caster) {
    g_MagicStyle = MAGIC_FLAME_RED;
    MagicStartBoth(targets, caster);
    BattleAkaoCommand(AKAO_PLAY_SOUND, BattleEntityGetStereoPan(targets), 0x1DE);
}

void MagicStartBothBlue(s32 targets, s32 caster) {
    g_MagicStyle = MAGIC_FLAME_BLUE;
    MagicStartBoth(targets, caster);
}

void MagicStartBothMixed(s32 targets, s32 caster) {
    g_MagicStyle = MAGIC_FLAME_MIXED;
    MagicStartBoth(targets, caster);
    BattleAkaoCommand(AKAO_PLAY_TWO_SOUNDS, BattleEntityGetStereoPan(targets), 0x1DE, 0x1FA);
}

void MagicStartMuzzlesRed(s32 targets, s32 caster) {
    g_MagicStyle = MAGIC_FLAME_RED;
    MagicStartMuzzles(targets, caster);
    BattleAkaoCommand(AKAO_PLAY_SOUND, BattleEntityGetStereoPan(targets), 0x1DE);
}

void MagicDrawFlame(MagicFlame* flame) {
    s32 sway = rsin(flame->turn * flame->frame / 20);

    g_MagicFirePos->vx = flame->pos.vx + ((flame->reach.vx * sway) >> 12);
    g_MagicFirePos->vy = flame->pos.vy + ((flame->reach.vy * sway) >> 12) + flame->height;
    g_MagicFirePos->vz = flame->pos.vz + ((flame->reach.vz * sway) >> 12);
    g_MagicFire.frameIndex = flame->frame * 10 / flame->lifetime | SPRITE_CLUT_BIAS;
    g_MagicFire.clutBias = flame->clut;
    BattleSetBillboardMatrix(g_MagicFirePos, 0x1800, -0x180);
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicFire, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++flame->frame >= flame->lifetime) {
            flame->startFrame = EFFECT_DONE;
        } else {
            flame->height += flame->speed;
            flame->speed += flame->gravity;
        }
    }
}

void MagicDrawFlames(void) {
    MagicStreamEffect* effect = CURRENT_EFFECT;
    s32 count;
    s32 i;

    count = 0;
    for (i = 0; i < FLAME_COUNT; i++) {
        if (g_MagicFlames[i].startFrame != EFFECT_DONE) {
            MagicDrawFlame(&g_MagicFlames[i]);
            count++;
        }
    }
    if (count == 0 && g_BattleEffectCount < 3) {
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicClearFlames(void) {
    s32 i;

    for (i = FLAME_COUNT - 1; i >= 0; i--) {
        g_MagicFlames[i].startFrame = EFFECT_DONE;
    }
}

MagicFlame* MagicAddFlame(void) {
    s32 i;

    for (i = 0; i < FLAME_COUNT; i++) {
        if (g_MagicFlames[i].startFrame == EFFECT_DONE) {
            g_MagicFlames[i].startFrame = 0;
            g_MagicFlames[i].frame = 0;
            return &g_MagicFlames[i];
        }
    }
    return NULL;
}

void MagicAddFlames(SVECTOR* pos, SVECTOR* direction, s32 frame, s32 count) {
    MagicFlame* flame;
    s32 length;
    s32 i;

    for (i = 0; i < count; i++) {
        flame = MagicAddFlame();
        flame->lifetime = rand() % 15 + 10;
        flame->pos.vx = pos->vx + (rand() % 200 - 100);
        flame->pos.vy = pos->vy + (rand() % 200 - 100);
        flame->pos.vz = pos->vz + (rand() % 200 - 100);
        length = ((rsin((frame << 12) / 6) << 10) >> 12) + 0xE00 + rand() % 0x400;
        flame->reach.vx = (direction->vx * length) >> 12;
        flame->reach.vy = (direction->vy * length) >> 12;
        flame->reach.vz = (direction->vz * length) >> 12;
        flame->height = 0;
        flame->speed = 75;
        flame->gravity = -(rand() % 15 + 5);
        flame->turn = rand() % 384 + 0x440;
        switch (g_MagicStyle) {
        case MAGIC_FLAME_RED:
            flame->clut = 0;
            break;
        case MAGIC_FLAME_BLUE:
            flame->clut = BLUE_CLUT;
            break;
        case MAGIC_FLAME_MIXED:
            flame->clut = g_MagicMixedClut;
            break;
        }
    }
    g_MagicMixedClut ^= BLUE_CLUT;
}

void MagicUpdateStream(void) {
    MagicStreamEffect* effect = CURRENT_EFFECT;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        MagicClearFlames();
        BattleEffectRegister(MagicDrawFlames);
    }
    if (effect->frame >= 0 && effect->frame < STREAM_FRAMES) {
        MagicAddFlames(&effect->pos, &effect->direction, effect->frame, FLAMES_PER_FRAME);
    }
    if (effect->frame == HIT_FRAME) {
        BattleQueueTargetImpact(effect->startFrame);
    }
    if (effect->frame == HIT_FRAME) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

// The caster sweeps its two hands over all targets.
void MagicUpdateBoth(void) {
    MagicStreamEffect* effect = CURRENT_EFFECT;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        MagicClearFlames();
        BattleEffectRegister(MagicDrawFlames);
    }
    if (effect->frame >= 0 && effect->frame < STREAM_FRAMES) {
        g_MagicStreamWork->direction.vx = 0;
        g_MagicStreamWork->direction.vy = effect->angle;
        g_MagicStreamWork->direction.vz = 0;
        RotMatrixYXZ(&g_MagicStreamWork->direction, &g_MagicStreamWork->matrix);
        ApplyMatrixSV(&g_MagicStreamWork->matrix, &effect->direction, &g_MagicStreamWork->direction);
        BattleGetPartPosition(effect->startFrame, g_BattleModels[effect->startFrame].boneIndices[RIGHT_HAND],
                              &g_MagicStreamWork->pos);
        MagicAddFlames(&g_MagicStreamWork->pos, &g_MagicStreamWork->direction, effect->frame, FLAMES_PER_FRAME);
        g_MagicStreamWork->direction.vx = 0;
        g_MagicStreamWork->direction.vy = -effect->angle;
        g_MagicStreamWork->direction.vz = 0;
        RotMatrixYXZ(&g_MagicStreamWork->direction, &g_MagicStreamWork->matrix);
        ApplyMatrixSV(&g_MagicStreamWork->matrix, &effect->direction, &g_MagicStreamWork->direction);
        BattleGetPartPosition(effect->startFrame, g_BattleModels[effect->startFrame].boneIndices[LEFT_HAND],
                              &g_MagicStreamWork->pos);
        MagicAddFlames(&g_MagicStreamWork->pos, &g_MagicStreamWork->direction, effect->frame, FLAMES_PER_FRAME);
        effect->angle += effect->turn;
    }
    if (effect->frame == HIT_FRAME) {
        for (i = 0; i < 10; i++) {
            if ((g_MagicTargets >> i) & 1) {
                BattleQueueTargetImpact(i);
            }
        }
    }
    if (effect->frame == HIT_FRAME) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

// The same from two points fixed to one part of the caster.
void MagicUpdateMuzzles(void) {
    MagicStreamEffect* effect = CURRENT_EFFECT;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        MagicClearFlames();
        BattleEffectRegister(MagicDrawFlames);
    }
    if (effect->frame >= 0 && effect->frame < STREAM_FRAMES) {
        BattleComputeRelativeMatrix(&g_BattleWorldView.m,
                                    &g_BattleModels[effect->startFrame].boneTransforms[MUZZLE_BONE].m,
                                    &g_MagicHandWork->matrix);
        SetRotMatrix(&g_MagicHandWork->matrix);
        SetTransMatrix(&g_MagicHandWork->matrix);
        RotTrans(&g_MagicRightMuzzle, &g_MagicHandWork->right, &g_MagicHandWork->flag);
        RotTrans(&g_MagicLeftMuzzle, &g_MagicHandWork->left, &g_MagicHandWork->flag);
        g_MagicHandWork->direction.vx = 0;
        g_MagicHandWork->direction.vy = effect->angle;
        g_MagicHandWork->direction.vz = 0;
        RotMatrixYXZ(&g_MagicHandWork->direction, &g_MagicHandWork->matrix);
        ApplyMatrixSV(&g_MagicHandWork->matrix, &effect->direction, &g_MagicHandWork->direction);
        g_MagicHandWork->pos.vx = g_MagicHandWork->right.vx;
        g_MagicHandWork->pos.vy = g_MagicHandWork->right.vy;
        g_MagicHandWork->pos.vz = g_MagicHandWork->right.vz;
        MagicAddFlames(&g_MagicHandWork->pos, &g_MagicHandWork->direction, effect->frame, FLAMES_PER_FRAME);
        g_MagicHandWork->direction.vx = 0;
        g_MagicHandWork->direction.vy = -effect->angle;
        g_MagicHandWork->direction.vz = 0;
        RotMatrixYXZ(&g_MagicHandWork->direction, &g_MagicHandWork->matrix);
        ApplyMatrixSV(&g_MagicHandWork->matrix, &effect->direction, &g_MagicHandWork->direction);
        g_MagicHandWork->pos.vx = g_MagicHandWork->left.vx;
        g_MagicHandWork->pos.vy = g_MagicHandWork->left.vy;
        g_MagicHandWork->pos.vz = g_MagicHandWork->left.vz;
        MagicAddFlames(&g_MagicHandWork->pos, &g_MagicHandWork->direction, effect->frame, FLAMES_PER_FRAME);
        effect->angle += effect->turn;
    }
    if (effect->frame == HIT_FRAME) {
        for (i = 0; i < 10; i++) {
            if ((g_MagicTargets >> i) & 1) {
                BattleQueueTargetImpact(i);
            }
        }
    }
    if (effect->frame == HIT_FRAME) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

// A stream from one hand of the caster to a target.
#define ATTACH_STREAM(function, hand)                                                                                  \
    void function(s32 target, s32 caster) {                                                                            \
        SVECTOR targetPos;                                                                                             \
        SVECTOR pos; /* unused: left over, START_SWEEP in flame_start.c gets the caster in it */                       \
        MagicStreamEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateStream)];                     \
                                                                                                                       \
        effect->startFrame = target;                                                                                   \
        BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &targetPos);                              \
        BattleGetPartPosition(caster, g_BattleModels[caster].boneIndices[hand], &effect->pos);                         \
        effect->direction.vx = targetPos.vx - effect->pos.vx;                                                          \
        effect->direction.vy = targetPos.vy - effect->pos.vy;                                                          \
        effect->direction.vz = targetPos.vz - effect->pos.vz;                                                          \
    }

ATTACH_STREAM(MagicAttachRight, RIGHT_HAND)
ATTACH_STREAM(MagicAttachLeft, LEFT_HAND)
