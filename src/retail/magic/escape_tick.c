//! PSYQ=3.3 CC1=2.6.3
#include "escape.h"

typedef struct {
    s16 state;
    s16 frame;
    s16 pad4[14];
} EscapeEffect;

// The renderer's variables, in the scratchpad.
typedef struct {
    SVECTOR corners[4];
    SVECTOR middle;
    MATRIX matrix;
} EscapeWork;

extern EscapeEffect g_BattleEffectSlots[];

// The picture swells in rings, then its tiles fly apart.
void MagicEscapeTick(void) {
    EscapeWork* work = (EscapeWork*)0x1F800000;
    MATRIX* matrix = &work->matrix;
    EscapeEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    long p;
    long flag;
    s32 frame;
    s32 depth;
    s32 scale;
    s32 left;
    s32 top;
    s32 x;
    s32 i;

    frame = effect->frame;
    if (frame < 30) {
        g_MagicEscapeWave += 24;
        for (i = 0; i < 22; i++) {
            for (x = 0; x < 41; x++) {
                left = x * 8 - 160;
                top = i * 8 - 120;
                scale = rsin(g_MagicEscapeGrid[i][x].distance * 100 - frame * 500);
                scale = ((scale * g_MagicEscapeWave) >> 12) + 0x1000;
                scale += g_MagicEscapeWave;
                g_MagicEscapeGrid[i][x].pos.vx = ((left * scale) >> 12) + 160;
                g_MagicEscapeGrid[i][x].pos.vy = ((top * scale) >> 12) + 120;
            }
        }
        for (i = 0; i < TILE_COUNT; i++) {
            *(DVECTOR*)&g_MagicEscapeTiles[i].poly[g_MagicEscapeBuffer].x0 = g_MagicEscapeTiles[i].v[0]->pos;
            *(DVECTOR*)&g_MagicEscapeTiles[i].poly[g_MagicEscapeBuffer].x1 = g_MagicEscapeTiles[i].v[1]->pos;
            *(DVECTOR*)&g_MagicEscapeTiles[i].poly[g_MagicEscapeBuffer].x2 = g_MagicEscapeTiles[i].v[2]->pos;
            *(DVECTOR*)&g_MagicEscapeTiles[i].poly[g_MagicEscapeBuffer].x3 = g_MagicEscapeTiles[i].v[3]->pos;
        }
    } else if ((frame -= 30) < 30) {
        depth = ReadGeomScreen() * 4;
        for (i = 0; i < TILE_COUNT; i++) {
            work->corners[0].vx = g_MagicEscapeTiles[i].v[0]->pos.vx - 160;
            work->corners[0].vy = g_MagicEscapeTiles[i].v[0]->pos.vy - 120;
            work->corners[0].vz = 0;
            work->corners[1].vx = g_MagicEscapeTiles[i].v[1]->pos.vx - 160;
            work->corners[1].vy = g_MagicEscapeTiles[i].v[1]->pos.vy - 120;
            work->corners[1].vz = 0;
            work->corners[2].vx = g_MagicEscapeTiles[i].v[2]->pos.vx - 160;
            work->corners[2].vy = g_MagicEscapeTiles[i].v[2]->pos.vy - 120;
            work->corners[2].vz = 0;
            work->corners[3].vx = g_MagicEscapeTiles[i].v[3]->pos.vx - 160;
            work->corners[3].vy = g_MagicEscapeTiles[i].v[3]->pos.vy - 120;
            work->corners[3].vz = 0;
            work->middle.vx =
                (work->corners[0].vx + work->corners[1].vx + work->corners[2].vx + work->corners[3].vx) >> 2;
            work->middle.vy =
                (work->corners[0].vy + work->corners[1].vy + work->corners[2].vy + work->corners[3].vy) >> 2;
            work->corners[0].vx -= work->middle.vx;
            work->corners[0].vy -= work->middle.vy;
            work->corners[1].vx -= work->middle.vx;
            work->corners[1].vy -= work->middle.vy;
            work->corners[2].vx -= work->middle.vx;
            work->corners[2].vy -= work->middle.vy;
            work->corners[3].vx -= work->middle.vx;
            work->corners[3].vy -= work->middle.vy;
            g_MagicEscapeTiles[i].pos.vx += g_MagicEscapeTiles[i].vel.vx;
            g_MagicEscapeTiles[i].pos.vy += g_MagicEscapeTiles[i].vel.vy;
            g_MagicEscapeTiles[i].pos.vz += g_MagicEscapeTiles[i].vel.vz;
            g_MagicEscapeTiles[i].vel.vz -= g_MagicEscapeTiles[i].vel.vz >> 4;
            g_MagicEscapeTiles[i].vel.vy += 4;
            RotMatrixYXZ(&g_MagicEscapeTiles[i].rot, matrix);
            ScaleMatrix(matrix, &g_MagicEscapeScale);
            matrix->t[0] = work->middle.vx * 4 + g_MagicEscapeTiles[i].pos.vx;
            matrix->t[1] = work->middle.vy * 4 + g_MagicEscapeTiles[i].pos.vy;
            matrix->t[2] = depth + g_MagicEscapeTiles[i].pos.vz;
            SetRotMatrix(matrix);
            SetTransMatrix(matrix);
            RotTransPers4(&work->corners[0], &work->corners[1], &work->corners[2], &work->corners[3],
                          (long*)&g_MagicEscapeTiles[i].poly[g_MagicEscapeBuffer].x0,
                          (long*)&g_MagicEscapeTiles[i].poly[g_MagicEscapeBuffer].x1,
                          (long*)&g_MagicEscapeTiles[i].poly[g_MagicEscapeBuffer].x2,
                          (long*)&g_MagicEscapeTiles[i].poly[g_MagicEscapeBuffer].x3, &p, &flag);
            g_MagicEscapeTiles[i].rot.vx += g_MagicEscapeTiles[i].rotVel.vx;
            g_MagicEscapeTiles[i].rot.vy += g_MagicEscapeTiles[i].rotVel.vy;
            g_MagicEscapeTiles[i].rot.vz += g_MagicEscapeTiles[i].rotVel.vz;
        }
    } else if ((frame -= 30) >= 5) {
        effect->state = EFFECT_DONE;
        return;
    } else {
        // Both parts above share the drawing, the last frames only wait. With the call in both parts GCC keeps it in
        // front of this branch, and the original has it behind.
        goto drawn;
    }
    AddPrims(&g_cDb->ot[4101], &g_MagicEscapeTiles[0].poly[g_MagicEscapeBuffer],
             &g_MagicEscapeTiles[TILE_COUNT - 1].poly[g_MagicEscapeBuffer]);
drawn:
    g_MagicEscapeBuffer ^= 1;
    effect->frame++;
}
