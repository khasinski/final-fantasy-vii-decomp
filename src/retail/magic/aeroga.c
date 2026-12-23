//! PSYQ=3.3 CC1=2.6.3
#include "aeroga.h"
#include "effect_prims.h"

// Aeroga: spirals of wind close around each target. They are made of short strips that change their colour with age.
#define STRIP_HALF_HEIGHT 50

extern MagicStripColor g_MagicStripColors[STRIP_COLORS];

void MagicDrawStrip(MagicStrip* strip) {
    SVECTOR corners[4];
    CVECTOR head;
    CVECTOR tail;
    long p;
    long flag;
    POLY_G4* poly;
    s32 depth;
    u32 code = (PRIM_POLY_G4 | PRIM_TRANS) << 24;

    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    corners[0].vx = strip->from.vx;
    corners[0].vy = strip->from.vy - STRIP_HALF_HEIGHT;
    corners[0].vz = strip->from.vz;
    corners[1].vx = strip->to.vx;
    corners[1].vy = strip->to.vy - STRIP_HALF_HEIGHT;
    corners[1].vz = strip->to.vz;
    corners[2].vx = strip->from.vx;
    corners[2].vy = strip->from.vy + STRIP_HALF_HEIGHT;
    corners[2].vz = strip->from.vz;
    corners[3].vx = strip->to.vx;
    corners[3].vy = strip->to.vy + STRIP_HALF_HEIGHT;
    corners[3].vz = strip->to.vz;
    poly = g_MagicPrimBuffer;
    depth = RotAverage4(&corners[0], &corners[1], &corners[2], &corners[3], (long*)&poly->x0,
                        (long*)&poly->x1, (long*)&poly->x2, (long*)&poly->x3, &p, &flag);
    if (depth > 0) {
        head.r = (g_MagicStripColors[(s16)(strip->frame % STRIP_COLORS)].r * g_MagicBrightness) >> 1;
        head.g = (g_MagicStripColors[(s16)(strip->frame % STRIP_COLORS)].g * g_MagicBrightness) >> 1;
        head.b = (g_MagicStripColors[(s16)(strip->frame % STRIP_COLORS)].b * g_MagicBrightness) >> 1;
        tail.r = (g_MagicStripColors[(strip->frame + 1) % STRIP_COLORS].r * g_MagicBrightness) >> 1;
        tail.g = (g_MagicStripColors[(strip->frame + 1) % STRIP_COLORS].g * g_MagicBrightness) >> 1;
        tail.b = (g_MagicStripColors[(strip->frame + 1) % STRIP_COLORS].b * g_MagicBrightness) >> 1;
        poly->tag = 0x08000000;
        *(u32*)&poly->r0 = *(u32*)&poly->r2 = head.r | code | (head.g << 8) | (head.b << 16);
        *(u32*)&poly->r1 = *(u32*)&poly->r3 = tail.r | code | (tail.g << 8) | (tail.b << 16);
        AddPrim(&g_cDb->ot[depth >> 2], poly);
        g_MagicPrimBuffer = poly + 1;
    }
    if (!g_BattlePaused) {
        strip->frame += 2;
        if (strip->frame >= STRIP_LIFETIME) {
            strip->active = 0;
        }
    }
}

void MagicDrawStrips(void) {
    s32 i;

    for (i = 0; i < STRIP_COUNT; i++) {
        if (g_MagicStrips[i].active) {
            MagicDrawStrip(&g_MagicStrips[i]);
        }
    }
}

MagicStrip* MagicAddStrip(void) {
    s32 i;

    for (i = 0; i < STRIP_COUNT; i++) {
        if (!g_MagicStrips[i].active) {
            g_MagicStrips[i].active = 1;
            return &g_MagicStrips[i];
        }
    }
    return 0;
}

// Leaves two strips behind on its way round and out.
void MagicUpdateSpiral(void) {
    MagicWindEffect* effect = CURRENT_EFFECT;
    MagicStrip* strip;
    SVECTOR to;
    SVECTOR from;
    s16 i;

    if (g_BattlePaused) {
        return;
    }
    for (i = 0; i < 2; i++) {
        from.vx = (rcos(effect->angle) * effect->radius) >> 12;
        from.vz = (rsin(effect->angle) * effect->radius) >> 12;
        effect->angle += 0x100;
        effect->radius += effect->growth;
        to.vx = (rcos(effect->angle) * effect->radius) >> 12;
        to.vz = (rsin(effect->angle) * effect->radius) >> 12;
        strip = MagicAddStrip();
        if (strip != 0) {
            strip->from.vx = to.vx + effect->pos.vx;
            strip->from.vy = effect->pos.vy;
            strip->from.vz = to.vz + effect->pos.vz;
            strip->to.vx = from.vx + effect->pos.vx;
            strip->to.vy = effect->pos.vy;
            strip->to.vz = from.vz + effect->pos.vz;
            strip->frame = 1 - i;
        }
    }
    if (g_MagicFinished) {
        effect->startFrame = EFFECT_DONE;
    }
}
