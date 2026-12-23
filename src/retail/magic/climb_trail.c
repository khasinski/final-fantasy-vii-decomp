//! PSYQ=3.3 CC1=2.6.3
#include "climb.h"

#define SWING_FRAMES 15
#define EDGES_PER_FRAME 4
#define BLADE_LENGTH 1000 // from the far end of the blade to where the trail starts

// Scratchpad work area
typedef struct {
    MagicBladeEdge last;
    MagicBladeEdge edge;
    SVECTOR extra;
    VECTOR hilt;
    VECTOR tip;
    MATRIX matrix;
    s32 flag;
} MagicTrailWork;

extern SVECTOR g_MagicBladeEnds[2];
extern MagicTrailWork* g_MagicTrailWork;
extern MagicBladeEdge g_MagicTrail[];

// Adds four edges a frame between the last place of the blade and the present one.
void MagicUpdateTrail(void) {
    MagicClimbEffect* effect = CURRENT_EFFECT;
    MagicClimbEffect* child;
    s32 t;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    BattleComputeRelativeMatrix(&g_BattleWorldView.m, &g_BattleWeaponModels[g_MagicCaster].bones[0].m,
                                &g_MagicTrailWork->matrix);
    SetRotMatrix(&g_MagicTrailWork->matrix);
    SetTransMatrix(&g_MagicTrailWork->matrix);
    RotTrans(&g_MagicBladeEnds[0], &g_MagicTrailWork->hilt, &g_MagicTrailWork->flag);
    RotTrans(&g_MagicBladeEnds[1], &g_MagicTrailWork->tip, &g_MagicTrailWork->flag);
    if (effect->startFrame != 0) {
        g_MagicTrailWork->last.hilt = g_MagicTrail[effect->startFrame - 1].hilt;
        g_MagicTrailWork->last.tip = g_MagicTrail[effect->startFrame - 1].tip;
        for (i = 1; i <= EDGES_PER_FRAME; i++) {
            t = (i << 12) / EDGES_PER_FRAME;
            g_MagicTrailWork->edge.hilt.vx =
                (t * g_MagicTrailWork->hilt.vx + g_MagicTrailWork->last.hilt.vx * (0x1000 - t)) >> 12;
            g_MagicTrailWork->edge.hilt.vy =
                (t * g_MagicTrailWork->hilt.vy + g_MagicTrailWork->last.hilt.vy * (0x1000 - t)) >> 12;
            g_MagicTrailWork->edge.hilt.vz =
                (t * g_MagicTrailWork->hilt.vz + g_MagicTrailWork->last.hilt.vz * (0x1000 - t)) >> 12;
            g_MagicTrailWork->edge.tip.vx =
                (t * g_MagicTrailWork->tip.vx + g_MagicTrailWork->last.tip.vx * (0x1000 - t)) >> 12;
            g_MagicTrailWork->edge.tip.vy =
                (t * g_MagicTrailWork->tip.vy + g_MagicTrailWork->last.tip.vy * (0x1000 - t)) >> 12;
            g_MagicTrailWork->edge.tip.vz =
                (t * g_MagicTrailWork->tip.vz + g_MagicTrailWork->last.tip.vz * (0x1000 - t)) >> 12;
            MagicExtendLine(&g_MagicTrailWork->edge.hilt, &g_MagicTrailWork->edge.tip, BLADE_LENGTH,
                            &g_MagicTrailWork->extra);
            g_MagicTrail[effect->startFrame].hilt.vx = g_MagicTrailWork->edge.hilt.vx + g_MagicTrailWork->extra.vx;
            g_MagicTrail[effect->startFrame].hilt.vy = g_MagicTrailWork->edge.hilt.vy + g_MagicTrailWork->extra.vy;
            g_MagicTrail[effect->startFrame].hilt.vz = g_MagicTrailWork->edge.hilt.vz + g_MagicTrailWork->extra.vz;
            g_MagicTrail[effect->startFrame].tip.vx = g_MagicTrailWork->edge.tip.vx + g_MagicTrailWork->extra.vx * 2;
            g_MagicTrail[effect->startFrame].tip.vy = g_MagicTrailWork->edge.tip.vy + g_MagicTrailWork->extra.vy * 2;
            g_MagicTrail[effect->startFrame].tip.vz = g_MagicTrailWork->edge.tip.vz + g_MagicTrailWork->extra.vz * 2;
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawTrail)];
            child->startFrame = effect->frame * EDGES_PER_FRAME + i - 1;
            child->frame = EDGES_PER_FRAME - i;
            child->edges = &g_MagicTrail[effect->startFrame];
            effect->startFrame++;
        }
    } else {
        g_MagicTrail[effect->startFrame].hilt.vx = g_MagicTrailWork->hilt.vx;
        g_MagicTrail[effect->startFrame].hilt.vy = g_MagicTrailWork->hilt.vy;
        g_MagicTrail[effect->startFrame].hilt.vz = g_MagicTrailWork->hilt.vz;
        g_MagicTrail[effect->startFrame].tip.vx = g_MagicTrailWork->tip.vx;
        g_MagicTrail[effect->startFrame].tip.vy = g_MagicTrailWork->tip.vy;
        g_MagicTrail[effect->startFrame].tip.vz = g_MagicTrailWork->tip.vz;
        effect->startFrame++;
    }
    if (++effect->frame >= SWING_FRAMES) {
        effect->startFrame = EFFECT_DONE;
    }
}
