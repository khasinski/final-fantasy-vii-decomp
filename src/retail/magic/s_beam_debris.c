//! PSYQ=3.3 CC1=2.6.3
#include "s_beam.h"

typedef struct {
    s16 state;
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
    SBeamDebrisEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    MATRIX* mat = (MATRIX*)0x1F800000;
    SVECTOR* rot = (SVECTOR*)0x1F800020;
    s32 frame = slot->frame;

    if (frame < 10) {
        *(u32*)&g_MagicDebrisDesc.color = 0x2C808080;
    } else {
        frame -= 10;
        if (frame < 5) {
            g_MagicDebrisDesc.color.cd = 0x2E;
            g_MagicDebrisDesc.color.r = g_MagicDebrisDesc.color.g = g_MagicDebrisDesc.color.b =
                (-(frame << 7)) / 5 + 0x80;
        } else {
            slot->state = -1;
            return;
        }
    }

    rot->vx = slot->frame * slot->rotSpeedX;
    rot->vy = slot->frame * slot->rotSpeedY;
    rot->vz = 0;
    RotMatrixYXZ(rot, mat);
    mat->t[0] = slot->pos.vx;
    mat->t[1] = slot->pos.vy;
    mat->t[2] = slot->pos.vz;
    CompMatrix(&g_BattleWorldView.m, mat, mat);
    SetRotMatrix(mat);
    SetTransMatrix(mat);
    g_MagicPrimBuffer = BattleSpriteAnimAdd((SpriteRenderDesc*)&g_MagicDebrisDesc, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        slot->frame++;
        slot->pos.vx += slot->vel.vx;
        slot->pos.vy += slot->vel.vy;
        slot->pos.vz += slot->vel.vz;
        slot->vel.vx = (slot->vel.vx * 15) >> 4;
        slot->vel.vy = ((slot->vel.vy * 15) >> 4) + 60;
        slot->vel.vz = (slot->vel.vz * 15) >> 4;
    }
}
