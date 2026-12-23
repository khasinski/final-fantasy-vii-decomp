//! PSYQ=3.3 CC1=2.6.3
#include "kafun.h"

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
    g_MagicMist.color.r = g_MagicMist.color.g = g_MagicMist.color.b = effect->level * 12;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicMist, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->pos.vx += effect->angle;
        effect->pos.vy += effect->angle;
        if (effect->frame < CLOUD_FADE_IN) {
            effect->level++;
        }
        if (effect->frame >= CLOUD_FADE_OUT) {
            effect->level--;
        }
        if (++effect->frame == CLOUD_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

MagicPollen* MagicAddPollen(void) {
    s16 i;

    for (i = 0; i < POLLEN_COUNT; i++) {
        if (!g_MagicPollen[i].active) {
            g_MagicPollen[i].active = 1;
            g_MagicPollen[i].frame = 0;
            return &g_MagicPollen[i];
        }
    }
    return NULL;
}
