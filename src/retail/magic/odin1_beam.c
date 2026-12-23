//! PSYQ=3.3 CC1=2.6.3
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

extern SVECTOR g_MagicBladeCorners[4];
extern MagicBeamWork* g_MagicBladeWork; // in the scratchpad
extern s32 g_MagicBladeTilt;


// The start frame is that of the attack: all blades end together.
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
    if (!(g_MagicBladeWork->flag & 0x60000)) {
        poly->tag = 0x08000000;
        *(u32*)&poly->r0 = *(u32*)&poly->r1 = 0x3A000000;
        AddPrim(&g_cDb->otFront[1], poly);
        g_BattlePrim = poly + 1;
    }
    if (!g_BattlePaused) {
        if (++effect->frame + effect->startFrame >= 15) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
