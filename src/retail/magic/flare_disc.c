//! PSYQ=3.3 CC1=2.6.3
#include "flare_super.h"

#define FLARE_DISC_RADIUS 0x120

// The light the explosion throws on the ground.
void MagicDrawFlareDisc(void) {
    MagicFlareEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    SVECTOR rotation;
    MATRIX matrix;
    VECTOR scale;
    SVECTOR points[4];
    s32 p;
    s32 flag;
    POLY_FT4* poly;
    s32 level;
    s32 otz;

    rotation.vx = 0x400;
    rotation.vy = 0;
    rotation.vz = 0;
    RotMatrix(&rotation, &matrix);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    scale.vx = scale.vy = scale.vz = effect->size;
    ScaleMatrix(&matrix, &scale);
    CompMatrix(&g_BattleWorldView, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    points[0].vx = -FLARE_DISC_RADIUS;
    points[0].vy = -FLARE_DISC_RADIUS;
    points[0].vz = 0;
    points[1].vx = FLARE_DISC_RADIUS;
    points[1].vy = -FLARE_DISC_RADIUS;
    points[1].vz = 0;
    points[2].vx = -FLARE_DISC_RADIUS;
    points[2].vy = FLARE_DISC_RADIUS;
    points[2].vz = 0;
    points[3].vx = FLARE_DISC_RADIUS;
    points[3].vy = FLARE_DISC_RADIUS;
    points[3].vz = 0;
    poly = g_MagicPrimBuffer;
    level = 128;
    if (effect->frame >= 22) {
        level -= (effect->frame - 22) * 16;
    }
    level = level | (level << 8) | (level << 16);
    otz = RotAverage4(&points[0], &points[1], &points[2], &points[3], (long*)&poly->x0, (long*)&poly->x1,
                      (long*)&poly->x2, (long*)&poly->x3, (long*)&p, (long*)&flag);
    setPolyFT4(poly);
    *(s32*)&poly->r0 = level | (0x2E << 24);
    poly->tpage = 0x4F;
    poly->clut = 0x7908;
    *(u16*)&poly->u0 = 0x8000;
    *(u16*)&poly->u1 = 0x8080;
    *(u16*)&poly->u2 = 0xFF00;
    *(u16*)&poly->u3 = 0xFF80;
    addPrim(&g_cDb->ot[otz >> 2], poly);
    poly++;
    g_MagicPrimBuffer = poly;
    if (effect->frame >= 30) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->size += effect->growth;
        if (effect->size < 0) {
            effect->size = 0x7000;
        }
        effect->frame++;
    }
}
