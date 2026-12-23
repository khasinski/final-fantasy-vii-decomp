//! PSYQ=3.3 CC1=2.6.3
#include "pink_beam.h"

extern SpriteRenderDesc g_MagicSparkSprite;

MagicSpark* MagicNewSpark(void) {
    s16 i;

    for (i = 0; i < SPARK_COUNT; i++) {
        if (g_MagicSparks[i].active == 0) {
            g_MagicSparks[i].active = 1;
            g_MagicSparks[i].frame = 0;
            return &g_MagicSparks[i];
        }
    }
    return NULL;
}

// The sparks fly along the beam while they circle closer and closer around it.
void MagicDrawSparks(MagicBeamEffect* effect) {
    SVECTOR rotation;
    SVECTOR pos;
    MATRIX matrix;
    s32 flag;
    s16 level;
    s16 i;

    rotation.vx = rotation.vz = 0;
    rotation.vy = effect->angle;
    RotMatrixYXZ(&rotation, &matrix);
    matrix.t[0] = matrix.t[1] = matrix.t[2] = 0;
    for (i = 0; i < SPARK_COUNT; i++) {
        if (g_MagicSparks[i].active != 0) {
            pos.vx = (rcos(g_MagicSparks[i].angle) * g_MagicSparks[i].radius * g_MagicSparks[i].frame / 20 *
                      (effect->growth + 0x100)) >> 20;
            pos.vy = (rsin(g_MagicSparks[i].angle) * g_MagicSparks[i].radius * g_MagicSparks[i].frame / 20 *
                      (effect->growth + 0x100)) >> 20;
            pos.vz = 0;
            SetRotMatrix(&matrix);
            SetTransMatrix(&matrix);
            RotTransSV(&pos, &pos, &flag);
            pos.vx += effect->pos.vx + effect->rotation.vx * g_MagicSparks[i].frame;
            pos.vy += effect->pos.vy + effect->rotation.vy * g_MagicSparks[i].frame;
            pos.vz += effect->pos.vz + effect->rotation.vz * g_MagicSparks[i].frame;
            level = g_MagicSparks[i].frame >= 17 ? 25 - g_MagicSparks[i].frame : 8;
            BattleSetBillboardMatrix(&pos, (s16)(g_MagicSparks[i].frame * 0x40 + 0x800), 0);
            g_MagicSparkSprite.color.r = g_MagicSparkSprite.color.g = g_MagicSparkSprite.color.b = level << 4;
            g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicSparkSprite, g_cDb->ot, 12, g_MagicPrimBuffer);
        }
    }
}
