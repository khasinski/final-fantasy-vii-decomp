//! PSYQ=3.6 CC1=2.6.3
// SIVA 0x3408 (572 bytes): one instruction off, how the amount gets its first value.
#include "siva.h"


extern s32 g_MagicSnowflakeCursor;
extern RotationWork* g_MagicReleaseWork;
extern MATRIX g_MagicSnowflakeMatrices[SNOWFLAKE_COUNT];


void MagicDrawSnowflake(void);

void MagicUpdateRelease(void) {
    MagicSivaEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    MagicSivaEffect* child;
    s32 amount; // starts from 0
    SVECTOR unused;

    if (!g_BattlePaused) {
        for (amount += 0x400; amount >= 0x100; amount -= 0x100) {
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

