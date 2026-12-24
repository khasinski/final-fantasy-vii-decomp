//! PSYQ=3.3 CC1=2.6.3
#include "tupon.h"
#include "effect_prims.h"
#include "effect_data.h"

#define MAX_HOLES 250
#define HOLE_CORNERS 6

typedef struct {
    s32 xy;
    u16 uv;
    u16 attribute; // CLUT, then texture page
} GrainCorner;

typedef struct {
    u32 tag;
    u32 color;
    GrainCorner corners[4];
} GrainPrim; // POLY_FT4 in words

typedef struct {
    s32 depth;
    s32 interp;
    s32 flags;
} TuponGrainWork;

typedef struct {
    s32 interp;
    s32 flags;
} TuponHoleWork;

extern TuponEffect g_BattleEffectSlots[];
extern ModelWork* g_MagicFallWork;
extern TuponHoleWork* g_MagicHoleWork;
extern TuponGrainWork* g_MagicGrainWork;
extern s32 g_MagicHoleCount;
extern SVECTOR g_MagicHoles[MAX_HOLES][HOLE_CORNERS];

// Smoke where something hits the sky. Both variants are declared with a result that they never set: with void the
// compiler would fill the delay slot of the last branch.
s32 MagicDrawSubSmokeA(MagicParticle* effect) {
    MagicSetSpriteMatrix(&effect->pos, effect->scale, -1000);
    g_MagicSmokeDescA.frameIndex = effect->frame;
    g_BattlePrim = BattleSpriteAnimAdd(&g_MagicSmokeDescA, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->frame++;
        if (effect->frame >= (u8)g_MagicSmokeAnim.frameCount) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

s32 MagicDrawSubSmokeB(MagicParticle* effect) {
    BattleSetBillboardMatrix(&effect->pos, effect->scale, -1000);
    g_MagicSmokeDescB.frameIndex = effect->frame;
    g_BattlePrim = BattleSpriteAnimAdd(&g_MagicSmokeDescB, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->frame++;
        if (effect->frame >= (u8)g_MagicSmokeAnim.frameCount) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// A piece of the ground that falls into the sky and bounces there once.
void MagicUpdateFallingGround(MagicParticle* effect) {
    MagicParticle* smoke;

    g_MagicFallWork->rotation.vx = effect->rotX << 4;
    g_MagicFallWork->rotation.vy = effect->rotY << 4;
    g_MagicFallWork->rotation.vz = effect->rotZ << 4;
    RotMatrixYXZ(&g_MagicFallWork->rotation, &g_MagicFallWork->matrix);
    g_MagicFallWork->matrix.t[0] = effect->pos.vx;
    g_MagicFallWork->matrix.t[1] = effect->pos.vy;
    g_MagicFallWork->matrix.t[2] = effect->pos.vz;
    g_MagicFallWork->scale.vx = g_MagicFallWork->scale.vy = g_MagicFallWork->scale.vz = effect->scale;
    ScaleMatrix(&g_MagicFallWork->matrix, &g_MagicFallWork->scale);
    CompMatrix(&g_MagicView, &g_MagicFallWork->matrix, &g_MagicFallWork->matrix);
    MagicDrawDebrisModel(&g_MagicFallWork->matrix, effect->startFrame, effect->uvOffset);
    if (!g_BattlePaused) {
        effect->pos.vy += effect->velocity.vy;
        if (effect->pos.vy <= SKY_HEIGHT) {
            smoke = MagicAddParticle((MagicParticleTask)MagicDrawSubSmokeA);
            if (smoke != NULL) {
                smoke->pos.vx = effect->pos.vx;
                smoke->pos.vy = SKY_HEIGHT;
                smoke->pos.vz = effect->pos.vz;
                smoke->scale = rand() % 0x5000 + 0x3000;
            }
            effect->frame++;
            if (effect->frame == 1) {
                effect->pos.vy = SKY_HEIGHT;
                effect->velocity.vy = rand() % 200 + 100;
            } else {
                effect->startFrame = EFFECT_DONE;
            }
        } else {
            effect->velocity.vy = ((effect->velocity.vy * 31) >> 5) - 50;
            effect->rotX += 1;
            effect->rotY += 8;
            effect->rotZ += 16;
        }
    }
}

// The black holes that the pieces leave in the ground, two quads for every hexagon.
void MagicDrawHoles(void) {
    TuponEffect* effect = CURRENT_EFFECT;
    POLY_F4* poly = g_BattlePrim;
    s32 i;

    SetRotMatrix(&g_MagicView);
    SetTransMatrix(&g_MagicView);
    for (i = 0; i < g_MagicHoleCount; i++) {
        RotTransPers4(&g_MagicHoles[i][1], &g_MagicHoles[i][2], &g_MagicHoles[i][0], &g_MagicHoles[i][3],
                      (long*)&poly->x0, (long*)&poly->x1, (long*)&poly->x2, (long*)&poly->x3,
                      (long*)&g_MagicHoleWork->interp, (long*)&g_MagicHoleWork->flags);
        if (!(g_MagicHoleWork->flags & GTE_CLIP_FLAGS)) {
            *(u32*)poly = PRIM_LENGTH(5);
            PRIM_WORD(poly->r0) = PRIM_POLY_F4 << 24;
            AddPrim(&g_cDb->ot[0xFFF], poly);
            poly++;
        }
        RotTransPers4(&g_MagicHoles[i][0], &g_MagicHoles[i][3], &g_MagicHoles[i][5], &g_MagicHoles[i][4],
                      (long*)&poly->x0, (long*)&poly->x1, (long*)&poly->x2, (long*)&poly->x3,
                      (long*)&g_MagicHoleWork->interp, (long*)&g_MagicHoleWork->flags);
        if (!(g_MagicHoleWork->flags & GTE_CLIP_FLAGS)) {
            *(u32*)poly = PRIM_LENGTH(5);
            PRIM_WORD(poly->r0) = PRIM_POLY_F4 << 24;
            AddPrim(&g_cDb->ot[0xFFF], poly);
            poly++;
        }
    }
    g_BattlePrim = poly;
    if (!g_BattlePaused) {
        effect->frame++;
        if (effect->frame >= 45) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// A falling grain of earth, a sprite of one pixel. Nothing in the effect starts it.
void MagicUpdateGrain(MagicParticle* effect) {
    GrainPrim* poly = g_BattlePrim;
    u32 color = FT4_GREY;

    g_MagicGrainWork->depth = RotTransPers(&effect->pos, (int*)&poly->corners[0].xy, (int*)&g_MagicGrainWork->interp,
                                           (int*)&g_MagicGrainWork->flags);
    if (!(g_MagicGrainWork->flags & GTE_CLIP_FLAGS)) {
        poly->tag = PRIM_LENGTH(9);
        poly->color = color;
        poly->corners[1].xy = poly->corners[0].xy + 1;
        poly->corners[2].xy = poly->corners[0].xy + 0x10000;
        poly->corners[3].xy = poly->corners[0].xy + 0x10001;
        poly->corners[0].uv = effect->uvOffset;
        poly->corners[1].uv = effect->uvOffset + 1;
        poly->corners[2].uv = effect->uvOffset + 0x100;
        poly->corners[3].uv = effect->uvOffset + 1;
        poly->corners[1].attribute = TPAGE(2, 1, 896, 0);
        AddPrim(&g_cDb->ot[g_MagicGrainWork->depth >> 2], poly);
        g_BattlePrim = poly + 1;
    }
    if (!g_BattlePaused) {
        effect->frame++;
        effect->pos.vy += effect->velocity.vy;
        if (effect->pos.vy <= SKY_HEIGHT) {
            effect->startFrame = EFFECT_DONE;
        } else {
            effect->velocity.vy = ((effect->velocity.vy * 15) >> 4) - 50;
        }
    }
}

// Breaks five pieces per frame out of the ground, each with a hole of its size.
void MagicSpawnFallingGround(void) {
    TuponEffect* effect = CURRENT_EFFECT;
    MagicParticle* piece;
    s32 angle;
    s32 radius;
    s32 x;
    s32 z;
    s32 corner;
    s32 i;

    if (!g_BattlePaused) {
        for (i = 0; i < 5; i++) {
            piece = MagicAddParticle(MagicUpdateFallingGround);
            piece->startFrame = rand() % 3;
            angle = rand() & 0xFFF;
            radius = rand() % 7000 + 3000;
            x = (radius * rsin(angle)) >> 12;
            z = (radius * rcos(angle)) >> 12;
            piece->pos.vx = x;
            piece->pos.vy = 0;
            piece->velocity.vy = 0;
            piece->pos.vz = z + SUMMON_DISTANCE;
            *(s32*)&piece->rotX = rand() & 0xFFFFFF; // rand has 15 bits: rotZ starts at 0
            piece->scale = rand() % 0x600 + 0x100;
            piece->uvOffset = (u8)((x + 10000) / 250) | ((u8)((z + 10000) / 250) << 8);
            radius = (piece->scale * 625) >> 9;
            for (corner = 0; corner < HOLE_CORNERS; corner++) {
                angle = corner * (0x1000 / HOLE_CORNERS) + rand() % 512;
                g_MagicHoles[g_MagicHoleCount][corner].vx = ((radius * rsin(angle)) >> 12) + x;
                g_MagicHoles[g_MagicHoleCount][corner].vy = 0;
                g_MagicHoles[g_MagicHoleCount][corner].vz = ((radius * rcos(angle)) >> 12) + z + SUMMON_DISTANCE;
            }
            g_MagicHoleCount++;
        }
        effect->frame++;
        if (effect->frame >= 50) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// A target falls into the sky too. It bounces once, the second impact deals the damage.
void MagicUpdateFallingTarget(void) {
    TuponEffect* effect = CURRENT_EFFECT;
    BattleModel* model;
    MagicParticle* smoke;
    s32 angle;
    s32 i;

    if (!g_BattlePaused) {
        model = &g_BattleModels[effect->startFrame];
        effect->velocity.vy -= 50;
        model->rootTrans.vy += effect->velocity.vy;
        if (model->rootTrans.vy - model->collisionRadius <= SKY_HEIGHT) {
            model->rootTrans.vy = model->collisionRadius + SKY_HEIGHT;
            for (i = 0; i < 5; i++) {
                smoke = MagicAddParticle((MagicParticleTask)MagicDrawSubSmokeB);
                angle = i * (0x1000 / 5) + rand() % (0x1000 / 5);
                smoke->pos.vx = model->rootTrans.vx + ((model->collisionRadius * rsin(angle)) >> 12);
                smoke->pos.vy = SKY_HEIGHT;
                smoke->pos.vz = model->rootTrans.vz + ((model->collisionRadius * rcos(angle)) >> 12);
                smoke->scale = rand() % 0x5000 + 0x3000;
            }
            if (effect->frame == 0) {
                effect->velocity.vy = rand() % 200 + 200;
                effect->frame++;
            } else {
                BattleQueueTargetImpact(effect->startFrame);
                effect->startFrame = EFFECT_DONE;
            }
        }
    }
}

void MagicDropTarget(s16 target) {
    TuponEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateFallingTarget)];

    effect->startFrame = target;
    effect->velocity.vy = 0;
}
