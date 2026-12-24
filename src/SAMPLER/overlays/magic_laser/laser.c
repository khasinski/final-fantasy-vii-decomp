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
    s16 StartFrame;
    s16 AnimationFrame;
    SVECTOR Pos;
    SVECTOR EndPos; // of the beam
    s16 TargetIndex;
    s16 CasterIndex;
    char pad[8];
} LaserData;

extern LaserData g_BattleEffectSlots[];

u_long laser_texture[] = {
#include "magic_laser/laser_texture.inc"
};
// the frames of both sprites lie behind the picture
SpriteRenderDesc laser_muzzle_desc = {&laser_texture[24600], {128, 128, 128, 46}, 0, 0};
SpriteRenderDesc laser_impact_desc = {&laser_texture[24620], {128, 128, 128, 44}, 0, 0};

// A quad between the two projected ends, as wide as the depth makes it.
static void LaserRenderBeam(void) {
    DVECTOR start;
    DVECTOR end;
    VECTOR dir;
    s32 p;
    s32 flag;
    LaserData* effect;
    POLY_FT4* prim;
    s32 otz;
    s32 screen;
    s32 v;

    effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    otz = RotTransPers(&effect->Pos, (s32*)&start, &p, &flag);
    otz += RotTransPers(&effect->EndPos, (s32*)&end, &p, &flag);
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
        v = effect->AnimationFrame * 32;
        prim->v0 = prim->v2 = v;
        v = (effect->AnimationFrame * 32) | 31;
        prim->tpage = 0x2E;
        prim->clut = MAGIC_CLUT(0);
        prim->v1 = prim->v3 = v;
        // Bug: this passes what the entry holds, not its address, so the beam follows the last prim of the entry.
        AddPrim(g_cDb->ot[otz >> 2], prim);
    }
    if (g_BattlePaused == 0) {
        if (++effect->AnimationFrame == LASER_LIFETIME) {
            effect->StartFrame = EFFECT_DONE;
        }
    }
}

static void LaserRenderMuzzle(void) {
    LaserData* effect = &g_BattleEffectSlots[g_BattleEffectCursor];

    BattleSetBillboardMatrix(&effect->Pos, 0x1000, -200);
    laser_muzzle_desc.frameIndex = effect->AnimationFrame % MUZZLE_FRAME_COUNT;
    g_BattlePrim = BattleSpriteAnimAdd(&laser_muzzle_desc, g_cDb->ot, 12, g_BattlePrim);
    if (g_BattlePaused == 0) {
        if (++effect->AnimationFrame == LASER_LIFETIME) {
            effect->StartFrame = EFFECT_DONE;
        }
    }
}

static void LaserRenderImpact(void) {
    LaserData* effect = &g_BattleEffectSlots[g_BattleEffectCursor];

    BattleSetBillboardMatrix(&effect->Pos, 0x1000, -200);
    laser_impact_desc.frameIndex = effect->AnimationFrame;
    g_BattlePrim = BattleSpriteAnimAdd(&laser_impact_desc, g_cDb->ot, 12, g_BattlePrim);
    if (g_BattlePaused == 0) {
        if (++effect->AnimationFrame == LASER_LIFETIME) {
            effect->StartFrame = EFFECT_DONE;
        }
    }
}

static void LaserAnimationUpdate(void) {
    SVECTOR offset;
    MATRIX matrix;
    VECTOR muzzle;
    s32 flag;
    LaserData* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    LaserData* child;

    if (g_BattlePaused == 0) {
        if (effect->AnimationFrame == 3) {
            child = &g_BattleEffectSlots[BattleEffectRegister(LaserRenderBeam)];
            offset.vy = 0;
            offset.vx = 0;
            offset.vz = -230;
            BattleComputeRelativeMatrix(&g_BattleWorldView.m,
                                        &g_BattleModels[effect->CasterIndex].boneTransforms[MUZZLE_BONE].m, &matrix);
            SetRotMatrix(&matrix);
            SetTransMatrix(&matrix);
            RotTrans(&offset, &muzzle, &flag);
            child->Pos.vx = muzzle.vx;
            child->Pos.vy = muzzle.vy;
            child->Pos.vz = muzzle.vz;
            BattleGetPartPosition(effect->TargetIndex, g_BattleModels[effect->TargetIndex].boneIndices[0],
                                  &child->EndPos);
            child = &g_BattleEffectSlots[BattleEffectRegister(LaserRenderMuzzle)];
            child->Pos.vx = muzzle.vx;
            child->Pos.vy = muzzle.vy;
            child->Pos.vz = muzzle.vz;
            BattlePlaySoundCentered(SFX_03A);
        } else if (effect->AnimationFrame == 7) {
            child = &g_BattleEffectSlots[BattleEffectRegister(LaserRenderImpact)];
            BattleGetPartPosition(effect->TargetIndex, g_BattleModels[effect->TargetIndex].boneIndices[0], &child->Pos);
            *BattleEventQueuePush(BATTLE_EVENT_TARGET_IMPACT) = effect->TargetIndex;
            effect->StartFrame = EFFECT_DONE;
        }
        effect->AnimationFrame++;
    }
}

static void LaserAttachToTarget(s32 target, s32 caster) {
    LaserData* effect;

    effect = &g_BattleEffectSlots[BattleEffectRegister(LaserAnimationUpdate)];
    effect->TargetIndex = target;
    effect->CasterIndex = caster;
}

void MAGIC_Laser(s32 targetMask, s32 caster) {
    BattleSetLoadTimToVram(laser_texture, 0, 0, 0);
    MagicAnimationRegister(targetMask, caster, 1, LaserAttachToTarget);
}
