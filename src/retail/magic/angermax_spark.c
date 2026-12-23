//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    CVECTOR color;
    s16 pad18[4];
} MagicSlashEffect;

// Scratchpad work area of a projection
typedef struct {
    s32 otz;
    s32 p;
    s32 flag;
} MagicProjectWork;

extern MagicSlashEffect g_BattleEffectSlots[];
extern MagicProjectWork* g_MagicProjectWork;

// One glowing pixel: it fades within five frames while it slows down and drops.
void MagicDrawSpark(void) {
    TILE* tile = g_MagicPrimBuffer;
    MagicSlashEffect* effect = CURRENT_EFFECT;

    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    g_MagicProjectWork->otz =
        RotTransPers(&effect->pos, (u_long*)&tile->x0, &g_MagicProjectWork->p, &g_MagicProjectWork->flag);
    if (!(g_MagicProjectWork->flag & 0x60000)) {
        tile->tag = 3 << 24;
        SetFarColor(0, 0, 0);
        DpqColor(&effect->color, (effect->frame << 12) / 5, (CVECTOR*)&tile->r0);
        *(u32*)&tile->w = 0x20002;
        AddPrim(&g_cDb->ot[g_MagicProjectWork->otz >> 2], tile);
        g_MagicPrimBuffer = tile + 1;
    }
    if (!g_BattlePaused) {
        if (++effect->frame >= 5) {
            effect->startFrame = EFFECT_DONE;
            return;
        }
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        effect->velocity.vx = effect->velocity.vx * 7 >> 3;
        effect->velocity.vy = (effect->velocity.vy * 7 >> 3) + 10;
        effect->velocity.vz = effect->velocity.vz * 7 >> 3;
    }
}
