//! PSYQ=3.3 CC1=2.6.3

#include "common.h"
#include "magic/magic.h"
#include "magic/magic_private.h"
#include "battle/battle.h"

// Cross-slash (凶斬り / Kyogiri): three strokes that form the kanji slam onto the
// target one after the other, then burst together.

#define STROKE_ZOOM_FRAMES 4
#define BURST_FRAME 52 // of KyogiriAnimationUpdate
#define BURST_FRAMES 8 // a stroke leaves an afterimage on each
#define AFTERIMAGE_LIFETIME 8

typedef struct {
    s16 StartFrame; // stroke: the frame it was started on; burst: how many came before it
    s16 AnimationFrame;
    s16 TargetIndex;
    char pad0[2];
    SVECTOR Pos;
    SpriteAnim* Frames;
    s16 DepthBias;
    char pad1[0xA];
} KyogiriData;

extern KyogiriData g_BattleEffectSlots[];

u_long kyogiri_texture[] = {
#include "magic_kyogiri/kyogiri_texture.inc"
};
u_long kyogiri_stroke1_frames[8] = {8227, 1, 0x10000, 256, 0xFFE8FFE1, 0x80001, 0x7808002C, 0x37000F};
u_long kyogiri_stroke2_frames[23] = {
    8227, 1, 0x40000, 256, 0xFFE10010, 0x10070, 0x7808002C, 0x3E0010, 256, 0x80008, 0x280068, 0x7808002C, 0x80008,
    256, 0x10FFF0, 0x300050, 0x7808002C, 0x80020, 256, 0x18FFE0, 0x380040, 0x7808002C, 0x70030,
};
u_long kyogiri_stroke3_frames[38] = {
    8227, 1, 0x70000, 256, 0xFFE0FFE1, 0x400001, 0x7808002C, 0x8002F, 256, 0xFFE8FFE8, 0x480008, 0x7808002C, 0x80028,
    256, 0xFFF0FFF0, 0x500010, 0x7808002C, 0x180020, 256, 16, 0x600030, 0x7808002C, 0x80008, 256, 0x8FFE8, 0x680008,
    0x7808002C, 0x80010, 256, 0x80000, 0x680020, 0x7808002C, 0x80010, 256, 0x10FFE8, 0x700008, 0x7808002C, 0x80008,
};

// One afterimage of a bursting stroke. The later ones are larger and turned
// further.
static void KyogiriRenderBurst(void) {
    SpriteRenderDesc desc;
    VECTOR scale;
    MATRIX matrix;
    SVECTOR rot;
    KyogiriData* effect = &g_BattleEffectSlots[g_BattleEffectCursor];

    desc.frames = effect->Frames;
    desc.frameIndex = 0;
    desc.color.r = desc.color.g = desc.color.b = -(effect->AnimationFrame * 128) / AFTERIMAGE_LIFETIME + 128;
    desc.color.cd = 0x2E; // POLY_FT4, semi-transparent
    scale.vx = scale.vy = scale.vz = effect->StartFrame * 0x6FFF / BURST_FRAMES + 0x1000;
    rot.vx = rot.vy = 0;
    rot.vz = effect->StartFrame * 0x100;
    RotMatrixYXZ(&rot, &matrix);
    ScaleMatrix(&matrix, &scale);
    BattleSetMatrixPosition(&effect->Pos, effect->DepthBias, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    g_BattlePrim = BattleSpriteAnimAdd(&desc, g_cDb->ot, 12, g_BattlePrim);
    if (g_BattlePaused == 0) {
        effect->AnimationFrame++;
        if (effect->AnimationFrame >= AFTERIMAGE_LIFETIME) {
            effect->StartFrame = EFFECT_DONE;
        }
    }
}

// Shrinks onto the target while fading in, stays until BURST_FRAME, then leaves
// an afterimage every frame.
static void KyogiriRenderStroke(void) {
    SpriteRenderDesc desc;
    // Not used: BattleSetBillboardMatrix does the work for which other effects keep these three.
    VECTOR unusedScale; // see above
    MATRIX unusedMatrix;
    SVECTOR unusedRotation;
    KyogiriData* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    KyogiriData* child;
    s32 frame;
    s32 burst;

    desc.frames = effect->Frames;
    desc.frameIndex = 0;
    frame = effect->AnimationFrame;
    if (frame < STROKE_ZOOM_FRAMES) {
        desc.color.r = desc.color.g = desc.color.b = frame * 32;
        desc.color.cd = 0x2E;
        BattleSetBillboardMatrix(&effect->Pos, (s16)(-(effect->AnimationFrame * 0x3000) / STROKE_ZOOM_FRAMES + 0x4000),
                                 effect->DepthBias);
        g_BattlePrim = BattleSpriteAnimAdd(&desc, g_cDb->ot, 12, g_BattlePrim);
    } else {
        burst = frame + effect->StartFrame;
        if (burst < BURST_FRAME) {
            desc.color.r = desc.color.g = desc.color.b = 128;
            desc.color.cd = 0x2E;
            BattleSetBillboardMatrix(&effect->Pos, 0x1000, effect->DepthBias);
            g_BattlePrim = BattleSpriteAnimAdd(&desc, g_cDb->ot, 12, g_BattlePrim);
        } else {
            burst -= BURST_FRAME;
            if (burst < BURST_FRAMES) {
                if (g_BattlePaused == 0) {
                    child = &g_BattleEffectSlots[BattleEffectRegister(KyogiriRenderBurst)];
                    child->AnimationFrame = burst * 3 / 4;
                    child->Pos = effect->Pos;
                    child->Frames = effect->Frames;
                    child->StartFrame = burst;
                    child->DepthBias = effect->DepthBias;
                }
            } else {
                effect->StartFrame = EFFECT_DONE;
                return;
            }
        }
    }
    if (g_BattlePaused == 0) {
        effect->AnimationFrame++;
    }
}

static void KyogiriAnimationUpdate(void) {
    KyogiriData* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    KyogiriData* child;

    if (g_BattlePaused == 0) {
        if (effect->AnimationFrame == 20) {
            child = &g_BattleEffectSlots[BattleEffectRegister(KyogiriRenderStroke)];
            child->Frames = (SpriteAnim*)kyogiri_stroke1_frames;
            child->StartFrame = effect->AnimationFrame;
            child->Pos = effect->Pos;
            child->DepthBias = effect->DepthBias;
        }
        if (effect->AnimationFrame == 24) {
            BattlePlaySoundCentered(SFX_SWORD_HIT);
        }
        if (effect->AnimationFrame == 30) {
            child = &g_BattleEffectSlots[BattleEffectRegister(KyogiriRenderStroke)];
            child->Frames = (SpriteAnim*)kyogiri_stroke2_frames;
            child->StartFrame = effect->AnimationFrame;
            child->Pos = effect->Pos;
            child->DepthBias = effect->DepthBias;
        }
        if (effect->AnimationFrame == 34) {
            BattlePlaySoundCentered(SFX_SWORD_HIT);
        }
        if (effect->AnimationFrame == 41) {
            child = &g_BattleEffectSlots[BattleEffectRegister(KyogiriRenderStroke)];
            child->Frames = (SpriteAnim*)kyogiri_stroke3_frames;
            child->StartFrame = effect->AnimationFrame;
            child->Pos = effect->Pos;
            child->DepthBias = effect->DepthBias;
        }
        if (effect->AnimationFrame == 45) {
            BattlePlaySoundCentered(SFX_SWORD_CRIT);
        }
        if (effect->AnimationFrame == BURST_FRAME) {
            *BattleEventQueuePush(BATTLE_EVENT_TARGET_IMPACT) = effect->TargetIndex;
            BattlePlaySoundCentered(SFX_021);
            effect->StartFrame = EFFECT_DONE;
        }
        effect->AnimationFrame++;
    }
}

static void KyogiriAttachToTarget(s32 target, s32 caster) {
    KyogiriData* effect = &g_BattleEffectSlots[BattleEffectRegister(KyogiriAnimationUpdate)];

    effect->TargetIndex = target;
    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &effect->Pos);
    effect->DepthBias = -g_BattleModels[target].collisionRadius;
}

void MAGIC_Kyogiri(s32 targetMask, s32 caster) {
    BattleSetLoadTimToVram(kyogiri_texture, 0, 0, 0);
    MagicAnimationRegister(targetMask, caster, 0, KyogiriAttachToTarget);
}
