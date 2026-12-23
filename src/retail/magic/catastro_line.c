//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define GROW_FRAMES 3
#define SHRINK_FRAMES 3

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR start;
    SVECTOR end;
    s16 pad[6];
} CatastroLineSlot;

typedef struct {
    SVECTOR p0;
    SVECTOR p1;
    s32 pad[8];
    s32 otz;
    s32 p;
    s32 flag;
} CatastroLineWork;

extern CatastroLineSlot g_BattleEffectSlots[];
extern CatastroLineWork* g_MagicLineWork;
extern MATRIX g_MagicLineMatrix;

// A white line shoots from its start to its end: the head arrives first, then the tail follows.
void MagicDrawLine(void) {
    CatastroLineSlot* slot = CURRENT_EFFECT;
    s32 frame = slot->frame;
    s32 t;
    LINE_F2* line;

    if (frame < GROW_FRAMES) {
        t = (frame << 12) / GROW_FRAMES;
        g_MagicLineWork->p0.vx = slot->start.vx;
        g_MagicLineWork->p0.vy = slot->start.vy;
        g_MagicLineWork->p0.vz = slot->start.vz;
        g_MagicLineWork->p1.vx = slot->start.vx + (((slot->end.vx - slot->start.vx) * t) >> 12);
        g_MagicLineWork->p1.vy = slot->start.vy + (((slot->end.vy - slot->start.vy) * t) >> 12);
        g_MagicLineWork->p1.vz = slot->start.vz + (((slot->end.vz - slot->start.vz) * t) >> 12);
    } else {
        frame -= GROW_FRAMES;
        if (frame < SHRINK_FRAMES) {
            t = 0x1000 - ((frame << 12) / SHRINK_FRAMES);
            g_MagicLineWork->p0.vx = slot->start.vx + (((slot->end.vx - slot->start.vx) * t) >> 12);
            g_MagicLineWork->p0.vy = slot->start.vy + (((slot->end.vy - slot->start.vy) * t) >> 12);
            g_MagicLineWork->p0.vz = slot->start.vz + (((slot->end.vz - slot->start.vz) * t) >> 12);
            g_MagicLineWork->p1.vx = slot->end.vx;
            g_MagicLineWork->p1.vy = slot->end.vy;
            g_MagicLineWork->p1.vz = slot->end.vz;
        } else {
            slot->startFrame = EFFECT_DONE;
            return;
        }
    }

    line = (LINE_F2*)g_BattlePrim;
    SetRotMatrix(&g_MagicLineMatrix);
    SetTransMatrix(&g_MagicLineMatrix);

    g_MagicLineWork->otz = RotTransPers3(
        &g_MagicLineWork->p0, &g_MagicLineWork->p1, &g_MagicLineWork->p1,
        (long*)&line->x0, (long*)&line->x1, (long*)&line->x1,
        (long*)&g_MagicLineWork->p, (long*)&g_MagicLineWork->flag
    );

    if ((g_MagicLineWork->flag & GTE_CLIP_FLAGS) == 0) {
        line->tag = 0x03000000;
        *(u32*)&line->r0 = 0x40FFFFFF;
        AddPrim(&g_cDb->ot[g_MagicLineWork->otz >> 2], line);
        g_BattlePrim = line + 1;
    }

    if (g_BattlePaused == 0) {
        slot->frame++;
    }
}
