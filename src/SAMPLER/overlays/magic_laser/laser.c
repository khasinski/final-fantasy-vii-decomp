//! PSYQ=3.3 CC1=2.6.3

#include "common.h"
#include "magic/magic.h"
#include "magic/magic_private.h"
#include "battle/battle.h"

// Laser (レーザー).

#define LASER_LIFETIME 8
#define MUZZLE_BONE 19
#define MUZZLE_FRAME_COUNT 3

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR endPos; // of the beam
    s16 target;
    s16 caster;
    char pad[8];
} MagicLaserEffect;

extern MagicLaserEffect g_BattleEffectSlots[];

u_long g_MagicTexture[] = {
#include "magic_laser/g_MagicTexture.inc"
};
// the frames of both sprites lie behind the picture
SpriteRenderDesc g_MagicMuzzle = {&g_MagicTexture[24600], {128, 128, 128, 46}, 0, 0};
SpriteRenderDesc g_MagicHit = {&g_MagicTexture[24620], {128, 128, 128, 44}, 0, 0};

// A quad between the two projected ends, as wide as the depth makes it.
static void MagicDrawBeam(void) {
    DVECTOR start;
    DVECTOR end;
    VECTOR dir;
    s32 p;
    s32 flag;
    MagicLaserEffect* effect;
    POLY_FT4* prim;
    s32 otz;
    s32 screen;
    s32 v;

    effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    otz = RotTransPers(&effect->pos, (s32*)&start, &p, &flag);
    otz += RotTransPers(&effect->endPos, (s32*)&end, &p, &flag);
    otz /= 2;
    if (otz > 0) {
        prim = g_BattlePrim;
        g_BattlePrim = prim + 1;
        dir.vx = end.vx - start.vx;
        dir.vy = end.vy - start.vy;
        dir.vz = 0;
        VectorNormal(&dir, &dir);
        screen = ReadGeomScreen();
        dir.vx = (screen * dir.vx) / otz >> 6;
        dir.vy = (screen * dir.vy) / otz >> 6;
        prim->tag = 0x09000000;
        *(u32*)&prim->r0 = 0x2E808080; // POLY_FT4, semi-transparent
        prim->x0 = start.vx + dir.vy;
        prim->y0 = start.vy - dir.vx;
        prim->x1 = start.vx - dir.vy;
        prim->y1 = start.vy + dir.vx;
        prim->x2 = end.vx + dir.vy;
        prim->y2 = end.vy - dir.vx;
        prim->x3 = end.vx - dir.vy;
        prim->y3 = end.vy + dir.vx;
        prim->u1 = 0;
        prim->u0 = 0;
        prim->u3 = 255;
        prim->u2 = 255;
        v = effect->frame * 32;
        prim->v0 = prim->v2 = v;
        v = (effect->frame * 32) | 31;
        prim->tpage = 0x2E;
        prim->clut = MAGIC_CLUT(0);
        prim->v1 = prim->v3 = v;
        // Bug: this passes what the entry holds, not its address, so the beam follows the last prim of the entry.
        AddPrim(g_CurrentDb->ot[otz >> 2], prim);
    }
    if (g_BattlePaused == 0) {
        if (++effect->frame == LASER_LIFETIME) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

static void MagicDrawMuzzle(void) {
    MagicLaserEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];

    BattleSetBillboardMatrix(&effect->pos, 0x1000, -200);
    g_MagicMuzzle.frameIndex = effect->frame % MUZZLE_FRAME_COUNT;
    g_BattlePrim = BattleSpriteAnimAdd(&g_MagicMuzzle, g_CurrentDb->ot, 12, g_BattlePrim);
    if (g_BattlePaused == 0) {
        if (++effect->frame == LASER_LIFETIME) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

static void MagicDrawHit(void) {
    MagicLaserEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];

    BattleSetBillboardMatrix(&effect->pos, 0x1000, -200);
    g_MagicHit.frameIndex = effect->frame;
    g_BattlePrim = BattleSpriteAnimAdd(&g_MagicHit, g_CurrentDb->ot, 12, g_BattlePrim);
    if (g_BattlePaused == 0) {
        if (++effect->frame == LASER_LIFETIME) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

static void MagicUpdateLaser(void) {
    SVECTOR offset;
    MATRIX matrix;
    VECTOR muzzle;
    s32 flag;
    MagicLaserEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    MagicLaserEffect* child;

    if (g_BattlePaused == 0) {
        if (effect->frame == 3) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBeam)];
            offset.vy = 0;
            offset.vx = 0;
            offset.vz = -230;
            BattleComputeRelativeMatrix(&g_BattleWorldView.m,
                                        &g_BattleModels[effect->caster].bones[MUZZLE_BONE].m, &matrix);
            SetRotMatrix(&matrix);
            SetTransMatrix(&matrix);
            RotTrans(&offset, &muzzle, &flag);
            child->pos.vx = muzzle.vx;
            child->pos.vy = muzzle.vy;
            child->pos.vz = muzzle.vz;
            BattleGetPartPosition(effect->target, g_BattleModels[effect->target].boneIndices[0],
                                  &child->endPos);
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawMuzzle)];
            child->pos.vx = muzzle.vx;
            child->pos.vy = muzzle.vy;
            child->pos.vz = muzzle.vz;
            BattlePlaySoundCentered(SFX_03A);
        } else if (effect->frame == 7) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawHit)];
            BattleGetPartPosition(effect->target, g_BattleModels[effect->target].boneIndices[0], &child->pos);
            *BattleEventQueuePush(BATTLE_EVENT_TARGET_IMPACT) = effect->target;
            effect->startFrame = EFFECT_DONE;
        }
        effect->frame++;
    }
}

static void MagicAttachTarget(s32 target, s32 caster) {
    MagicLaserEffect* effect;

    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateLaser)];
    effect->target = target;
    effect->caster = caster;
}

void MAGIC_Laser(s32 targetMask, s32 caster) {
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    MagicAnimationRegister(targetMask, caster, 1, MagicAttachTarget);
}
