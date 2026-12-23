//! PSYQ=3.5
#include "ifleet.h"

#define COCOON_VERTICES 202
#define FRAMES_PER_SHAPE 4

extern IfleetEffect g_BattleEffectSlots[];
extern SVECTOR g_MagicCocoonVertices[COCOON_VERTICES]; // of the model that is drawn
extern SVECTOR* g_MagicCocoonShapes[9];                // what it turns into, one after another
extern SVECTOR* g_MagicCocoonSteps;                    // how far each vertex moves in a frame
extern ModelRenderDesc g_MagicCocoon;
extern ModelRenderDesc g_MagicCocoonGlow;
extern MATRIX g_MagicCocoonMat;

// A yellow spark that slows down.
void MagicDrawIfleetSpark(void) {
    TILE* prim = g_BattlePrim;
    IfleetEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    long p;
    long flag;
    s32 otz;

    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    otz = RotTransPers(&slot->pos, (long*)&prim->x0, &p, &flag);
    if ((u16)prim->x0 < 320 && (u16)prim->y0 < 166) {
        if (!(flag & 0x60000)) {
            SetTile(prim);
            prim->r0 = 255;
            prim->g0 = rand();
            prim->b0 = 0;
            prim->w = 2;
            prim->h = 2;
            AddPrim(&g_cDb->ot[otz >> 2], prim);
            g_BattlePrim = prim + 1;
        }
        if (g_BattlePaused) {
            return;
        }
        slot->pos.vx += slot->velocity.vx;
        slot->pos.vy += slot->velocity.vy;
        slot->pos.vz += slot->velocity.vz;
        slot->velocity.vx = slot->velocity.vx * 7 >> 3;
        slot->velocity.vy = slot->velocity.vy * 7 >> 3;
        slot->velocity.vz = slot->velocity.vz * 7 >> 3;
        if (--slot->frame != 0) {
            return;
        }
    }
    slot->state = -1;
}

// The ball of fire that Ifrit comes out of. It grows and changes its shape.
void MagicDrawIfleetCocoon(void) {
    IfleetEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    MATRIX* scratch = (MATRIX*)0x1F800000;
    s32 frame = slot->frame;
    SVECTOR* shape;
    SVECTOR* vertex;
    s32 i;

    if (frame < 10) {
        g_MagicCocoonMat.m[0][0] = g_MagicCocoonMat.m[1][1] = g_MagicCocoonMat.m[2][2] = (frame << 12) / 10;
    } else {
        frame -= 10;
        if (frame < 30) {
            g_MagicCocoonMat.m[0][0] = g_MagicCocoonMat.m[1][1] = g_MagicCocoonMat.m[2][2] = 0x1000;
        } else {
            slot->state = -1;
            return;
        }
    }
    CompMatrix(&g_MagicPlace, &g_MagicCocoonMat, scratch);
    CompMatrix(&g_BattleWorldView.m, scratch, scratch);
    SetRotMatrix(scratch);
    SetTransMatrix(scratch);
    g_BattlePrim = BattleModelAddPrims(&g_MagicCocoon, g_cDb->ot, 12, g_BattlePrim);
    g_BattlePrim = BattleModelAddPrims(&g_MagicCocoonGlow, &g_cDb->ot[0xFFF], 0, g_BattlePrim);
    BattleAddDrawModePrim((u_long*)&g_cDb->ot[0xFFF], 0x40);
    if (!g_BattlePaused) {
        frame = slot->frame;
        if (frame < 36) {
            if (frame % FRAMES_PER_SHAPE == 0) {
                shape = g_MagicCocoonShapes[frame / FRAMES_PER_SHAPE];
                vertex = g_MagicCocoonVertices;
                for (i = 0; i < COCOON_VERTICES; i++) {
                    g_MagicCocoonSteps[i].vx = (shape->vx - vertex->vx) / FRAMES_PER_SHAPE;
                    g_MagicCocoonSteps[i].vy = (shape->vy - vertex->vy) / FRAMES_PER_SHAPE;
                    g_MagicCocoonSteps[i].vz = (shape->vz - vertex->vz) / FRAMES_PER_SHAPE;
                    shape++;
                    vertex++;
                }
            }
            vertex = g_MagicCocoonVertices;
            for (i = 0; i < COCOON_VERTICES; i++) {
                vertex->vx += g_MagicCocoonSteps[i].vx;
                vertex->vy += g_MagicCocoonSteps[i].vy;
                vertex->vz += g_MagicCocoonSteps[i].vz;
                vertex++;
            }
        }
        slot->frame++;
    }
}
