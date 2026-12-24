//! PSYQ=3.3 CC1=2.6.3
#include "phoenix.h"
#include "phoenix_work.h"

extern SVECTOR g_MagicWaveAngles;
extern MagicWork* g_MagicWaveWork;
extern SpriteRenderDesc g_MagicWave;

void MagicDrawWave(void) {
    MagicPhoenixEffect* effect = CURRENT_EFFECT;

    RotMatrixYXZ(&g_MagicWaveAngles, &g_MagicWaveWork->matrix);
    g_MagicWaveWork->matrix.t[0] = 0;
    g_MagicWaveWork->matrix.t[1] = -3000;
    g_MagicWaveWork->matrix.t[2] = 0;
    SetRotMatrix(&g_MagicWaveWork->matrix);
    SetTransMatrix(&g_MagicWaveWork->matrix);
    RotTrans(&effect->pos, &g_MagicWaveWork->world, (long*)&g_MagicWaveWork->flag);
    g_MagicWaveWork->point.vx = g_MagicWaveWork->world.vx;
    g_MagicWaveWork->point.vy = g_MagicWaveWork->world.vy;
    g_MagicWaveWork->point.vz = g_MagicWaveWork->world.vz;
    MagicSetSpriteMatrix(&g_MagicWaveWork->point, effect->scale, 0);
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicWave, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
        if (effect->frame >= 30) {
            effect->startFrame = EFFECT_DONE;
        }
        effect->pos.vz += effect->velocity.vz;
    }
}

// Two a frame, out of a ring.
void MagicAddWaves(void) {
    MagicPhoenixEffect* effect = CURRENT_EFFECT;
    MagicPhoenixEffect* wave;
    s32 rate;
    s32 angle;

    if (!g_BattlePaused) {
        for (rate = WITH_FRACTION(2 * ONE_PIECE, effect->frame); rate >= ONE_PIECE; rate -= ONE_PIECE) {
            wave = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawWave)];
            angle = rand() & 0xFFF;
            wave->pos.vx = rsin(angle) * 1800 >> 12;
            wave->pos.vy = rcos(angle) * 1800 >> 12;
            wave->pos.vz = 0;
            wave->velocity.vz = rand() % 200 + 300;
            wave->scale = rand() % 8192 + 4096;
        }
        effect->frame++;
        if (effect->frame >= 35) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
