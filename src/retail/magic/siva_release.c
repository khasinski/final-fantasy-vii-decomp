//! PSYQ=3.6 CC1=2.6.3
#include "siva.h"

extern s32 g_MagicSnowflakeCursor;
extern RotationWork* g_MagicReleaseWork;
extern MATRIX g_MagicSnowflakeMatrices[SNOWFLAKE_COUNT];

// Lets go of four snowflakes a frame, in all directions within a cone.
void MagicUpdateRelease(void) {
    MagicSivaEffect* effect = CURRENT_EFFECT;
    MagicSivaEffect* child;
    s32 rate; // in 1/256; a rate that is not whole adds the fraction in some of the frames

    if (!g_BattlePaused) {
        rate = 4 * ONE_PIECE;
        for (ADD_FRACTION(rate, effect->frame); rate >= ONE_PIECE; rate -= ONE_PIECE) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSnowflake)];
            child->pos.vx = 0;
            child->pos.vy = -3000;
            child->pos.vz = 1000;
            g_MagicReleaseWork->rotation.vx = rand() & 0xFFF;
            g_MagicReleaseWork->rotation.vy = 0x400;
            g_MagicReleaseWork->rotation.vz = rand() % 0x400 - 0x200;
            RotMatrixYXZ(&g_MagicReleaseWork->rotation, &g_MagicReleaseWork->matrix);
            g_MagicReleaseWork->rotation.vx = rand() % 500 + 1500;
            g_MagicReleaseWork->rotation.vz = g_MagicReleaseWork->rotation.vy = 0;
            ApplyMatrixSV(&g_MagicReleaseWork->matrix, &g_MagicReleaseWork->rotation, &child->velocity);
            BattleMatrixFromDirection(&child->velocity, &g_MagicSnowflakeMatrices[g_MagicSnowflakeCursor]);
            child->matrix = &g_MagicSnowflakeMatrices[g_MagicSnowflakeCursor];
            g_MagicSnowflakeCursor = (g_MagicSnowflakeCursor + 1) % SNOWFLAKE_COUNT;
            child->size = rand() % 192 + 64;
        }
        if (++effect->frame >= 30) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
