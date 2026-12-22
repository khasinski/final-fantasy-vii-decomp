//! PSYQ=3.3 CC1=2.6.3 COMM=true
#include "battle/battle_menu.h"
#undef BOX

s32 g_BattleShellCasingModel[33] = {
    32, 655360, 65512, -327671, 65512, -262153, 65512, 0, 24, 2097152, 0, 4, 1048576, 8, 806467566, 5419, 2837,
    1048600, 0, 818473983, 5419, 1161198, 524312, 16, 818473983, 2837, 5419, 24, 8, 818473983, 1161198, 2837, 0,
};
s32 g_BattleMuzzleFlashModel[] = {
#include "battle/BattleMuzzleFlashModel.inc"
};
SVECTOR g_BattleStreakVertex0 = {-1000, 0, -1000, 0};
SVECTOR g_BattleStreakVertex1 = {1000, 0, -1000, 0};
SVECTOR g_BattleStreakVertex2 = {-1000, 0, 1000, 0};
SVECTOR g_BattleStreakVertex3 = {1000, 0, 1000, 0};
MATRIX g_BattleStreakMatrix = {
    {
        {8192},
        {0, 8192},
        {0, 0, 8192},
    },
    {0},
};
SVECTOR g_BattleStreakRot = {0, 0, 0, 0};
MATRIX g_BattleMuzzleFlashMatrix = {
    {
        {4096},
        {0, 0, 4096},
        {0, -4096},
    },
    {0},
};

void BattleShellCasingTick(void) {
    MATRIX m;
    SVECTOR rot;
    BattleBounceParticle* p;

    rot.vz = 0;
    rot.vx = 0;
    p = &g_BattleDetachedSlots[g_BattleDetachedCursor].bounceParticle;
    rot.vy = p->facing;
    RotMatrixYXZ(&rot, &m);
    m.t[0] = p->pos.vx;
    m.t[1] = p->pos.vy;
    m.t[2] = p->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    g_BattlePrim = BattleModelAddPrims(g_BattleShellCasingModel, g_cDb->ot, 12, g_BattlePrim, 0, 0, 0, NULL, NULL);
    if (g_BattlePaused == 0) {
        p->pos.vx += p->velocity.vx;
        p->pos.vy += p->velocity.vy;
        p->pos.vz += p->velocity.vz;
        p->velocity.vy += 30;
        if (p->pos.vy >= 0) {
            p->velocity.vy = (-p->velocity.vy >> 2) - (rand() & 0x1F);
            p->pos.vy = -p->pos.vy >> 2;
            p->velocity.vx = (p->velocity.vx >> 2) + (rand() & 0x1F) - 16;
            p->velocity.vz = (p->velocity.vz >> 2) + (rand() & 0x1F) - 16;
            p->bounces++;
            if (p->bounces == 2) {
                p->bounces = -1;
            }
            BattleSpawnDustCloud(&p->pos, 0x200, 0x400);
        }
    }
}

void BattleStreakTick(void) {
    MATRIX m;
    long depth;
    long flag;
    POLY_FT4* quad;
    BattleStreakSlot* slot;
    s32 otz;

    slot = &g_BattleDetachedSlots[g_BattleDetachedCursor].streak;
    g_BattleStreakRot.vy = rand() & 0x3FF;
    RotMatrixYXZ(&g_BattleStreakRot, &g_BattleStreakMatrix);
    g_BattleStreakMatrix.t[0] = slot->pos.vx;
    g_BattleStreakMatrix.t[2] = slot->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &g_BattleStreakMatrix, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    quad = g_BattlePrim;
    otz = RotAverage4(&g_BattleStreakVertex0, &g_BattleStreakVertex1, &g_BattleStreakVertex2, &g_BattleStreakVertex3,
                      (long*)&quad->x0, (long*)&quad->x1, (long*)&quad->x2, (long*)&quad->x3, &depth, &flag);
    if (otz > 0) {
        quad->tag = 0x09000000;
        if (slot->dark == 0) {
            *(u32*)&quad->r0 = 0x2E808080;
        } else {
            *(u32*)&quad->r0 = 0x2E202020;
        }
        quad->clut = EFFECT_CLUT(3);
        quad->tpage = 0x3A;
        *(s16*)&quad->u0 = 0xC000;
        *(s16*)&quad->u1 = 0xC03F;
        *(s16*)&quad->u2 = 0xFF00;
        *(s16*)&quad->u3 = 0xFF3F;
        AddPrim(&g_cDb->ot[otz >> 2], quad);
        g_BattlePrim = quad + 1;
    }
    slot->dark = -1;
}

void BattleSpawnStreakEffect(SVECTOR* pos) {
    BattleStreakSlot* slot;

    slot = &g_BattleDetachedSlots[BattleDetachedRegister(BattleStreakTick)].streak;
    slot->pos = *pos;
    slot->dark = 1;
}

void BattleSubModelFlashTick(void) {
    MATRIX m;
    BattleSpriteEffectSlot* slot;
    BattleStreakSlot* streak;

    slot = &g_BattleDetachedSlots[g_BattleDetachedCursor].spriteEffect;
    if (g_BattlePaused == 0 && slot->elapsed != 0) {
        slot->id = -1;
        return;
    }
    g_BattleMuzzleFlashMatrix.t[2] = -slot->depth;
    CompMatrix(slot->matrix, &g_BattleMuzzleFlashMatrix, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    g_BattlePrim =
        BattleModelAddPrims(g_BattleMuzzleFlashModel, g_cDb->ot, 12, g_BattlePrim, MODEL_SEMI_TRANS, 0, 0, NULL, NULL);
    if (g_BattlePaused == 0) {
        streak = &g_BattleDetachedSlots[BattleDetachedRegister(BattleStreakTick)].streak;
        streak->pos.vx = m.t[0] - g_BattleWorldView.m.t[0];
        streak->pos.vy = m.t[1] - g_BattleWorldView.m.t[1];
        streak->pos.vz = m.t[2] - g_BattleWorldView.m.t[2];
        TransposeMatrix(&g_BattleWorldView.m, &m);
        ApplyMatrixSV(&m, &streak->pos, &streak->pos);
        streak->dark = 0;
        slot->elapsed++;
    }
}

// Fires a gun: every other frame a muzzle flash and a shell casing, for `count` frames.
void BattleSpriteEffectTick(void) {
    MATRIX facing;
    SVECTOR velocity;
    BattleSpriteEffectSlot* slot;
    BattleSpriteEffectSlot* child;
    BattleBounceParticle* particle;
    SVECTOR* pos;
    s32 elapsed;

    slot = &g_BattleDetachedSlots[g_BattleDetachedCursor].spriteEffect;
    if (g_BattlePaused == 0) {
        elapsed = slot->elapsed;
        if (elapsed >= slot->delay) {
            elapsed -= slot->delay;
            if (elapsed < slot->count) {
                if (!(elapsed & 1)) {
                    child = &g_BattleDetachedSlots[BattleDetachedRegister(BattleSubModelFlashTick)].spriteEffect;
                    child->actor = slot->actor;
                    child->target = slot->target;
                    child->matrix = slot->matrix;
                    child->depth = slot->depth;
                    child = &g_BattleDetachedSlots[BattleDetachedRegister(BattleShellCasingTick)].spriteEffect;
                    particle = (BattleBounceParticle*)child;
                    pos = &particle->pos;
                    BattleGetMatrixPosition(slot->matrix, pos);
                    velocity.vx = -60 - (rand() & 0xF);
                    velocity.vy = (rand() & 0x1F) - 150;
                    velocity.vz = (rand() & 0xF) + 20;
                    RotMatrixYXZ(&g_BattleModels[slot->actor].rootRot, &facing);
                    ApplyMatrixSV(&facing, &velocity, &particle->velocity);
                    particle->actor = slot->actor;
                    particle->bounces = 0;
                    particle->facing = g_BattleModels[slot->actor].rootRot.vy;
                    BattleSpawnDustCloud(pos, 0x400, 0x800);
                }
            } else {
                slot->id = -1;
            }
        }
        slot->elapsed++;
    }
}

void BattleDelayedImpactTick(void) {
    BattleDelayedImpactSlot* slot = &g_BattleEffectSlots[g_BattleEffectCursor].delayedImpact;

    if (slot->frame == slot->delay) {
        *BattleEventQueuePush(BATTLE_EVENT_TARGET_IMPACT) = g_BattleCameraFocusSlot;
        slot->delay = -1;
    }
    if (!g_BattlePaused) {
        slot->frame++;
    }
}

void BattleSpawnDelayedImpact(target, delay)
s16 target;
s16 delay;
{
    BattleDelayedImpactSlot* slot;

    slot = &g_BattleEffectSlots[BattleEffectRegister(BattleDelayedImpactTick)].delayedImpact;
    slot->delay = delay;
    slot->target = target;
}

void BattleSpawnSpriteEffect(s32 target, s32 actor, BattleModelSub* bone, s16 depth, s32 delay, s32 count) {
    BattleSpriteEffectSlot* slot = &g_BattleDetachedSlots[BattleDetachedRegister(BattleSpriteEffectTick)].spriteEffect;

    slot->target = target;
    slot->actor = actor;
    slot->matrix = bone;
    slot->depth = depth;
    slot->delay = delay;
    slot->count = count;
}

void BattleSpawnSpriteEffectAtSubModel(s32 target, s32 actor, s32 delay, s32 count) {
    BattleSpawnSpriteEffect(target, actor, &g_BattleModels[actor].boneTransforms[g_BattleModels[actor].boneIndices[6]],
                            g_BattleModels[actor].muzzleDepths[0], delay, count);
    BattleSpawnDelayedImpact(target, delay);
}

void BattleSpawnSpriteEffectAtSubModel2(s32 target, s32 actor, s32 delay, s32 count) {
    BattleSpawnSpriteEffect(target, actor, &g_BattleModels[actor].boneTransforms[g_BattleModels[actor].boneIndices[7]],
                            g_BattleModels[actor].muzzleDepths[1], delay, count);
    BattleSpawnDelayedImpact(target, delay);
}

void BattleSpawnSpriteEffectAtBothSubModels(s32 target, s32 actor, s32 delay, s32 count) {
    BattleSpawnSpriteEffect(target, actor, &g_BattleModels[actor].boneTransforms[g_BattleModels[actor].boneIndices[6]],
                            g_BattleModels[actor].muzzleDepths[0], delay, count);
    BattleSpawnSpriteEffect(target, actor, &g_BattleModels[actor].boneTransforms[g_BattleModels[actor].boneIndices[7]],
                            g_BattleModels[actor].muzzleDepths[1], delay, count);
    BattleSpawnDelayedImpact(target, delay);
}

void BattleSpawnSpriteEffectAtWeapon(s32 target, s32 actor) {
    BattleSpawnSpriteEffect(target, actor, g_BattleWeaponModels[actor].bones, 200, 8, 8);
    BattleSpawnDelayedImpact(target, 8);
}
