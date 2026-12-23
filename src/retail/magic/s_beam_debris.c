//! PSYQ=3.3 CC1=2.6.3
#include "s_beam.h"
#include "effect_prims.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR vel;
    s16 pad14;
    s16 rotSpeedX;
    s16 rotSpeedY;
    s16 pad1A[3];
} SBeamDebrisEffect;

extern SBeamDebrisEffect g_BattleEffectSlots[];

void MagicDrawBeamDebris(void) {
    SBeamDebrisEffect* effect = CURRENT_EFFECT;
    MATRIX* mat = (MATRIX*)0x1F800000;
    SVECTOR* rot = (SVECTOR*)0x1F800020;
    s32 frame = effect->frame;

    if (frame < 10) {
        *(u32*)&g_MagicDebrisDesc.color = FT4_GREY;
    } else {
        frame -= 10;
        if (frame < 5) {
            g_MagicDebrisDesc.color.cd = PRIM_POLY_FT4 | PRIM_TRANS;
            g_MagicDebrisDesc.color.r = g_MagicDebrisDesc.color.g = g_MagicDebrisDesc.color.b =
                (-(frame << 7)) / 5 + 0x80;
        } else {
            effect->startFrame = EFFECT_DONE;
            return;
        }
    }

    rot->vx = effect->frame * effect->rotSpeedX;
    rot->vy = effect->frame * effect->rotSpeedY;
    rot->vz = 0;
    RotMatrixYXZ(rot, mat);
    mat->t[0] = effect->pos.vx;
    mat->t[1] = effect->pos.vy;
    mat->t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, mat, mat);
    SetRotMatrix(mat);
    SetTransMatrix(mat);
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicDebrisDesc, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
        effect->pos.vx += effect->vel.vx;
        effect->pos.vy += effect->vel.vy;
        effect->pos.vz += effect->vel.vz;
        effect->vel.vx = (effect->vel.vx * 15) >> 4;
        effect->vel.vy = ((effect->vel.vy * 15) >> 4) + 60;
        effect->vel.vz = (effect->vel.vz * 15) >> 4;
    }
}
