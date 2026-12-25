//! PSYQ=3.3 CC1=2.6.3 COMM=true
#include "battle/battle_menu.h"
#undef BOX

BattleModelSub g_BattleWorldView;
BattleSpriteDesc g_BattleSparkleSprite = {-16, -32, 0, 160, 31, 31, 128, 128, 128, 46, 58, EFFECT_CLUT(8)};
MATRIX g_BattleSparkleMatrix = {
    {
        {0},
        {0},
        {0, 0, FP12_ONE},
    },
    {0},
};
BattleSpriteDesc g_BattleDustSprite = {-16, -32, 0, 160, 31, 31, 128, 128, 128, 46, 58, EFFECT_CLUT(8)};
MATRIX g_BattleBillboardMatrix = {
    {
        {0},
    },
    {0},
};

void BattleGetPartPosition(s32 actor, s32 bone, SVECTOR* pos) {
    MATRIX inverse;

    pos->vx = g_BattleModels[actor].bones[bone].m.t[0] - g_BattleWorldView.m.t[0];
    pos->vy = g_BattleModels[actor].bones[bone].m.t[1] - g_BattleWorldView.m.t[1];
    pos->vz = g_BattleModels[actor].bones[bone].m.t[2] - g_BattleWorldView.m.t[2];
    TransposeMatrix(&g_BattleWorldView.m, &inverse);
    ApplyMatrixSV(&inverse, pos, pos);
}

// Position of a matrix that is already in view space.
void BattleGetMatrixPosition(MATRIX* m, SVECTOR* pos) {
    MATRIX inverse;

    pos->vx = m->t[0] - g_BattleWorldView.m.t[0];
    pos->vy = m->t[1] - g_BattleWorldView.m.t[1];
    pos->vz = m->t[2] - g_BattleWorldView.m.t[2];
    TransposeMatrix(&g_BattleWorldView.m, &inverse);
    ApplyMatrixSV(&inverse, pos, pos);
}

void BattleSparkleTick(void) {
    BattleSparkleSlot* slot;

    slot = &g_BattleDetachedSlots[g_BattleDetachedCursor].sparkle;
    g_BattleSparkleSprite.u = slot->frame * 32;
    g_BattleSparkleMatrix.m[0][0] = slot->scaleX;
    g_BattleSparkleMatrix.m[1][1] = slot->scaleY;
    BattleSetMatrixPosition(&slot->pos, -slot->scaleX >> 4, &g_BattleSparkleMatrix);
    SetRotMatrix(&g_BattleSparkleMatrix);
    SetTransMatrix(&g_BattleSparkleMatrix);
    g_BattlePrim = BattleEffectSpriteAdd(&g_BattleSparkleSprite, g_cDb->ot, 12, g_BattlePrim);
    if (g_BattlePaused == 0) {
        if (slot->frame++ >= 7) {
            slot->id = -1;
        }
    }
}

void BattleEffectSingleDustCloud(void) {
    MATRIX m = {{{0, 0, 0}, {0, 0, 0}, {0, 0, FP12_ONE}}, {0, 0, 0}};
    s32 flag;
    BattleSparkleSlot* slot;

    slot = &g_BattleDetachedSlots[g_BattleDetachedCursor].sparkle;
    g_BattleDustSprite.u = slot->frame * 32;
    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    RotTrans(&slot->pos, (VECTOR*)m.t, &flag);
    m.t[2] -= slot->scaleY >> 4;
    m.m[0][0] = slot->scaleX + ((slot->scaleX * slot->frame) >> 3);
    m.m[1][1] = slot->scaleY + ((slot->scaleY * slot->frame) >> 3);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    g_BattlePrim = BattleEffectSpriteAdd(&g_BattleDustSprite, g_cDb->ot, 12, g_BattlePrim);
    if (g_BattlePaused == 0) {
        if (slot->frame++ >= 7) {
            slot->id = -1;
        }
    }
}

// Dust at the actor's feet, left and right in turn. BUG: goes on while the battle is paused.
static void BattleEffectDustClouds(void) {
    BattleSparkleSlot* cloud;
    BattleSparkleSlot* slot;
    s32 actor;
    u16 bone;

    slot = &g_BattleDetachedSlots[g_BattleDetachedCursor].sparkle;
    actor = slot->id;
    bone = (&g_BattleModels[actor].boneIndices[11])[slot->frame & 1];
    // these two do nothing, but the code differs without them
    actor++;
    actor--;
    if (bone != 0xFF) {
        cloud = &g_BattleDetachedSlots[BattleDetachedRegister(BattleEffectSingleDustCloud)].sparkle;
        BattleGetPartPosition(actor, bone, &cloud->pos);
        cloud->pos.vy = 0;
        cloud->scaleX = slot->scaleX;
        cloud->scaleY = slot->scaleY;
    }
    slot->frame++;
    if (slot->frame == 4) {
        slot->id = -1;
    }
}

void BattleSpawnFootDust(s32 actor) {
    BattleSparkleSlot* slot;

    slot = &g_BattleDetachedSlots[BattleDetachedRegister(BattleEffectDustClouds)].sparkle;
    slot->id = actor;
    slot->scaleX = slot->scaleY = g_BattleModels[actor].scale;
}

void BattleSpawnDustCloud(SVECTOR* pos, s16 scaleX, s16 scaleY) {
    BattleSparkleSlot* slot = &g_BattleDetachedSlots[BattleDetachedRegister(BattleEffectSingleDustCloud)].sparkle;

    slot->pos.vx = pos->vx;
    slot->pos.vy = pos->vy;
    slot->pos.vz = pos->vz;
    slot->scaleX = scaleX;
    slot->scaleY = scaleY;
}

// unused
void BattleSpawnSparkleEffect(SVECTOR* pos, s16 scaleX, s16 scaleY) {
    BattleSparkleSlot* slot;

    slot = &g_BattleDetachedSlots[BattleDetachedRegister(BattleSparkleTick)].sparkle;
    slot->pos = *pos;
    slot->scaleX = scaleX;
    slot->scaleY = scaleY;
}

static void BattleComputeRelativeMatrix(MATRIX* view, MATRIX* m, MATRIX* out) {
    out->t[0] = m->t[0] - view->t[0];
    out->t[1] = m->t[1] - view->t[1];
    out->t[2] = m->t[2] - view->t[2];
    TransposeMatrix(view, out);
    ApplyMatrixLV(out, (VECTOR*)out->t, (VECTOR*)out->t);
    MulMatrix(out, m);
}

// The result is the address of the parameter, not the matrix; no caller uses it.
MATRIX* BattleSetMatrixPosition(SVECTOR* pos, s32 depthBias, MATRIX* m) {
    VECTOR normal;
    s32 flag;

    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    RotTrans(pos, (VECTOR*)m->t, &flag);
    VectorNormal((VECTOR*)m->t, &normal);
    m->t[0] = ((depthBias * normal.vx) >> 12) + m->t[0];
    m->t[1] = ((depthBias * normal.vy) >> 12) + m->t[1];
    m->t[2] = ((depthBias * normal.vz) >> 12) + m->t[2];
    return (MATRIX*)&m;
}

MATRIX* BattleSetBillboardMatrix(SVECTOR* pos, s32 scale, s32 depthBias) {
    VECTOR normal;
    s32 flag;

    g_BattleBillboardMatrix.m[0][0] = g_BattleBillboardMatrix.m[1][1] = g_BattleBillboardMatrix.m[2][2] = scale;
    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    RotTrans(pos, (VECTOR*)g_BattleBillboardMatrix.t, &flag);
    VectorNormal((VECTOR*)g_BattleBillboardMatrix.t, &normal);
    g_BattleBillboardMatrix.t[0] = ((depthBias * normal.vx) >> 12) + g_BattleBillboardMatrix.t[0];
    g_BattleBillboardMatrix.t[1] = ((depthBias * normal.vy) >> 12) + g_BattleBillboardMatrix.t[1];
    g_BattleBillboardMatrix.t[2] = ((depthBias * normal.vz) >> 12) + g_BattleBillboardMatrix.t[2];
    SetRotMatrix(&g_BattleBillboardMatrix);
    SetTransMatrix(&g_BattleBillboardMatrix);
    return &g_BattleBillboardMatrix;
}

static void BattleAddDrawModePrim(u_long* ot, u16 tpage) {
    DR_MODE* dr_mode;

    dr_mode = g_BattlePrim;
    SetDrawMode(dr_mode, 0, 1, tpage, NULL);
    AddPrim(ot, (void*)dr_mode);
    g_BattlePrim = dr_mode + 1;
}

// unused
void BattleMatrixFromDirection(SVECTOR* dir, MATRIX* m) {
    VECTOR side;
    VECTOR up = {0, -FP12_ONE, 0};
    VECTOR fwd;

    fwd.vx = dir->vx;
    fwd.vy = dir->vy;
    fwd.vz = dir->vz;
    VectorNormal(&fwd, &fwd);
    OuterProduct12(&up, &fwd, &side);
    VectorNormal(&side, &side);
    OuterProduct12(&fwd, &side, &up);
    VectorNormal(&up, &up);
    m->m[0][0] = side.vx;
    m->m[0][1] = side.vy;
    m->m[0][2] = side.vz;
    m->m[1][0] = up.vx;
    m->m[1][1] = up.vy;
    m->m[1][2] = up.vz;
    m->m[2][0] = fwd.vx;
    m->m[2][1] = fwd.vy;
    m->m[2][2] = fwd.vz;
}
