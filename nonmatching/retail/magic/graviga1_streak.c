//! PSYQ=3.3 CC1=2.6.3
// graviga1 0x7d8. A readable sketch, not compared yet. RotTransPers3 has no confirmed address in JP.
#include "graviga1.h"
#include "model_prims.h"

// A streak grows from its start in two frames, then its start catches up.
void MagicDrawStreak(MagicStreak* streak) {
    SVECTOR* points = (SVECTOR*)0x1F800000;
    SVECTOR* side = (SVECTOR*)0x1F800010;
    POLY_G4* prim;
    s32 frame;
    s32 otz;
    s32 p;
    s32 flag;

    points[0].vx = streak->start.vx;
    points[0].vy = streak->start.vy;
    points[0].vz = 0;
    points[1].vx = streak->end.vx;
    points[1].vy = streak->end.vy;
    points[1].vz = 0;
    side->vx = streak->end.vx - streak->start.vx;
    side->vy = streak->end.vy - streak->start.vy;
    side->vz = 0;
    frame = streak->frame;
    if (frame < 2) {
        points[1].vx = streak->start.vx + side->vx * frame / 2;
        points[1].vy = streak->start.vy + side->vy * frame / 2;
    } else if ((frame -= 2) < 2) {
        points[0].vx = streak->start.vx + side->vx * frame / 2;
        points[0].vy = streak->start.vy + side->vy * frame / 2;
    } else {
        streak->startFrame = EFFECT_DONE;
        return;
    }
    prim = g_MagicPrimBuffer;
    otz = RotTransPers3(&points[0], &points[1], &points[1], (s32*)&prim->x1, (s32*)&prim->x2, (s32*)&prim->x2, &p,
                        &flag);
    if (!(flag & MODEL_CLIP_FLAGS)) {
        prim->tag = 8 << 24;
        PRIM_WORD(prim->r0) = PRIM_WORD(prim->r1) = PRIM_WORD(prim->r3) = 0x3A000000;
        PRIM_WORD(prim->r2) = 0x3A606060;
        prim->x0 = prim->x2 + streak->startSide.vx;
        prim->y0 = prim->y2 + streak->startSide.vy;
        prim->x3 = prim->x2 + streak->endSide.vx;
        prim->y3 = prim->y2 + streak->endSide.vy;
        AddPrim(&g_cDb->ot[otz >> 2], prim);
        g_MagicPrimBuffer = prim + 1;
    }
    if (!g_BattlePaused) {
        streak->frame++;
    }
}
