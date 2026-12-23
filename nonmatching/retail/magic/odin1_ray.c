//! PSYQ=3.3 CC1=2.6.3
// odin1 0x4a38. Matches; not listed because RotTransPers3 has no confirmed address in JP.
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR rotation;
    s16 scale;
    s16 width;
    s16 pad18[4];
} MagicOdinEffect;

extern MagicOdinEffect g_BattleEffectSlots[];
extern void* g_BattlePrim;
extern MATRIX g_MagicView;
typedef struct {
    MATRIX matrix;
    VECTOR scale;
    s32 depth;
    long p;
    long flag;
} MagicBeamWork;

extern SVECTOR g_MagicRayCorners[3];
extern MagicBeamWork* g_MagicRayWork; // in the scratchpad

int RotTransPers3(SVECTOR* v0, SVECTOR* v1, SVECTOR* v2, long* sxy0, long* sxy1, long* sxy2, long* p, long* flag);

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
    if (!(g_MagicRayWork->flag & 0x60000)) {
        poly->tag = 0x06000000;
        poly->code = 0x32;
        *(u32*)&poly->r2 = *(u32*)&poly->r1 = 0x32000000;
        AddPrim(&g_cDb->otFront[1], poly);
        g_BattlePrim = poly + 1;
    }
    if (!g_BattlePaused) {
        if (++effect->frame + effect->startFrame >= 25) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
