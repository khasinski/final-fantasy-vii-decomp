//! PSYQ=3.3 CC1=2.6.3

#include "common.h"
#include "magic/magic.h"
#include "magic/magic_private.h"
#include "battle/battle.h"

// Cross-slash (凶斬り / Kyogiri): three strokes that form the kanji slam onto the
// target one after the other, then burst together.

#define STROKE_ZOOM_FRAMES 4
#define BURST_FRAME 52 // of MagicUpdateCuts
#define BURST_FRAMES 8 // a stroke leaves an afterimage on each
#define AFTERIMAGE_LIFETIME 8

typedef struct {
    s16 startFrame; // stroke: the frame it was started on; burst: how many came before it
    s16 frame;
    s16 target;
    char pad0[2];
    SVECTOR pos;
    SpriteAnim* frames;
    s16 depthBias;
    char pad1[0xA];
} MagicSlashEffect;

extern MagicSlashEffect g_BattleEffectSlots[];

u_long g_MagicTexture[] = {
#include "magic_kyogiri/g_MagicTexture.inc"
};
u_long g_MagicFirstCut[8] = {8227, 1, 0x10000, 256, 0xFFE8FFE1, 0x80001, 0x7808002C, 0x37000F};
u_long g_MagicSecondCut[23] = {
    8227, 1, 0x40000, 256, 0xFFE10010, 0x10070, 0x7808002C, 0x3E0010, 256, 0x80008, 0x280068, 0x7808002C, 0x80008,
    256, 0x10FFF0, 0x300050, 0x7808002C, 0x80020, 256, 0x18FFE0, 0x380040, 0x7808002C, 0x70030,
};
u_long g_MagicThirdCut[38] = {
    8227, 1, 0x70000, 256, 0xFFE0FFE1, 0x400001, 0x7808002C, 0x8002F, 256, 0xFFE8FFE8, 0x480008, 0x7808002C, 0x80028,
    256, 0xFFF0FFF0, 0x500010, 0x7808002C, 0x180020, 256, 16, 0x600030, 0x7808002C, 0x80008, 256, 0x8FFE8, 0x680008,
    0x7808002C, 0x80010, 256, 0x80000, 0x680020, 0x7808002C, 0x80010, 256, 0x10FFE8, 0x700008, 0x7808002C, 0x80008,
};

// One afterimage of a bursting stroke. The later ones are larger and turned
// further.
static void MagicDrawFlash(void) {
    SpriteRenderDesc desc;
    VECTOR scale;
    MATRIX matrix;
    SVECTOR rot;
    MagicSlashEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];

    desc.frames = effect->frames;
    desc.frameIndex = 0;
    desc.color.r = desc.color.g = desc.color.b = -(effect->frame * 128) / AFTERIMAGE_LIFETIME + 128;
    desc.color.cd = 0x2E; // POLY_FT4, semi-transparent
    scale.vx = scale.vy = scale.vz = effect->startFrame * 0x6FFF / BURST_FRAMES + 0x1000;
    rot.vx = rot.vy = 0;
    rot.vz = effect->startFrame * 0x100;
    RotMatrixYXZ(&rot, &matrix);
    ScaleMatrix(&matrix, &scale);
    BattleSetMatrixPosition(&effect->pos, effect->depthBias, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    g_BattlePrim = BattleSpriteAnimAdd(&desc, g_CurrentDb->ot, 12, g_BattlePrim);
    if (g_BattlePaused == 0) {
        effect->frame++;
        if (effect->frame >= AFTERIMAGE_LIFETIME) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// Shrinks onto the target while fading in, stays until BURST_FRAME, then leaves
// an afterimage every frame.
static void MagicDrawCut(void) {
    SpriteRenderDesc desc;
    // Not used: BattleSetBillboardMatrix does the work for which other effects keep these three.
    VECTOR unusedScale; // see above
    MATRIX unusedMatrix;
    SVECTOR unusedRotation;
    MagicSlashEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    MagicSlashEffect* child;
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
        g_BattlePrim = BattleSpriteAnimAdd(&desc, g_CurrentDb->ot, 12, g_BattlePrim);
    } else {
        burst = frame + effect->startFrame;
        if (burst < BURST_FRAME) {
            desc.color.r = desc.color.g = desc.color.b = 128;
            desc.color.cd = 0x2E;
            BattleSetBillboardMatrix(&effect->pos, 0x1000, effect->depthBias);
            g_BattlePrim = BattleSpriteAnimAdd(&desc, g_CurrentDb->ot, 12, g_BattlePrim);
        } else {
            burst -= BURST_FRAME;
            if (burst < BURST_FRAMES) {
                if (g_BattlePaused == 0) {
                    child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawFlash)];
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
    if (g_BattlePaused == 0) {
        effect->frame++;
    }
}

static void MagicUpdateCuts(void) {
    MagicSlashEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    MagicSlashEffect* child;

    if (g_BattlePaused == 0) {
        if (effect->frame == 20) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawCut)];
            child->frames = (SpriteAnim*)g_MagicFirstCut;
            child->startFrame = effect->frame;
            child->pos = effect->pos;
            child->depthBias = effect->depthBias;
        }
        if (effect->frame == 24) {
            BattlePlaySoundCentered(SFX_SWORD_HIT);
        }
        if (effect->frame == 30) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawCut)];
            child->frames = (SpriteAnim*)g_MagicSecondCut;
            child->startFrame = effect->frame;
            child->pos = effect->pos;
            child->depthBias = effect->depthBias;
        }
        if (effect->frame == 34) {
            BattlePlaySoundCentered(SFX_SWORD_HIT);
        }
        if (effect->frame == 41) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawCut)];
            child->frames = (SpriteAnim*)g_MagicThirdCut;
            child->startFrame = effect->frame;
            child->pos = effect->pos;
            child->depthBias = effect->depthBias;
        }
        if (effect->frame == 45) {
            BattlePlaySoundCentered(SFX_SWORD_CRIT);
        }
        if (effect->frame == BURST_FRAME) {
            *BattleEventQueuePush(BATTLE_EVENT_TARGET_IMPACT) = effect->target;
            BattlePlaySoundCentered(SFX_021);
            effect->startFrame = EFFECT_DONE;
        }
        effect->frame++;
    }
}

static void MagicSpawnCuts(s32 target, s32 caster) {
    MagicSlashEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateCuts)];

    effect->target = target;
    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &effect->pos);
    effect->depthBias = -g_BattleModels[target].collisionRadius;
}

void MAGIC_Kyogiri(s32 targetMask, s32 caster) {
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    MagicAnimationRegister(targetMask, caster, 0, MagicSpawnCuts);
}
