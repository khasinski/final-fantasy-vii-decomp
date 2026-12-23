//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

typedef struct KnightsDebrisSlot {
    s16 size;
    s16 frame;
    SVECTOR pos;
    SVECTOR vel;
    u8 pad14[0x0A];
    u8 u0;
    u8 v0;
} KnightsDebrisSlot;

typedef struct KnightsProjWork {
    s32 otz;
    s32 p;
    s32 flag;
} KnightsProjWork;

extern KnightsDebrisSlot g_BattleEffectSlots[];
extern u_long* g_BattleOt;
extern void* g_BattlePrim;
extern MATRIX g_MagicKnightsSceneMat;
extern KnightsProjWork* g_MagicKnightsProjWork;
extern s32 g_MagicKnightsDebrisAccum;

s32 MagicKnightsEase(s32 t, s32 curve);
s32 MagicKnightsGroundHeight(s32 radius);

void MagicKnightsDrawDebris(void) {
    KnightsDebrisSlot* slot;
    POLY_FT4* poly;
    s32 frame;
    s32 t;
    s32 c;
    s16 size;

    slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    poly = (POLY_FT4*)g_BattlePrim;
    frame = slot->frame;
    if (frame < 5) {
        *(u32*)&poly->r0 = 0x2C808080;
    } else if ((frame -= 5) < 5) {
        t = (frame << 12) / 5;
        c = ((0x1000 - t) * 0x80) >> 12;
        *(u32*)&poly->r0 = 0x2E000000 | (c << 16) | (c << 8) | c;
    } else {
        slot->size = EFFECT_DONE;
        return;
    }

    SetRotMatrix(&g_MagicKnightsSceneMat);
    SetTransMatrix(&g_MagicKnightsSceneMat);
    g_MagicKnightsProjWork->otz = RotTransPers(
        &slot->pos, (s32*)&poly->x0, &g_MagicKnightsProjWork->p, &g_MagicKnightsProjWork->flag);
    if ((g_MagicKnightsProjWork->flag & 0x60000) == 0) {
        s16 x;
        s16 y;
        u8 u;
        u8 v;

        size = slot->size;
        poly->tag = 0x09000000;
        x = poly->x0;
        y = poly->y0;
        poly->x2 = x;
        poly->x3 = x + size;
        poly->x1 = x + size;
        poly->y1 = y;
        poly->y3 = y + size;
        poly->y2 = y + size;
        u = slot->u0;
        poly->u2 = u;
        poly->u0 = u;
        poly->u3 = u + size;
        poly->u1 = u + size;
        v = slot->v0;
        poly->v1 = v;
        poly->v0 = v;
        poly->v3 = v + size;
        poly->v2 = v + size;
        poly->tpage = 0x12D;
        AddPrim(g_BattleOt + (g_MagicKnightsProjWork->otz >> 2) + 28, poly);
        g_BattlePrim = poly + 1;
    }

    if (g_BattlePaused == 0) {
        slot->frame++;
        slot->pos.vy += slot->vel.vy;
        slot->pos.vx += slot->vel.vx;
        slot->pos.vz += slot->vel.vz;
        slot->vel.vx = (slot->vel.vx * 13) >> 4;
        slot->vel.vy = (slot->vel.vy * 13) >> 4;
        slot->vel.vz = (slot->vel.vz * 13) >> 4;
    }
}

void MagicKnightsSpawnDebris(void) {
    KnightsDebrisSlot* slot;
    KnightsDebrisSlot* child;
    s32 frame;
    s32 rate;
    s32 angle;
    s32 radius;

    slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    if (g_BattlePaused != 0) {
        return;
    }

    frame = slot->frame;
    if (frame < 10) {
        rate = 0x700;
    } else if ((frame -= 10) < 30) {
        rate = ((0x1000 - (frame << 12) / 30) * 0x700) >> 12;
    } else {
        slot->size = EFFECT_DONE;
        return;
    }

    g_MagicKnightsDebrisAccum += rate;
    while (rate >= 0x100) {
        rate -= 0x100;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicKnightsDrawDebris)];
        child->size = (rand() & 1) + 1;
        angle = rand() & 0x7FF;
        radius = ((MagicKnightsEase(rand() & 0xFFF, 0x1FF) * 0x800) >> 12) + 0x800;
        radius = (radius * 0x1200) >> 12;
        child->pos.vx = (rcos(angle) * radius) >> 12;
        child->pos.vy = MagicKnightsGroundHeight(radius);
        child->vel.vx = child->pos.vx >> 6;
        child->pos.vz = (rsin(angle) * radius) >> 12;
        child->vel.vy = -((rand() % 100) + 200);
        child->vel.vz = child->pos.vz >> 6;
        child->u0 = ((slot->pos.vx + 4608) * 189) / 9216;
        child->v0 = ((slot->pos.vz + 4608) * 189) / 9216;
    }
    slot->frame++;
}
