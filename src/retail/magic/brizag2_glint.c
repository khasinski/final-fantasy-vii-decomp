//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 pad0C[10];
} MagicIceEffect;

extern MagicIceEffect g_BattleEffectSlots[];
extern SVECTOR g_BattleCameraPos;

void MagicAddFlare(SVECTOR* from, SVECTOR* to, u8 level);

void MagicDrawFlare(void) {
    SVECTOR angles;
    SVECTOR to;
    MATRIX matrix;
    VECTOR delta;
    MagicIceEffect* effect = CURRENT_EFFECT;
    s32 reach;
    s32 rise;
    s32 frame;
    u8 level;

    delta.vx = g_BattleCameraPos.vx - effect->pos.vx;
    delta.vy = 0;
    delta.vz = g_BattleCameraPos.vz - effect->pos.vz;
    reach = SquareRoot0(VectorNormal(&delta, &delta)) / 3 * 2;
    angles.vx = 0;
    angles.vy = -(effect->frame << 2) - 20;
    angles.vz = 0;
    RotMatrix(&angles, &matrix);
    ApplyMatrixLV(&matrix, &delta, &delta);
    to.vx = effect->pos.vx + ((reach * delta.vx) >> 12);
    rise = effect->frame * 18 - 224;
    to.vy = effect->pos.vy - rise;
    to.vz = effect->pos.vz + ((reach * delta.vz) >> 12);
    frame = effect->frame;
    if (frame < 6) {
        level = frame * 21;
    } else if (frame >= 10) {
        level = 0x80 - (frame - 10) * 16;
    } else {
        level = 0x80;
    }
    MagicAddFlare(&effect->pos, &to, level);
    if (effect->frame >= 18) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->frame++;
    }
}
