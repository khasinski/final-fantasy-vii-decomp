//! PSYQ=3.3 CC1=2.6.3

#define MAGIC_CAMERA_RECHECK_PAUSE // g_BattlePaused is volatile here too
#include "effect.h"

// Cross-slash (Kyogiri): the three strokes of the kanji slam onto the target one after the
// other, then burst together.

#define STROKE_ZOOM_FRAMES 4
#define BURST_FRAME 37 // of MagicUpdateStrokes
#define BURST_LIFETIME 8

typedef struct {
    s16 startFrame; // stroke: the frame it was started on; burst: how many came before it
    s16 frame;
    s16 target;
    s16 caster;
    SVECTOR pos;
    SpriteAnim* frames;
    s16 depthBias;
    s16 pad16[5];
} MagicStrokeEffect;

extern MagicStrokeEffect g_BattleEffectSlots[];
extern SpriteAnim g_MagicStroke1;
extern SpriteAnim g_MagicStroke2;
extern SpriteAnim g_MagicStroke3;

// One afterimage of a bursting stroke. The later ones are larger and turned
// further.
void MagicDrawBurst(void) {
    SpriteRenderDesc desc;
    VECTOR scale;
    MATRIX matrix;
    SVECTOR rot;
    MagicStrokeEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];

    desc.frames = effect->frames;
    desc.frameIndex = 0;
    desc.color.r = desc.color.g = desc.color.b = -(effect->frame * 128) / BURST_LIFETIME - 128;
    desc.color.cd = 0x2E; // POLY_FT4, semi-transparent
    scale.vx = scale.vy = scale.vz = effect->startFrame * 0x6FFF / BURST_LIFETIME + 0x1000;
    rot.vx = rot.vy = 0;
    rot.vz = effect->startFrame * 0x100;
    RotMatrixYXZ(&rot, &matrix);
    ScaleMatrix(&matrix, &scale);
    BattleSetMatrixPosition(&effect->pos, effect->depthBias, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&desc, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
        if (effect->frame >= BURST_LIFETIME) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// Zooms in while fading in, stays until BURST_FRAME, then leaves an
// afterimage every frame.
void MagicDrawStroke(void) {
    SpriteRenderDesc desc;
    VECTOR unusedScale;
    MATRIX unusedMatrix;
    SVECTOR unusedRot;
    MagicStrokeEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    MagicStrokeEffect* child;
    s32 frame;
    s32 burst;

    desc.frames = effect->frames;
    desc.frameIndex = 0;
    frame = effect->frame;
    if (frame < STROKE_ZOOM_FRAMES) {
        desc.color.r = desc.color.g = desc.color.b = frame * 32;
        desc.color.cd = 0x2E;
        BattleSetBillboardMatrix(&effect->pos, (s16)(-(effect->frame * 0x3000) / STROKE_ZOOM_FRAMES + 0x4000),
                                 effect->depthBias);
        g_MagicPrimBuffer = BattleSpriteAnimAdd(&desc, g_cDb->ot, 12, g_MagicPrimBuffer);
    } else {
        burst = frame + effect->startFrame;
        if (burst < BURST_FRAME) {
            desc.color.r = desc.color.g = desc.color.b = 128;
            desc.color.cd = 0x2E;
            BattleSetBillboardMatrix(&effect->pos, 0x1000, effect->depthBias);
            g_MagicPrimBuffer = BattleSpriteAnimAdd(&desc, g_cDb->ot, 12, g_MagicPrimBuffer);
        } else {
            burst -= BURST_FRAME;
            if (burst < BURST_LIFETIME) {
                if (!g_BattlePaused) {
                    child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBurst)];
                    child->frame = burst * 3 / 4;
                    child->pos = effect->pos;
                    child->frames = effect->frames;
                    child->startFrame = burst;
                    child->depthBias = effect->depthBias;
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

void MagicUpdateStrokes(void) {
    MagicStrokeEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    MagicStrokeEffect* child;

    if (!g_BattlePaused) {
        if (effect->frame == 5) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawStroke)];
            child->frames = &g_MagicStroke1;
            child->startFrame = effect->frame;
            child->pos = effect->pos;
            child->depthBias = effect->depthBias;
        }
        if (effect->frame == 9) {
            BattleAkaoCommand(0x20, BattlePositionToStereoPan(&effect->pos), 0x12);
        }
        if (effect->frame == 15) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawStroke)];
            child->frames = &g_MagicStroke2;
            child->startFrame = effect->frame;
            child->pos = effect->pos;
            child->depthBias = effect->depthBias;
        }
        if (effect->frame == 19) {
            BattleAkaoCommand(0x20, BattlePositionToStereoPan(&effect->pos), 0x12);
        }
        if (effect->frame == 26) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawStroke)];
            child->frames = &g_MagicStroke3;
            child->startFrame = effect->frame;
            child->pos = effect->pos;
            child->depthBias = effect->depthBias;
        }
        if (effect->frame == 30) {
            BattleAkaoCommand(0x20, BattlePositionToStereoPan(&effect->pos), 0x1B);
        }
        if (effect->frame == BURST_FRAME) {
            BattleQueueTargetImpact(effect->target);
            BattleAkaoCommand(0x20, BattlePositionToStereoPan(&effect->pos), 0x21);
            effect->startFrame = EFFECT_DONE;
        }
        effect->frame++;
    }
}

void MagicAttachStrokes(s32 target, s32 caster) {
    MagicStrokeEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateStrokes)];

    effect->target = target;
    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &effect->pos);
    effect->depthBias = -g_BattleModels[target].collisionRadius;
}
