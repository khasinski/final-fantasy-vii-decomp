//! PSYQ=3.3 CC1=2.6.3

#include "effect.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    u8 pad[12];
} MagicSparkEffect;

extern MagicSparkEffect g_BattleEffectSlots[];

// A single flickering pixel thrown off by the comet.
void MagicDrawSpark(void) {
    MagicSparkEffect* effect = CURRENT_EFFECT;
    TILE_1* tile = g_MagicPrimBuffer;
    s32 depthCue;
    s32 flag;
    s32 otz;

    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    otz = RotTransPers(&effect->pos, (s32*)&tile->x0, &depthCue, &flag);
    if (!(flag & GTE_CLIP_FLAGS)) {
        SetTile1(tile);
        tile->r0 = 255;
        tile->g0 = rand();
        tile->b0 = 0;
        AddPrim(&g_cDb->ot[otz >> 2], tile);
        g_MagicPrimBuffer = tile + 1;
    }
    if (!g_BattlePaused) {
        if (effect->frame < 6) {
            effect->pos.vx += effect->velocity.vx;
            effect->pos.vy += effect->velocity.vy;
            effect->pos.vz += effect->velocity.vz;
        }
        if (++effect->frame >= 8) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
