//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#ifndef BEAM_GROWTH
#define BEAM_GROWTH 10
#define BEAM_RANDOM_ANGLE() (rand() & 0xFFF)
#endif
#define SPARK_COUNT 200
#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 active;
    s16 radius;
    s16 angle;
    s16 frame;
} MagicSpark;

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR rotation;
    s16 angle;
    s16 pad16;
    s16 length;
    s16 growth;
    s16 pad1C[2];
} MagicBeamEffect;

extern MagicBeamEffect g_BattleEffectSlots[];
extern MagicSpark g_MagicSparks[SPARK_COUNT];
extern u16 g_MagicBeamLevel;
extern VECTOR g_MagicBeamScale;
extern ModelRenderDesc g_MagicBeam;

MagicSpark* MagicNewSpark(void);
void MagicDrawSparks(MagicBeamEffect* effect);

void MagicUpdateSparks(void) {
    MagicBeamEffect* effect = CURRENT_EFFECT;
    MagicSpark* spark;
    s16 count;
    s16 i;

    MagicDrawSparks(effect);
    if (g_BattlePaused) {
        return;
    }
    effect->growth += BEAM_GROWTH;
    if (effect->frame > 0 && effect->frame < 25) {
        for (i = 0; i < 4; i++) {
            spark = MagicNewSpark();
            if (spark != NULL) {
                spark->radius = rand() % 800;
                spark->angle = BEAM_RANDOM_ANGLE();
            }
        }
    }
    for (i = 0, count = 0; i < SPARK_COUNT; i++) {
        if (g_MagicSparks[i].active != 0) {
            count++;
            g_MagicSparks[i].angle -= 0x80;
            if (++g_MagicSparks[i].frame == 25) {
                g_MagicSparks[i].active = 0;
            }
        }
    }
    if (++effect->frame > 25 && count == 0) {
        effect->startFrame = EFFECT_DONE;
    }
}

// Turns about its axis and gets thicker.
void MagicDrawBeam(void) {
    MATRIX matrix;
    MATRIX view;
    MagicBeamEffect* effect = CURRENT_EFFECT;

    effect->rotation.vx = -effect->frame << 7;
    RotMatrixYXZ(&effect->rotation, &matrix);
    g_MagicBeamScale.vy = effect->length;
    g_MagicBeamScale.vx = g_MagicBeamScale.vz = (effect->growth + 0x100) * 26;
    ScaleMatrix(&matrix, &g_MagicBeamScale);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    g_MagicBeam.color = g_MagicBeamLevel * 16;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicBeam, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->growth += BEAM_GROWTH;
        if (effect->frame < 8) {
            g_MagicBeamLevel++;
        }
        if (effect->frame >= 38) {
            g_MagicBeamLevel--;
        }
        if (++effect->frame == 45) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
