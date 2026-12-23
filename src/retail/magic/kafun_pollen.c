//! PSYQ=3.3 CC1=2.6.3
#include "kafun.h"

// The grains whirl round the line to the target in ever wider circles; each one is a yellow dot.
void MagicDrawPollen(MagicPollenEffect* effect) {
    SVECTOR rotation;
    SVECTOR pos;
    MATRIX matrix;
    s32 flag;
    s32 p;
    TILE_1* tile;
    s32 otz;
    s16 level;
    s16 i;

    rotation.vx = rotation.vz = 0;
    rotation.vy = effect->angle;
    RotMatrixYXZ(&rotation, &matrix);
    matrix.t[0] = matrix.t[1] = matrix.t[2] = 0;
    for (i = 0; i < POLLEN_COUNT; i++) {
        if (g_MagicPollen[i].active) {
            pos.vx = (rcos(g_MagicPollen[i].angle) * g_MagicPollen[i].radius * g_MagicPollen[i].frame / FLIGHT_FRAMES *
                      (effect->spread + 256)) >>
                     20;
            pos.vy = (rsin(g_MagicPollen[i].angle) * g_MagicPollen[i].radius * g_MagicPollen[i].frame / FLIGHT_FRAMES *
                      (effect->spread + 256)) >>
                     20;
            pos.vz = 0;
            SetRotMatrix(&matrix);
            SetTransMatrix(&matrix);
            RotTransSV(&pos, &pos, &flag);
            pos.vx += effect->pos.vx + effect->velocity.vx * g_MagicPollen[i].frame;
            pos.vy += effect->pos.vy + effect->velocity.vy * g_MagicPollen[i].frame;
            pos.vz += effect->pos.vz + effect->velocity.vz * g_MagicPollen[i].frame;
            SetRotMatrix(&g_BattleWorldView.m);
            SetTransMatrix(&g_BattleWorldView.m);
            tile = g_MagicPrimBuffer;
            SetTile1(tile);
            tile->code = 0x6A; // TILE_1, semi-transparent
            otz = RotTransPers(&pos, (s32*)&tile->x0, &p, &flag);
            level = g_MagicPollen[i].frame > 16 ? POLLEN_FRAMES - g_MagicPollen[i].frame : 8;
            tile->r0 = level * 13;
            tile->g0 = level * 13;
            tile->b0 = 0;
            AddPrim(&g_cDb->ot[otz >> 2], tile);
            g_MagicPrimBuffer = tile + 1;
        }
    }
}
