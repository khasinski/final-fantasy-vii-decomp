//! PSYQ=3.3 CC1=2.6.3
#include "pink.h"

#ifndef BEAM_GROWTH
#define BEAM_GROWTH 10
#define BEAM_RANDOM_ANGLE() (rand() & 0xFFF)
#endif

extern u16 g_MagicBeamLevel;
extern VECTOR g_MagicBeamScale;
extern ModelRenderDesc g_MagicBeam;

MagicSpark* MagicNewSpark(void);
void MagicDrawSparks(MagicBeamEffect* effect);

// The sparks around the beam: new ones appear while it is there, all of them circle it.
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
    if (effect->frame > 0 && effect->frame < SPARK_SPAWN_FRAMES) {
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
            if (++g_MagicSparks[i].frame == SPARK_FRAMES) {
                g_MagicSparks[i].active = 0;
            }
        }
    }
    if (++effect->frame > SPARK_SPAWN_FRAMES && count == 0) {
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
        if (effect->frame < BEAM_FADE_FRAMES) {
            g_MagicBeamLevel++;
        }
        if (effect->frame >= BEAM_OUT_FRAME) {
            g_MagicBeamLevel--;
        }
        if (++effect->frame == BEAM_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
