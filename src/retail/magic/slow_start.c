//! PSYQ=3.3 CC1=2.6.3
#include "slow.h"

#define MODEL_SIZE 0x21E4

extern s32 g_MagicClock[MODEL_SIZE / 4];
extern s32 g_MagicClosedClock[MODEL_SIZE / 4];
extern SVECTOR g_MagicCenter;
extern u_long g_MagicTexture[];

// It comes from the far corner of the screen, the one across the targets.
void MagicStart(s32 targets, s32 caster) {
    MagicClockEffect* effect;
    SVECTOR corner;
    SVECTOR direction;
    MATRIX turn;
    VECTOR screen;
    s32 flag;
    s32 top;
    s32* from;
    s32* to;
    s32 i;

    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    BattleEffectRegister(MagicFlipPage);
    from = g_MagicClosedClock;
    to = g_MagicClock;
    for (i = 0; i < MODEL_SIZE; i += sizeof(s32)) {
        *to++ = *from++;
    }
    g_MagicTargets = targets;
    BattleEntityGetCenter(targets, &g_MagicCenter);
    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawClock)];
    RotTrans(&g_MagicCenter, &screen, &flag);
    if (screen.vx < 0) {
        corner.vx = 2000;
    } else {
        corner.vx = -2000;
    }
    if (screen.vy < 0) {
        corner.vy = 1000;
    } else {
        corner.vy = -1000;
    }
    corner.vx -= g_BattleWorldView.m.t[0];
    corner.vy -= g_BattleWorldView.m.t[1];
    corner.vz = -g_BattleWorldView.m.t[2];
    TransposeMatrix(&g_BattleWorldView.m, &turn);
    ApplyMatrixSV(&turn, &corner, &effect->pos);
    direction.vx = effect->velocity.vx = (g_MagicCenter.vx - effect->pos.vx) / FLIGHT_FRAMES;
    top = effect->pos.vy + 1000;
    direction.vy = effect->velocity.vy = (g_MagicCenter.vy - top) / FLIGHT_FRAMES;
    direction.vz = effect->velocity.vz = (g_MagicCenter.vz - effect->pos.vz) / FLIGHT_FRAMES;
    BattleMatrixFromDirection(&direction, &g_MagicMatrix);
    BattleAkaoCommand(AKAO_PLAY_SOUND, BattleEntityGetStereoPan(targets), 0x41);
}
