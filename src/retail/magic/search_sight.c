//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

#ifndef SIGHT_SEKIKA
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR targetPos; // of a beam: its yaw is in vy
    s16 scale;
    s16 index;
    s16 target;
    s16 pad1A;
    s16 length;
    s16 pad1E;
} MagicSightEffect;

#define BEAM_WIDTH(index) (!((index) & 1) ? 0x1400 : 0x1E00)
#define SPARK_START(spark) // the spark has no phases
#endif

extern MagicSightEffect g_BattleEffectSlots[];
extern MATRIX g_MagicBeamBasis;
extern s16 g_MagicBeamLevel;
extern ModelRenderDesc g_MagicBeam;
extern u_long g_MagicBeamModel[];
extern u_long g_MagicBeamWideModel[];

void MulMatrix0(MATRIX* a, MATRIX* b, MATRIX* out);

// One beam: two of them end in a spark where they point. Declared to return a value, but never does.
s32 MagicDrawSight(void) {
    MATRIX matrix;
    MATRIX unused;
    SVECTOR rotation;
    SVECTOR sparkRotation;
    SVECTOR tip;
    VECTOR scale;
    s32 flag;
    MagicSightEffect* effect = CURRENT_EFFECT;
    MagicSightEffect* spark;
    s16 side = (effect->index >> 1) * 2 - 1;

    sparkRotation.vx = rotation.vx = rsin(effect->frame << 8) / 40 * side;
    sparkRotation.vy = rotation.vy = (rsin(effect->frame << 7) >> 5) * side;
    sparkRotation.vz = rotation.vz = 0;
    rotation.vx -= 0x400;
    RotMatrixYXZ(&rotation, &matrix);
    MulMatrix0(&g_MagicBeamBasis, &matrix, &matrix);
    scale.vy = effect->scale;
    scale.vx = scale.vz = BEAM_WIDTH(effect->index);
    ScaleMatrix(&matrix, &scale);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    SetFarColor(0, 0, 0);
    g_MagicBeam.model = !(effect->index & 1) ? g_MagicBeamModel : g_MagicBeamWideModel;
    g_MagicBeam.color = !(effect->index & 1) ? 0x1000 - g_MagicBeamLevel * 32 : 0x1000 - g_MagicBeamLevel * 24;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicBeam, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (!(effect->index & 1)) {
            spark = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawImpact)];
            spark->pos.vx = effect->pos.vx;
            spark->pos.vy = effect->pos.vy;
            spark->pos.vz = effect->pos.vz;
            tip.vx = 0;
            tip.vy = 0;
            tip.vz = effect->length;
            RotMatrixYXZ(&sparkRotation, &matrix);
            MulMatrix0(&g_MagicBeamBasis, &matrix, &matrix);
            matrix.t[0] = spark->pos.vx;
            matrix.t[1] = spark->pos.vy;
            matrix.t[2] = spark->pos.vz;
            SetRotMatrix(&matrix);
            SetTransMatrix(&matrix);
            RotTransSV(&tip, &spark->pos, &flag);
            spark->targetPos.vx = 0;
            spark->targetPos.vy = effect->targetPos.vy;
            spark->targetPos.vz = 0;
            SPARK_START(spark);
        }
        if (effect->frame < 8) {
            g_MagicBeamLevel++;
        }
        if (effect->frame >= 25) {
            g_MagicBeamLevel--;
        }
        if (++effect->frame == 32) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
