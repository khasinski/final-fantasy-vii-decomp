//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

typedef struct CatastroLineSlot {
    s16 state;
    s16 frame;
    SVECTOR start;
    SVECTOR end;
    s16 pad[6];
} CatastroLineSlot;

typedef struct CatastroLineWork {
    SVECTOR p0;
    SVECTOR p1;
    s32 pad[8];
    s32 otz;
    s32 p;
    s32 flag;
} CatastroLineWork;

extern CatastroLineSlot g_BattleEffectSlots[];
extern void* g_BattlePrim;
extern CatastroLineWork* g_MagicCatastroLineWork;
extern MATRIX g_MagicCatastroLineMatrix;

void MagicCatastroLine(void) {
    CatastroLineSlot* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 frame = slot->frame;
    s32 t;
    LINE_F2* line;

    if (frame < 3) {
        t = (frame << 12) / 3;
        g_MagicCatastroLineWork->p0.vx = slot->start.vx;
        g_MagicCatastroLineWork->p0.vy = slot->start.vy;
        g_MagicCatastroLineWork->p0.vz = slot->start.vz;
        g_MagicCatastroLineWork->p1.vx = slot->start.vx + (((slot->end.vx - slot->start.vx) * t) >> 12);
        g_MagicCatastroLineWork->p1.vy = slot->start.vy + (((slot->end.vy - slot->start.vy) * t) >> 12);
        g_MagicCatastroLineWork->p1.vz = slot->start.vz + (((slot->end.vz - slot->start.vz) * t) >> 12);
    } else {
        frame -= 3;
        if (frame < 3) {
            t = 0x1000 - ((frame << 12) / 3);
            g_MagicCatastroLineWork->p0.vx = slot->start.vx + (((slot->end.vx - slot->start.vx) * t) >> 12);
            g_MagicCatastroLineWork->p0.vy = slot->start.vy + (((slot->end.vy - slot->start.vy) * t) >> 12);
            g_MagicCatastroLineWork->p0.vz = slot->start.vz + (((slot->end.vz - slot->start.vz) * t) >> 12);
            g_MagicCatastroLineWork->p1.vx = slot->end.vx;
            g_MagicCatastroLineWork->p1.vy = slot->end.vy;
            g_MagicCatastroLineWork->p1.vz = slot->end.vz;
        } else {
            slot->state = -1;
            return;
        }
    }

    line = (LINE_F2*)g_BattlePrim;
    SetRotMatrix(&g_MagicCatastroLineMatrix);
    SetTransMatrix(&g_MagicCatastroLineMatrix);

    g_MagicCatastroLineWork->otz = RotTransPers3(
        &g_MagicCatastroLineWork->p0, &g_MagicCatastroLineWork->p1, &g_MagicCatastroLineWork->p1,
        (long*)&line->x0, (long*)&line->x1, (long*)&line->x1,
        (long*)&g_MagicCatastroLineWork->p, (long*)&g_MagicCatastroLineWork->flag
    );

    if ((g_MagicCatastroLineWork->flag & 0x60000) == 0) {
        line->tag = 0x03000000;
        *(u32*)&line->r0 = 0x40FFFFFF;
        AddPrim(&g_cDb->ot[g_MagicCatastroLineWork->otz >> 2], line);
        g_BattlePrim = line + 1;
    }

    if (g_BattlePaused == 0) {
        slot->frame++;
    }
}
