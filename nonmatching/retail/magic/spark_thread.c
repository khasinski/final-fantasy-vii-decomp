//! PSYQ=3.3 CC1=2.6.3
// SPARK 0x700 (824 bytes). Nothing confirmed calls RotAverage3, so its address is unknown.
#include "spark.h"

// A line that wanders about the axis from the source.
void MagicDrawThread(void) {
    MagicSparkEffect* effect = CURRENT_EFFECT;
    SVECTOR end;
    VECTOR axis;
    MATRIX matrix;
    long p;
    long flag;
    POLY_G3* prim;
    s32 otz;
    s32 value;

    end = effect->pos;
    value = effect->size;
    end.vx += (value * effect->velocity.vx) >> 12;
    end.vy += (value * effect->velocity.vy) >> 12;
    end.vz += (value * effect->velocity.vz) >> 12;
    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    prim = g_MagicPrimBuffer;
    otz = RotAverage3(&g_MagicSourcePos, &end, &effect->pos, (long*)&prim->x0, (long*)&prim->x1, (long*)&prim->x2, &p,
                      &flag);
    if (otz > 0) {
        setPolyG3(prim);
        *(u32*)&prim->r0 = 0xA0A0A0;
        *(u32*)&prim->r1 = *(u32*)&prim->r2 = 0x040404;
        setcode(prim, 0x30);
        setSemiTrans(prim, 1);
        addPrim(&g_cDb->ot[otz >> 2], prim);
        prim++;
    }
    g_MagicPrimBuffer = prim;
    if (effect->frame >= effect->step) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        if (effect->frame < effect->step >> 1) {
            effect->size += effect->growth;
        } else {
            effect->size -= effect->growth;
        }
        axis.vx = effect->pos.vx - g_MagicSourcePos.vx;
        axis.vy = effect->pos.vy - g_MagicSourcePos.vy;
        axis.vz = effect->pos.vz - g_MagicSourcePos.vz;
        VectorNormal(&axis, &axis);
        value = effect->pos.pad;
        effect->pos.vx += (value * effect->velocity.vx) >> 12;
        effect->pos.vy += (value * effect->velocity.vy) >> 12;
        effect->pos.vz += (value * effect->velocity.vz) >> 12;
        MagicRotateAboutAxis(rand() % 50 + 24, &matrix, &axis);
        ApplyMatrixSV(&matrix, &effect->velocity, &effect->velocity);
        effect->frame++;
    }
}
