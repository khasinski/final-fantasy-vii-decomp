//! PSYQ=3.3 CC1=2.6.3
#include "tupon.h"

#define MAX_HOLES 250
#define HOLE_CORNERS 6
#define OUT_OF_VIEW 0x60000 // GTE flags of a point that is behind or too close to the camera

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
extern TuponDebrisWork* g_MagicFallWork;
extern TuponHoleWork* g_MagicHoleWork;
extern TuponGrainWork* g_MagicGrainWork;
extern s32 g_MagicHoleCount;
extern SVECTOR g_MagicHoles[MAX_HOLES][HOLE_CORNERS];

// Smoke where something hits the sky. Both variants are declared with a result that they never set: with void the
// compiler would fill the delay slot of the last branch.
s32 MagicDrawSubSmokeA(MagicSubSlot28* slot) {
    MagicSetSpriteMatrix(&slot->pos, slot->scale, -1000);
    g_MagicSmokeDescA.frameIndex = slot->frame;
    g_BattlePrim = BattleSpriteAnimAdd(&g_MagicSmokeDescA, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        slot->frame++;
        if (slot->frame >= (u8)g_MagicSmokeAnim.frameCount) {
            slot->state = EFFECT_DONE;
        }
    }
}

s32 MagicDrawSubSmokeB(MagicSubSlot28* slot) {
    BattleSetBillboardMatrix(&slot->pos, slot->scale, -1000);
    g_MagicSmokeDescB.frameIndex = slot->frame;
    g_BattlePrim = BattleSpriteAnimAdd(&g_MagicSmokeDescB, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        slot->frame++;
        if (slot->frame >= (u8)g_MagicSmokeAnim.frameCount) {
            slot->state = EFFECT_DONE;
        }
    }
}

// A piece of the ground that falls into the sky and bounces there once.
void MagicUpdateFallingGround(MagicSubSlot28* slot) {
    MagicSubSlot28* smoke;

    g_MagicFallWork->rot.vx = slot->rotX << 4;
    g_MagicFallWork->rot.vy = slot->rotY << 4;
    g_MagicFallWork->rot.vz = slot->rotZ << 4;
    RotMatrixYXZ(&g_MagicFallWork->rot, &g_MagicFallWork->mat);
    g_MagicFallWork->mat.t[0] = slot->pos.vx;
    g_MagicFallWork->mat.t[1] = slot->pos.vy;
    g_MagicFallWork->mat.t[2] = slot->pos.vz;
    g_MagicFallWork->scale.vx = g_MagicFallWork->scale.vy = g_MagicFallWork->scale.vz = slot->scale;
    ScaleMatrix(&g_MagicFallWork->mat, &g_MagicFallWork->scale);
    CompMatrix(&g_MagicView, &g_MagicFallWork->mat, &g_MagicFallWork->mat);
    MagicDrawDebrisModel(&g_MagicFallWork->mat, slot->state, slot->uvOffset);
    if (!g_BattlePaused) {
        slot->pos.vy += slot->velocity.vy;
        if (slot->pos.vy <= SKY_HEIGHT) {
            smoke = MagicSubAlloc300((void (*)(void*))MagicDrawSubSmokeA);
            if (smoke != NULL) {
                smoke->pos.vx = slot->pos.vx;
                smoke->pos.vy = SKY_HEIGHT;
                smoke->pos.vz = slot->pos.vz;
                smoke->scale = rand() % 0x5000 + 0x3000;
            }
            slot->frame++;
            if (slot->frame == 1) {
                slot->pos.vy = SKY_HEIGHT;
                slot->velocity.vy = rand() % 200 + 100;
            } else {
                slot->state = EFFECT_DONE;
            }
        } else {
            slot->velocity.vy = ((slot->velocity.vy * 31) >> 5) - 50;
            slot->rotX += 1;
            slot->rotY += 8;
            slot->rotZ += 16;
        }
    }
}

// The black holes that the pieces leave in the ground, two quads for every hexagon.
void MagicDrawHoles(void) {
    TuponEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    POLY_F4* poly = g_BattlePrim;
    s32 i;

    SetRotMatrix(&g_MagicView);
    SetTransMatrix(&g_MagicView);
    for (i = 0; i < g_MagicHoleCount; i++) {
        RotTransPers4(&g_MagicHoles[i][1], &g_MagicHoles[i][2], &g_MagicHoles[i][0], &g_MagicHoles[i][3],
                      (long*)&poly->x0, (long*)&poly->x1, (long*)&poly->x2, (long*)&poly->x3,
                      (long*)&g_MagicHoleWork->interp, (long*)&g_MagicHoleWork->flags);
        if (!(g_MagicHoleWork->flags & OUT_OF_VIEW)) {
            *(u32*)poly = 0x05000000;
            *(u32*)&poly->r0 = 0x28000000;
            AddPrim(&g_cDb->ot[0xFFF], poly);
            poly++;
        }
        RotTransPers4(&g_MagicHoles[i][0], &g_MagicHoles[i][3], &g_MagicHoles[i][5], &g_MagicHoles[i][4],
                      (long*)&poly->x0, (long*)&poly->x1, (long*)&poly->x2, (long*)&poly->x3,
                      (long*)&g_MagicHoleWork->interp, (long*)&g_MagicHoleWork->flags);
        if (!(g_MagicHoleWork->flags & OUT_OF_VIEW)) {
            *(u32*)poly = 0x05000000;
            *(u32*)&poly->r0 = 0x28000000;
            AddPrim(&g_cDb->ot[0xFFF], poly);
            poly++;
        }
    }
    g_BattlePrim = poly;
    if (!g_BattlePaused) {
        slot->frame++;
        if (slot->frame >= 45) {
            slot->state = EFFECT_DONE;
        }
    }
}

// A falling grain of earth, a sprite of one pixel. Nothing in the effect starts it.
void MagicUpdateGrain(MagicSubSlot28* slot) {
    GrainPrim* poly = g_BattlePrim;
    u32 color = 0x2C808080;

    g_MagicGrainWork->depth = RotTransPers(&slot->pos, (int*)&poly->corners[0].xy, (int*)&g_MagicGrainWork->interp,
                                           (int*)&g_MagicGrainWork->flags);
    if (!(g_MagicGrainWork->flags & OUT_OF_VIEW)) {
        poly->tag = 0x09000000;
        poly->color = color;
        poly->corners[1].xy = poly->corners[0].xy + 1;
        poly->corners[2].xy = poly->corners[0].xy + 0x10000;
        poly->corners[3].xy = poly->corners[0].xy + 0x10001;
        poly->corners[0].uv = slot->uvOffset;
        poly->corners[1].uv = slot->uvOffset + 1;
        poly->corners[2].uv = slot->uvOffset + 0x100;
        poly->corners[3].uv = slot->uvOffset + 1;
        poly->corners[1].attribute = 0x12E;
        AddPrim(&g_cDb->ot[g_MagicGrainWork->depth >> 2], poly);
        g_BattlePrim = poly + 1;
    }
    if (!g_BattlePaused) {
        slot->frame++;
        slot->pos.vy += slot->velocity.vy;
        if (slot->pos.vy <= SKY_HEIGHT) {
            slot->state = EFFECT_DONE;
        } else {
            slot->velocity.vy = ((slot->velocity.vy * 15) >> 4) - 50;
        }
    }
}

// Breaks five pieces per frame out of the ground, each with a hole of its size.
void MagicSpawnFallingGround(void) {
    TuponEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    MagicSubSlot28* piece;
    s32 angle;
    s32 radius;
    s32 x;
    s32 z;
    s32 corner;
    s32 i;

    if (!g_BattlePaused) {
        for (i = 0; i < 5; i++) {
            piece = MagicSubAlloc300((void (*)(void*))MagicUpdateFallingGround);
            piece->state = rand() % 3;
            angle = rand() & 0xFFF;
            radius = rand() % 7000 + 3000;
            x = (radius * rsin(angle)) >> 12;
            z = (radius * rcos(angle)) >> 12;
            piece->pos.vx = x;
            piece->pos.vy = 0;
            piece->velocity.vy = 0;
            piece->pos.vz = z + SUMMON_DISTANCE;
            *(s32*)&piece->rotX = rand() & 0xFFFFFF;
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
        slot->frame++;
        if (slot->frame >= 50) {
            slot->state = EFFECT_DONE;
        }
    }
}

// A target falls into the sky too. It bounces once, the second impact deals the damage.
void MagicUpdateFallingTarget(void) {
    TuponEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    BattleModel* model;
    MagicSubSlot28* smoke;
    s32 angle;
    s32 i;

    if (!g_BattlePaused) {
        model = &g_BattleModels[slot->state];
        slot->velocity.vy -= 50;
        model->rootTrans.vy += slot->velocity.vy;
        if (model->rootTrans.vy - model->collisionRadius <= SKY_HEIGHT) {
            model->rootTrans.vy = model->collisionRadius + SKY_HEIGHT;
            for (i = 0; i < 5; i++) {
                smoke = MagicSubAlloc300((void (*)(void*))MagicDrawSubSmokeB);
                angle = i * (0x1000 / 5) + rand() % (0x1000 / 5);
                smoke->pos.vx = model->rootTrans.vx + ((model->collisionRadius * rsin(angle)) >> 12);
                smoke->pos.vy = SKY_HEIGHT;
                smoke->pos.vz = model->rootTrans.vz + ((model->collisionRadius * rcos(angle)) >> 12);
                smoke->scale = rand() % 0x5000 + 0x3000;
            }
            if (slot->frame == 0) {
                slot->velocity.vy = rand() % 200 + 200;
                slot->frame++;
            } else {
                BattleQueueTargetImpact(slot->state);
                slot->state = EFFECT_DONE;
            }
        }
    }
}

void MagicDropTarget(s16 target) {
    TuponEffect* slot = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateFallingTarget)];

    slot->state = target;
    slot->velocity.vy = 0;
}
