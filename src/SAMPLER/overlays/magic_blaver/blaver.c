//! PSYQ=3.3 CC1=2.6.3

#include "common.h"
#include "magic/magic.h"
#include "magic/magic_private.h"
#include "battle/battle.h"

// Braver (ブレイバー / Blaver).

#define HIT_FRAME 41 // of BlaverAnimationUpdate
#define TRAIL_LENGTH 16
#define TRAIL_LIFETIME 20

typedef struct {
    s16 StartFrame;
    s16 AnimationFrame; // the sprites count in 1/256 frames
    s16 TargetIndex;
    s16 CasterIndex;
    SVECTOR Pos;
    s16 DepthBias;
    char pad[0xE];
} BlaverData;

// The two ends of the blade on one frame.
typedef struct {
    SVECTOR hilt;
    SVECTOR tip;
} BlaverTrailEdge;

extern BlaverData g_BattleEffectSlots[];

s32 blaver_trail_index = 0;
s32 blaver_unused_index = 0;
u_long blaver_texture[] = {
#include "magic_blaver/blaver_texture.inc"
};
u_long blaver_flash_frames[50] = {
    8227, 8, 0x10000, 256, 0xFFF0FFF0, 0, 0x7848002D, 0x200020, 0x10000, 256, 0xFFF0FFF0, 32, 0x7848002D, 0x200020,
    0x10000, 256, 0xFFF0FFF0, 64, 0x7848002D, 0x200020, 0x10000, 256, 0xFFF0FFF0, 96, 0x7848002D, 0x200020, 0x10000,
    256, 0xFFF0FFF0, 0x200000, 0x7848002D, 0x200020, 0x10000, 256, 0xFFF0FFF0, 0x200020, 0x7848002D, 0x200020,
    0x10000, 256, 0xFFF0FFF0, 0x200040, 0x7848002D, 0x200020, 0x10000, 256, 0xFFF0FFF0, 0x200060, 0x7848002D,
    0x200020,
};
u_long blaver_impact_frames[44] = {
    8227, 7, 0x10000, 256, 0xFFE0FFE0, 0, 0x7808002C, 0x400040, 0x10000, 256, 0xFFE0FFE0, 64, 0x7808002C, 0x400040,
    0x10000, 256, 0xFFE0FFE0, 0x400000, 0x7808002C, 0x400040, 0x10000, 256, 0xFFE0FFE0, 0x400040, 0x7808002C,
    0x400040, 0x10000, 256, 0xFFE0FFE0, 128, 0x7808002C, 0x400040, 0x10000, 256, 0xFFE0FFE0, 192, 0x7808002C,
    0x40003F, 0x10000, 256, 0xFFE0FFE0, 0x400080, 0x7808002C, 0x400040,
};
SVECTOR blaver_flash_offset = {0, 0, -400, 0};
MATRIX blaver_flash_matrix = {
    {
        {16384},
        {0, 16384},
        {0, 0, 16384},
    },
    {0},
};
SVECTOR blaver_unused_offset = {0, 0, 0, 0};
SVECTOR blaver_tip_offset = {0, 0, -800, 0};
SVECTOR blaver_unused_offsets[2] = {
    {0, -500, 0, 0},
    {0, -500, -800, 0},
};
BlaverTrailEdge blaver_trail[TRAIL_LENGTH];

// A flash on the raised blade.
static void BlaverRenderFlash(void) {
    SpriteRenderDesc desc = {(SpriteAnim*)blaver_flash_frames, {0x80, 0x80, 0x80, 0x2E}, 0, 0};
    s32 flag;
    BlaverData* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 frame = effect->AnimationFrame >> 8;

    desc.frameIndex = frame;
    if (frame >= FRAME_COUNT(blaver_flash_frames)) {
        effect->StartFrame = EFFECT_DONE;
        return;
    }
    SetRotMatrix(&g_BattleWeaponModels[effect->CasterIndex].bones[0].m);
    SetTransMatrix(&g_BattleWeaponModels[effect->CasterIndex].bones[0].m);
    RotTrans(&blaver_flash_offset, (VECTOR*)blaver_flash_matrix.t, &flag);
    SetRotMatrix(&blaver_flash_matrix);
    SetTransMatrix(&blaver_flash_matrix);
    g_BattlePrim = BattleSpriteAnimAdd(&desc, g_cDb->ot, 12, g_BattlePrim);
    if (g_BattlePaused == 0) {
        effect->AnimationFrame += 0x100;
    }
}

// The trail of the blade: a quad between this frame's edge and the last one's.
static void BlaverRenderTrail(void) {
    MATRIX matrix;
    VECTOR tip;
    s32 flag;
    long p;
    BlaverData* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    POLY_FT4* prim;
    s32 cur;
    s32 prev;
    s32 otz;

    BattleComputeRelativeMatrix(&g_BattleWorldView.m, &g_BattleWeaponModels[effect->CasterIndex].bones[0].m, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    blaver_trail[blaver_trail_index].hilt.vx = matrix.t[0];
    blaver_trail[blaver_trail_index].hilt.vy = matrix.t[1];
    blaver_trail[blaver_trail_index].hilt.vz = matrix.t[2];
    RotTrans(&blaver_tip_offset, &tip, &flag);
    blaver_trail[blaver_trail_index].tip.vx = tip.vx;
    blaver_trail[blaver_trail_index].tip.vy = tip.vy;
    blaver_trail[blaver_trail_index].tip.vz = tip.vz;
    if (effect->AnimationFrame < TRAIL_LIFETIME) {
        if (effect->AnimationFrame > 0) {
            cur = blaver_trail_index & (TRAIL_LENGTH - 1);
            prev = (blaver_trail_index - 1) & (TRAIL_LENGTH - 1);
            prim = g_BattlePrim;
            SetRotMatrix(&g_BattleWorldView.m);
            SetTransMatrix(&g_BattleWorldView.m);
            otz = RotAverage4(&blaver_trail[cur].hilt, &blaver_trail[cur].tip, &blaver_trail[prev].hilt,
                              &blaver_trail[prev].tip, (long*)&prim->x0, (long*)&prim->x1, (long*)&prim->x2,
                              (long*)&prim->x3, &p, (long*)&flag);
            if (!(flag & 0x60000)) { // no depth or divide overflow
                prim->tag = 0x09000000;
                *(u16*)&prim->u0 = 0x5080; // (128, 80)
                *(u16*)&prim->u1 = 0x50C0;
                *(u16*)&prim->u2 = 0x0080;
                *(u16*)&prim->u3 = 0x00C0;
                prim->clut = getClut(128, 482);
                *(u32*)&prim->r0 = 0x2E808080; // POLY_FT4, semi-transparent
                prim->tpage = 0x2D; // 4 bit texture at (832, 0), additive
                AddPrim(&g_cDb->ot[otz >> 2], prim);
                g_BattlePrim = prim + 1;
            }
        }
    } else {
        effect->StartFrame = EFFECT_DONE;
    }
    if (g_BattlePaused == 0) {
        blaver_trail_index = (blaver_trail_index + 1) & (TRAIL_LENGTH - 1);
        effect->AnimationFrame++;
    }
}

static void BlaverRenderImpact(void) {
    SpriteRenderDesc desc = {(SpriteAnim*)blaver_impact_frames, {0x80, 0x80, 0x80, 0x2E}, 0, 0};
    BlaverData* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 frame = effect->AnimationFrame >> 8;

    if (frame < FRAME_COUNT(blaver_impact_frames)) {
        desc.frameIndex = frame;
    } else {
        effect->StartFrame = EFFECT_DONE;
        return;
    }
    BattleSetBillboardMatrix(&effect->Pos, 0x1000, effect->DepthBias);
    g_BattlePrim = BattleSpriteAnimAdd(&desc, g_cDb->ot, 12, g_BattlePrim);
    if (g_BattlePaused == 0) {
        effect->AnimationFrame += 0x100;
    }
}

static void BlaverAnimationUpdate(void) {
    BlaverData* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    BlaverData* child;

    if (g_BattlePaused == 0) {
        if (effect->AnimationFrame == 25) {
            child = &g_BattleEffectSlots[BattleEffectRegister(BlaverRenderFlash)];
            child->CasterIndex = effect->CasterIndex;
        }
        if (effect->AnimationFrame == 32) {
            child = &g_BattleEffectSlots[BattleEffectRegister(BlaverRenderTrail)];
            child->CasterIndex = effect->CasterIndex;
        }
        if (effect->AnimationFrame == HIT_FRAME) {
            child = &g_BattleEffectSlots[BattleEffectRegister(BlaverRenderImpact)];
            BattleGetPartPosition(effect->TargetIndex, g_BattleModels[effect->TargetIndex].boneIndices[0], &child->Pos);
            child->DepthBias = -g_BattleModels[effect->TargetIndex].collisionRadius;
            BattlePlaySoundCentered(SFX_SWORD_CRIT);
            *BattleEventQueuePush(BATTLE_EVENT_TARGET_IMPACT) = effect->TargetIndex;
            BattleFixedPointRampInit(1);
        }
        if (effect->AnimationFrame == HIT_FRAME + 1) {
            BattleFixedPointRampReconfigure(1);
        }
        if (effect->AnimationFrame == HIT_FRAME + 1) {
            effect->StartFrame = EFFECT_DONE;
        }
        effect->AnimationFrame++;
    }
}

static void BlaverAttachToTarget(s32 target, s32 caster) {
    BlaverData* effect;

    effect = &g_BattleEffectSlots[BattleEffectRegister(BlaverAnimationUpdate)];
    effect->TargetIndex = target;
    effect->CasterIndex = caster;
}

void MAGIC_Blaver(s32 targetMask, s32 caster) {
    BattleSetLoadTimToVram(blaver_texture, 0, 0, 0);
    MagicAnimationRegister(targetMask, caster, 0, BlaverAttachToTarget);
}
