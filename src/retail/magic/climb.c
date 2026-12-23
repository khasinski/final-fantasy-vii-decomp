//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"
#include "climb.h"

#define TRAIL_LIFE 40

extern CVECTOR g_MagicTrailColor;

// The way from b to the point at the given distance from a, on the line through both.
void MagicExtendLine(SVECTOR* a, SVECTOR* b, s32 distance, SVECTOR* out) {
    VECTOR direction;

    direction.vx = b->vx - a->vx;
    direction.vy = b->vy - a->vy;
    direction.vz = b->vz - a->vz;
    VectorNormal(&direction, &direction);
    out->vx = a->vx + (distance * direction.vx >> 12) - b->vx;
    out->vy = a->vy + (distance * direction.vy >> 12) - b->vy;
    out->vz = a->vz + (distance * direction.vz >> 12) - b->vz;
}

// The strip between one edge and the one before, darker where it is older.
void MagicDrawTrail(void) {
    MagicClimbEffect* effect = CURRENT_EFFECT;
    s32 newLevel = ((effect->frame + 1) << 12) / TRAIL_LIFE;
    s32 oldLevel = (effect->frame << 12) / TRAIL_LIFE;
    POLY_G4* prim;
    s32 otz;
    s32 p;
    s32 flag;
    s32 color;

    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    prim = g_MagicPrimBuffer;
    otz = RotAverage4(&effect->edges[-1].hilt, &effect->edges[-1].tip, &effect->edges->hilt, &effect->edges->tip,
                      (s32*)&prim->x0, (s32*)&prim->x1, (s32*)&prim->x2, (s32*)&prim->x3, &p, &flag);
    if (!(flag & GTE_CLIP_FLAGS)) {
        *(u32*)&prim->tag = 0x08000000;
        DpqColor(&g_MagicTrailColor, newLevel, (CVECTOR*)&color);
        *(s32*)&prim->r0 = *(s32*)&prim->r1 = color | 0x3A000000;
        DpqColor(&g_MagicTrailColor, oldLevel, (CVECTOR*)&color);
        *(s32*)&prim->r2 = *(s32*)&prim->r3 = color;
        AddPrim(&g_cDb->ot[otz >> 2], prim);
        g_MagicPrimBuffer = prim + 1;
    }
    if (!g_BattlePaused) {
        effect->frame += 4;
        if (effect->frame >= TRAIL_LIFE) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
