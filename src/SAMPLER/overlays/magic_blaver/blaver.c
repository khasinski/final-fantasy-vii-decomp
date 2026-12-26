//! PSYQ=3.3 CC1=2.6.3

#include "common.h"
#include "magic/magic.h"
#include "magic/magic_private.h"
#include "battle/battle.h"

// Braver (ブレイバー / Blaver).

#define HIT_FRAME 41 // of MagicUpdatePair
#define TRAIL_LENGTH 16
#define TRAIL_LIFETIME 20

typedef struct {
    s16 startFrame;
    s16 frame; // the sprites count in 1/256 frames
    s16 target;
    s16 caster;
    SVECTOR pos;
    s16 depthBias;
    char pad[0xE];
} MagicBraverEffect;

// The two ends of the blade on one frame.
typedef struct {
    SVECTOR hilt;
    SVECTOR tip;
} MagicBladeEdge;

extern MagicBraverEffect g_BattleEffectSlots[];

s32 g_MagicTrailIndex = 0;
s32 g_MagicUnusedIndex = 0;
u_long g_MagicTexture[] = {
#include "magic_blaver/g_MagicTexture.inc"
};
u_long g_MagicFlashFrames[50] = {
    8227, 8, 0x10000, 256, 0xFFF0FFF0, 0, 0x7848002D, 0x200020, 0x10000, 256, 0xFFF0FFF0, 32, 0x7848002D, 0x200020,
    0x10000, 256, 0xFFF0FFF0, 64, 0x7848002D, 0x200020, 0x10000, 256, 0xFFF0FFF0, 96, 0x7848002D, 0x200020, 0x10000,
    256, 0xFFF0FFF0, 0x200000, 0x7848002D, 0x200020, 0x10000, 256, 0xFFF0FFF0, 0x200020, 0x7848002D, 0x200020,
    0x10000, 256, 0xFFF0FFF0, 0x200040, 0x7848002D, 0x200020, 0x10000, 256, 0xFFF0FFF0, 0x200060, 0x7848002D,
    0x200020,
};
u_long g_MagicHitFrames[44] = {
    8227, 7, 0x10000, 256, 0xFFE0FFE0, 0, 0x7808002C, 0x400040, 0x10000, 256, 0xFFE0FFE0, 64, 0x7808002C, 0x400040,
    0x10000, 256, 0xFFE0FFE0, 0x400000, 0x7808002C, 0x400040, 0x10000, 256, 0xFFE0FFE0, 0x400040, 0x7808002C,
    0x400040, 0x10000, 256, 0xFFE0FFE0, 128, 0x7808002C, 0x400040, 0x10000, 256, 0xFFE0FFE0, 192, 0x7808002C,
    0x40003F, 0x10000, 256, 0xFFE0FFE0, 0x400080, 0x7808002C, 0x400040,
};
SVECTOR g_MagicFlashOffset = {0, 0, -400, 0};
MATRIX g_MagicFlashMatrix = {
    {
        {16384},
        {0, 16384},
        {0, 0, 16384},
    },
    {0},
};
SVECTOR g_MagicUnusedOffset1 = {0, 0, 0, 0};
SVECTOR g_MagicTipOffset = {0, 0, -800, 0};
SVECTOR g_MagicUnusedOffsets[2] = {
    {0, -500, 0, 0},
    {0, -500, -800, 0},
};
MagicBladeEdge g_MagicTrail[TRAIL_LENGTH];

// A flash on the raised blade.
static void MagicDrawFlash(void) {
    SpriteRenderDesc desc = {(SpriteAnim*)g_MagicFlashFrames, {0x80, 0x80, 0x80, 0x2E}, 0, 0};
    s32 flag;
    MagicBraverEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 frame = effect->frame >> 8;

    desc.frameIndex = frame;
    if (frame >= FRAME_COUNT(g_MagicFlashFrames)) {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    SetRotMatrix(&g_BattleWeaponModels[effect->caster].bones[0].m);
    SetTransMatrix(&g_BattleWeaponModels[effect->caster].bones[0].m);
    RotTrans(&g_MagicFlashOffset, (VECTOR*)g_MagicFlashMatrix.t, &flag);
    SetRotMatrix(&g_MagicFlashMatrix);
    SetTransMatrix(&g_MagicFlashMatrix);
    g_BattlePrim = BattleSpriteAnimAdd(&desc, g_CurrentDb->ot, 12, g_BattlePrim);
    if (g_BattlePaused == 0) {
        effect->frame += 0x100;
    }
}

// The trail of the blade: a quad between this frame's edge and the last one's.
static void MagicDrawTrail(void) {
    MATRIX matrix;
    VECTOR tip;
    s32 flag;
    long p;
    MagicBraverEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    POLY_FT4* prim;
    s32 cur;
    s32 prev;
    s32 otz;

    BattleComputeRelativeMatrix(&g_BattleWorldView.m, &g_BattleWeaponModels[effect->caster].bones[0].m, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    g_MagicTrail[g_MagicTrailIndex].hilt.vx = matrix.t[0];
    g_MagicTrail[g_MagicTrailIndex].hilt.vy = matrix.t[1];
    g_MagicTrail[g_MagicTrailIndex].hilt.vz = matrix.t[2];
    RotTrans(&g_MagicTipOffset, &tip, &flag);
    g_MagicTrail[g_MagicTrailIndex].tip.vx = tip.vx;
    g_MagicTrail[g_MagicTrailIndex].tip.vy = tip.vy;
    g_MagicTrail[g_MagicTrailIndex].tip.vz = tip.vz;
    if (effect->frame < TRAIL_LIFETIME) {
        if (effect->frame > 0) {
            cur = g_MagicTrailIndex & (TRAIL_LENGTH - 1);
            prev = (g_MagicTrailIndex - 1) & (TRAIL_LENGTH - 1);
            prim = g_BattlePrim;
            SetRotMatrix(&g_BattleWorldView.m);
            SetTransMatrix(&g_BattleWorldView.m);
            otz = RotAverage4(&g_MagicTrail[cur].hilt, &g_MagicTrail[cur].tip, &g_MagicTrail[prev].hilt,
                              &g_MagicTrail[prev].tip, (long*)&prim->x0, (long*)&prim->x1, (long*)&prim->x2,
                              (long*)&prim->x3, &p, (long*)&flag);
            if (!(flag & 0x60000)) { // no depth or divide overflow
                prim->tag = 0x09000000;
                *(u16*)&prim->u0 = 0x5080; // (128, 80)
                *(u16*)&prim->u1 = 0x50C0;
                *(u16*)&prim->u2 = 0x0080;
                *(u16*)&prim->u3 = 0x00C0;
                prim->clut = getClut(128, 482);
                *(u32*)&prim->r0 = 0x2E808080; // POLY_FT4, semi-transparent
                prim->tpage = 0x2D;            // 4 bit texture at (832, 0), additive
                AddPrim(&g_CurrentDb->ot[otz >> 2], prim);
                g_BattlePrim = prim + 1;
            }
        }
    } else {
        effect->startFrame = EFFECT_DONE;
    }
    if (g_BattlePaused == 0) {
        g_MagicTrailIndex = (g_MagicTrailIndex + 1) & (TRAIL_LENGTH - 1);
        effect->frame++;
    }
}

static void MagicDrawHit(void) {
    SpriteRenderDesc desc = {(SpriteAnim*)g_MagicHitFrames, {0x80, 0x80, 0x80, 0x2E}, 0, 0};
    MagicBraverEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 frame = effect->frame >> 8;

    if (frame < FRAME_COUNT(g_MagicHitFrames)) {
        desc.frameIndex = frame;
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    BattleSetBillboardMatrix(&effect->pos, 0x1000, effect->depthBias);
    g_BattlePrim = BattleSpriteAnimAdd(&desc, g_CurrentDb->ot, 12, g_BattlePrim);
    if (g_BattlePaused == 0) {
        effect->frame += 0x100;
    }
}

static void MagicUpdatePair(void) {
    MagicBraverEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    MagicBraverEffect* child;

    if (g_BattlePaused == 0) {
        if (effect->frame == 25) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawFlash)];
            child->caster = effect->caster;
        }
        if (effect->frame == 32) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawTrail)];
            child->caster = effect->caster;
        }
        if (effect->frame == HIT_FRAME) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawHit)];
            BattleGetPartPosition(effect->target, g_BattleModels[effect->target].boneIndices[0], &child->pos);
            child->depthBias = -g_BattleModels[effect->target].collisionRadius;
            BattlePlaySoundCentered(SFX_SWORD_CRIT);
            *BattleEventQueuePush(BATTLE_EVENT_TARGET_IMPACT) = effect->target;
            BattleScreenFlashIn(1);
        }
        if (effect->frame == HIT_FRAME + 1) {
            BattleScreenFlashOut(1);
        }
        if (effect->frame == HIT_FRAME + 1) {
            effect->startFrame = EFFECT_DONE;
        }
        effect->frame++;
    }
}

static void MagicAttachTarget(s32 target, s32 caster) {
    MagicBraverEffect* effect;

    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdatePair)];
    effect->target = target;
    effect->caster = caster;
}

void MAGIC_Blaver(s32 targetMask, s32 caster) {
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    MagicAnimationRegister(targetMask, caster, 0, MagicAttachTarget);
}
