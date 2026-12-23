//! PSYQ=3.3 CC1=2.6.3
// odin1 0x2a60. Matches; not listed because RotTransPers3 has no confirmed address in JP.
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR rotation;
    s16 scale;
    s16 width;
    s16 pad18[4];
} MagicOdinEffect;

extern MagicOdinEffect g_BattleEffectSlots[];
typedef struct MagicParticle {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
} MagicParticle;

typedef struct {
    SVECTOR end;
    s32 pad8[8];
    s32 depth;
    long p;
    long flag;
} MagicRainWork;

extern MagicRainWork* g_MagicRainWork; // in the scratchpad
extern void* g_BattlePrim;
extern MATRIX g_MagicView;

int RotTransPers3(SVECTOR* v0, SVECTOR* v1, SVECTOR* v2, long* sxy0, long* sxy1, long* sxy2, long* p, long* flag);

// A line from where the drop is to where it will be.
void MagicDrawRainDrop(MagicParticle* drop) {
    LINE_G2* line;

    g_MagicRainWork->end.vx = drop->pos.vx + drop->velocity.vx;
    g_MagicRainWork->end.vy = drop->pos.vy + drop->velocity.vy;
    g_MagicRainWork->end.vz = drop->pos.vz + drop->velocity.vz;
    if (g_MagicRainWork->end.vy > 0) {
        drop->startFrame = EFFECT_DONE;
        return;
    }
    SetRotMatrix(&g_MagicView);
    SetTransMatrix(&g_MagicView);
    line = g_BattlePrim;
    g_MagicRainWork->depth = RotTransPers3(
        &drop->pos, &g_MagicRainWork->end, &g_MagicRainWork->end, (long*)&line->x0, (long*)&line->x1, (long*)&line->x1,
        &g_MagicRainWork->p, &g_MagicRainWork->flag);
    if (!(g_MagicRainWork->flag & 0x60000)) {
        line->tag = 0x04000000;
        *(u32*)&line->r0 = 0x52000000;
        *(u32*)&line->r1 = 0x808080;
        AddPrim(&g_cDb->ot[g_MagicRainWork->depth >> 2], line);
        g_BattlePrim = line + 1;
    }
    if (!g_BattlePaused) {
        drop->pos.vy = g_MagicRainWork->end.vy;
        drop->pos.vx = g_MagicRainWork->end.vx;
        drop->pos.vz = g_MagicRainWork->end.vz;
    }
}
