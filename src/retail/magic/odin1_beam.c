//! PSYQ=3.3 CC1=2.6.3
#include "odin1.h"
#include "effect_prims.h"

typedef struct {
    MATRIX matrix;
    VECTOR scale;
    s32 depth;
    long p;
    long flag;
} MagicBeamWork;

extern SVECTOR g_MagicBladeCorners[4];
extern MagicBeamWork* g_MagicBladeWork; // in the scratchpad
extern s32 g_MagicBladeTilt;
extern SVECTOR g_MagicRayCorners[3];
extern MagicBeamWork* g_MagicRayWork; // in the scratchpad

// The start frame is the frame of the act in which the blade starts: none outlives the act.
void MagicDrawBlade(void) {
    MagicOdinEffect* effect = CURRENT_EFFECT;
    s32 frame = effect->frame;
    POLY_G4* poly = g_BattlePrim;
    s32 ratio;
    u8 level;

    if (frame < 5) {
        ratio = (frame << 12) / 5;
        level = (ratio * 0xFF) >> 12;
    } else {
        frame -= 5;
        if (frame < 5) {
            ratio = (frame << 12) / 5;
            level = ((ratio * -0xFF) >> 12) - 1;
        } else {
            effect->startFrame = EFFECT_DONE;
            return;
        }
    }
    poly->r2 = poly->r3 = level;
    poly->g2 = poly->g3 = level;
    poly->b2 = poly->b3 = level;
    effect->rotation.vz = g_MagicBladeTilt;
    RotMatrixYXZ(&effect->rotation, &g_MagicBladeWork->matrix);
    g_MagicBladeWork->matrix.t[0] = effect->pos.vx;
    g_MagicBladeWork->matrix.t[1] = effect->pos.vy;
    g_MagicBladeWork->matrix.t[2] = effect->pos.vz;
    g_MagicBladeWork->scale.vx = g_MagicBladeWork->scale.vy = g_MagicBladeWork->scale.vz = effect->scale;
    ScaleMatrix(&g_MagicBladeWork->matrix, &g_MagicBladeWork->scale);
    CompMatrix(&g_MagicView, &g_MagicBladeWork->matrix, &g_MagicBladeWork->matrix);
    SetRotMatrix(&g_MagicBladeWork->matrix);
    SetTransMatrix(&g_MagicBladeWork->matrix);
    g_MagicBladeWork->depth = RotAverage4(
        &g_MagicBladeCorners[0], &g_MagicBladeCorners[1], &g_MagicBladeCorners[2], &g_MagicBladeCorners[3],
        (long*)&poly->x0, (long*)&poly->x1, (long*)&poly->x2, (long*)&poly->x3, &g_MagicBladeWork->p,
        &g_MagicBladeWork->flag);
    if (!(g_MagicBladeWork->flag & GTE_CLIP_FLAGS)) {
        poly->tag = PRIM_LENGTH(8);
        *(u32*)&poly->r0 = *(u32*)&poly->r1 = (PRIM_POLY_G4 | PRIM_TRANS) << 24;
        AddPrim(&g_cDb->otFront[1], poly);
        g_BattlePrim = poly + 1;
    }
    if (!g_BattlePaused) {
        if (++effect->frame + effect->startFrame >= 15) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// A ray out of the spear. The start frame is that of the act, too.
void MagicDrawRay(void) {
    MagicOdinEffect* effect = CURRENT_EFFECT;
    s32 frame = effect->frame;
    POLY_G3* poly = g_BattlePrim;
    s32 ratio;
    s32 level;

    if (frame < 5) {
        ratio = (frame << 12) / 5;
        level = (ratio * 0xFF) >> 12;
    } else {
        frame -= 5;
        if (frame < 5) {
            ratio = (frame << 12) / 5;
            level = ((ratio * -0xFF) >> 12) - 1;
        } else {
            effect->startFrame = EFFECT_DONE;
            return;
        }
    }
    poly->r0 = level;
    poly->g0 = level;
    poly->b0 = level;
    RotMatrixYXZ(&effect->rotation, &g_MagicRayWork->matrix);
    g_MagicRayWork->matrix.t[0] = effect->pos.vx;
    g_MagicRayWork->matrix.t[1] = effect->pos.vy;
    g_MagicRayWork->matrix.t[2] = effect->pos.vz;
    g_MagicRayWork->scale.vx = g_MagicRayWork->scale.vy = g_MagicRayWork->scale.vz = effect->scale;
    ScaleMatrix(&g_MagicRayWork->matrix, &g_MagicRayWork->scale);
    CompMatrix(&g_MagicView, &g_MagicRayWork->matrix, &g_MagicRayWork->matrix);
    SetRotMatrix(&g_MagicRayWork->matrix);
    SetTransMatrix(&g_MagicRayWork->matrix);
    g_MagicRayCorners[1].vz = -effect->width;
    g_MagicRayCorners[2].vz = effect->width;
    g_MagicRayWork->depth = RotTransPers3(
        &g_MagicRayCorners[0], &g_MagicRayCorners[1], &g_MagicRayCorners[2], (long*)&poly->x0, (long*)&poly->x1,
        (long*)&poly->x2, &g_MagicRayWork->p, &g_MagicRayWork->flag);
    if (!(g_MagicRayWork->flag & GTE_CLIP_FLAGS)) {
        poly->tag = PRIM_LENGTH(6);
        poly->code = PRIM_POLY_G3 | PRIM_TRANS;
        *(u32*)&poly->r2 = *(u32*)&poly->r1 = (PRIM_POLY_G3 | PRIM_TRANS) << 24;
        AddPrim(&g_cDb->otFront[1], poly);
        g_BattlePrim = poly + 1;
    }
    if (!g_BattlePaused) {
        if (++effect->frame + effect->startFrame >= 25) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
