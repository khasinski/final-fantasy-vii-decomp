//! PSYQ=3.3 CC1=2.6.3
#include "gospel.h"

#define DOME_SIDES 32
#define SCREEN_WIDTH 320
#define SCREEN_HEIGHT 166
#define OFF_SCREEN 0x60000 // flags of RotAverage4
#define G4_CODE (0x3A << 24)
#define F4_CODE (0x2A << 24)
#define SUBTRACT 0x20
#define ADD 0x40

typedef struct {
    SVECTOR inner[DOME_SIDES];
    SVECTOR outer[DOME_SIDES];
    VECTOR scale;
    MATRIX matrix;
    s32 depth;
    long p;
    long flag;
} MagicDomeWork;

extern MATRIX g_MagicDomePlace;
extern MagicDomeWork* g_MagicDomeWork;

#define SET_SIDE(side)                                                                                                 \
    (side)->tag = 5 << 24;                                                                                             \
    *(u32*)&(side)->r0 = color | F4_CODE

// A bright disc on the ground with a soft edge. What is outside of the ring is filled flat up to the borders of the
// screen: the far half first, then the near one.
void MagicDrawDome(s32 color, s32 radius) {
    u_long* ot;
    u_long* depthOt;
    POLY_G4* wall;
    POLY_F4* side;
    s32 angle;
    s32 depth;
    s32 i;

    CompMatrix(&g_MagicView, &g_MagicDomePlace, &g_MagicDomeWork->matrix);
    BattleMatrixOrthonormalize(&g_MagicDomeWork->matrix);
    g_MagicDomeWork->scale.vx = g_MagicDomeWork->scale.vy = g_MagicDomeWork->scale.vz = radius;
    ScaleMatrix(&g_MagicDomeWork->matrix, &g_MagicDomeWork->scale);
    SetRotMatrix(&g_MagicDomeWork->matrix);
    SetTransMatrix(&g_MagicDomeWork->matrix);
    for (i = 0; i < DOME_SIDES; i++) {
        angle = i * 0x1000 / DOME_SIDES;
        g_MagicDomeWork->inner[i].vx = rcos(angle) * 800 >> 12;
        g_MagicDomeWork->inner[i].vy = 0;
        g_MagicDomeWork->inner[i].vz = rsin(angle) * 800 >> 12;
        g_MagicDomeWork->outer[i].vx = rcos(angle) * 1000 >> 12;
        g_MagicDomeWork->outer[i].vy = 0;
        g_MagicDomeWork->outer[i].vz = rsin(angle) * 1000 >> 12;
    }
    ot = &g_cDb->ot[1];
    BattleAddDrawModePrim(ot, SUBTRACT);
    wall = g_MagicPrimBuffer;
    for (i = 0; i < DOME_SIDES / 2; i++) {
        depth = g_MagicDomeWork->depth =
            RotAverage4(&g_MagicDomeWork->outer[i], &g_MagicDomeWork->outer[i + 1], &g_MagicDomeWork->inner[i],
                        &g_MagicDomeWork->inner[i + 1], (long*)&wall->x0, (long*)&wall->x1, (long*)&wall->x2,
                        (long*)&wall->x3, &g_MagicDomeWork->p, &g_MagicDomeWork->flag);
        if (!(g_MagicDomeWork->flag & OFF_SCREEN)) {
            depthOt = &g_cDb->ot[depth >> 2];
            BattleAddDrawModePrim(depthOt, SUBTRACT);
            wall->tag = 8 << 24;
            *(u32*)&wall->r0 = *(u32*)&wall->r1 = color | G4_CODE;
            *(u32*)&wall->r2 = *(u32*)&wall->r3 = 0;
            AddPrim(depthOt, wall);
            side = (POLY_F4*)(wall + 1);
            SET_SIDE(side);
            side->x0 = side->x2 = wall->x0;
            side->x1 = side->x3 = wall->x1;
            side->y0 = side->y1 = 0;
            side->y2 = wall->y0;
            side->y3 = wall->y1;
            AddPrim(depthOt, side);
            BattleAddDrawModePrim(depthOt, ADD);
            if (i == 0) {
                side++;
                SET_SIDE(side);
                side->x0 = side->x2 = wall->x0;
                side->x1 = side->x3 = SCREEN_WIDTH;
                side->y0 = side->y1 = 0;
                side->y2 = side->y3 = wall->y0;
                AddPrim(ot, side);
                side++;
                SET_SIDE(side);
                side->x0 = wall->x0;
                side->x1 = side->x3 = SCREEN_WIDTH;
                side->x2 = wall->x2;
                side->y0 = side->y1 = wall->y0;
                side->y2 = side->y3 = wall->y2;
                AddPrim(ot, side);
            } else if (i == DOME_SIDES / 2 - 1) {
                side++;
                SET_SIDE(side);
                side->x0 = side->x2 = 0;
                side->x1 = side->x3 = wall->x1;
                side->y0 = side->y1 = 0;
                side->y2 = side->y3 = wall->y1;
                AddPrim(ot, side);
                side++;
                SET_SIDE(side);
                side->x0 = side->x2 = 0;
                side->x1 = wall->x1;
                side->x3 = wall->x3;
                side->y0 = side->y1 = wall->y1;
                side->y2 = side->y3 = wall->y3;
                AddPrim(ot, side);
            }
            wall = (POLY_G4*)(side + 1);
        }
    }
    for (i = DOME_SIDES / 2; i < DOME_SIDES; i++) {
        g_MagicDomeWork->depth = RotAverage4(
            &g_MagicDomeWork->inner[i], &g_MagicDomeWork->inner[(i + 1) % DOME_SIDES], &g_MagicDomeWork->outer[i],
            &g_MagicDomeWork->outer[(i + 1) % DOME_SIDES], (long*)&wall->x0, (long*)&wall->x1, (long*)&wall->x2,
            (long*)&wall->x3, &g_MagicDomeWork->p, &g_MagicDomeWork->flag);
        if (!(g_MagicDomeWork->flag & OFF_SCREEN)) {
            wall->tag = 8 << 24;
            *(u32*)&wall->r0 = *(u32*)&wall->r1 = G4_CODE;
            *(u32*)&wall->r2 = *(u32*)&wall->r3 = color;
            AddPrim(ot, wall);
            side = (POLY_F4*)(wall + 1);
            SET_SIDE(side);
            side->x0 = side->x2 = wall->x2;
            side->x1 = side->x3 = wall->x3;
            side->y0 = wall->y2;
            side->y1 = wall->y3;
            side->y2 = side->y3 = SCREEN_HEIGHT;
            AddPrim(ot, side);
            if (i == DOME_SIDES / 2) {
                side++;
                SET_SIDE(side);
                side->x0 = side->x2 = 0;
                side->x1 = wall->x0;
                side->x3 = wall->x2;
                side->y0 = side->y1 = wall->y0;
                side->y2 = side->y3 = wall->y2;
                AddPrim(ot, side);
                side++;
                SET_SIDE(side);
                side->x0 = side->x2 = 0;
                side->x1 = side->x3 = wall->x2;
                side->y0 = side->y1 = wall->y2;
                side->y2 = side->y3 = SCREEN_HEIGHT;
                AddPrim(ot, side);
            } else if (i == DOME_SIDES - 1) {
                side++;
                SET_SIDE(side);
                side->x0 = wall->x1;
                side->x1 = side->x3 = SCREEN_WIDTH;
                side->x2 = wall->x3;
                side->y0 = side->y1 = wall->y1;
                side->y2 = side->y3 = wall->y3;
                AddPrim(ot, side);
                side++;
                SET_SIDE(side);
                side->x0 = side->x2 = wall->x3;
                side->x1 = side->x3 = SCREEN_WIDTH;
                side->y0 = side->y1 = wall->y3;
                side->y2 = side->y3 = SCREEN_HEIGHT;
                AddPrim(ot, side);
            }
            wall = (POLY_G4*)(side + 1);
        }
    }
    BattleAddDrawModePrim(ot, ADD);
    g_MagicPrimBuffer = wall;
}
