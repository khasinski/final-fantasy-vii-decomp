//! PSYQ=3.3 CC1=2.6.3
#include "catastro.h"
#include "effect_prims.h"

#define GROW_FRAMES 3
#define SHRINK_FRAMES 3

typedef struct {
    SVECTOR p0;
    SVECTOR p1;
    s32 pad[8];
    s32 otz;
    s32 p;
    s32 flag;
} CatastroLineWork;

extern CatastroLineWork* g_MagicLineWork;
extern MATRIX g_MagicBeamView;

// A white line shoots from its start (pos) to its end (velocity): the head arrives first, then the tail follows.
// Nothing starts this.
void MagicDrawLine(void) {
    MagicCatastroEffect* effect = CURRENT_EFFECT;
    s32 frame = effect->frame;
    s32 t;
    LINE_F2* line;

    if (frame < GROW_FRAMES) {
        t = (frame << 12) / GROW_FRAMES;
        g_MagicLineWork->p0.vx = effect->pos.vx;
        g_MagicLineWork->p0.vy = effect->pos.vy;
        g_MagicLineWork->p0.vz = effect->pos.vz;
        g_MagicLineWork->p1.vx = effect->pos.vx + (((effect->velocity.vx - effect->pos.vx) * t) >> 12);
        g_MagicLineWork->p1.vy = effect->pos.vy + (((effect->velocity.vy - effect->pos.vy) * t) >> 12);
        g_MagicLineWork->p1.vz = effect->pos.vz + (((effect->velocity.vz - effect->pos.vz) * t) >> 12);
    } else {
        frame -= GROW_FRAMES;
        if (frame < SHRINK_FRAMES) {
            t = 0x1000 - ((frame << 12) / SHRINK_FRAMES);
            g_MagicLineWork->p0.vx = effect->pos.vx + (((effect->velocity.vx - effect->pos.vx) * t) >> 12);
            g_MagicLineWork->p0.vy = effect->pos.vy + (((effect->velocity.vy - effect->pos.vy) * t) >> 12);
            g_MagicLineWork->p0.vz = effect->pos.vz + (((effect->velocity.vz - effect->pos.vz) * t) >> 12);
            g_MagicLineWork->p1.vx = effect->velocity.vx;
            g_MagicLineWork->p1.vy = effect->velocity.vy;
            g_MagicLineWork->p1.vz = effect->velocity.vz;
        } else {
            effect->startFrame = EFFECT_DONE;
            return;
        }
    }

    line = (LINE_F2*)g_BattlePrim;
    SetRotMatrix(&g_MagicBeamView);
    SetTransMatrix(&g_MagicBeamView);

    g_MagicLineWork->otz = RotTransPers3(
        &g_MagicLineWork->p0, &g_MagicLineWork->p1, &g_MagicLineWork->p1,
        (long*)&line->x0, (long*)&line->x1, (long*)&line->x1,
        (long*)&g_MagicLineWork->p, (long*)&g_MagicLineWork->flag
    );

    if ((g_MagicLineWork->flag & GTE_CLIP_FLAGS) == 0) {
        line->tag = PRIM_LENGTH(3);
        PRIM_WORD(line->r0) = (PRIM_LINE_F2 << 24) | 0xFFFFFF;
        AddPrim(&g_cDb->ot[g_MagicLineWork->otz >> 2], line);
        g_BattlePrim = line + 1;
    }

    if (!g_BattlePaused) {
        effect->frame++;
    }
}
