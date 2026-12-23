//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 angle;
    s16 kind;
    s16 scale;
    s16 speed;
    s16 target;
    s16 pad1E;
} MagicPollenEffect;

extern MagicPollenEffect g_BattleEffectSlots[];
typedef struct {
    s16 active;
    s16 radius;
    s16 angle;
    s16 frame;
} MagicPollen;

extern MagicPollen g_MagicPollen[200];
extern MATRIX g_MagicIdentity;
extern SpriteRenderDesc g_MagicMist;

// Drawn in front of the camera, not in the world.
void MagicDrawMist(void) {
    VECTOR scale;
    MATRIX matrix = g_MagicIdentity;
    MagicPollenEffect* effect = CURRENT_EFFECT;

    scale.vx = scale.vy = scale.vz = effect->scale;
    ScaleMatrix(&matrix, &scale);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    g_MagicMist.color.r = g_MagicMist.color.g = g_MagicMist.color.b = effect->kind * 12;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicMist, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->pos.vx += effect->angle;
        effect->pos.vy += effect->angle;
        if (effect->frame < 8) {
            effect->kind++;
        }
        if (effect->frame >= 38) {
            effect->kind--;
        }
        if (++effect->frame == 45) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

MagicPollen* MagicAddPollen(void) {
    s16 i;

    for (i = 0; i < 200; i++) {
        if (!g_MagicPollen[i].active) {
            g_MagicPollen[i].active = 1;
            g_MagicPollen[i].frame = 0;
            return &g_MagicPollen[i];
        }
    }
    return NULL;
}
