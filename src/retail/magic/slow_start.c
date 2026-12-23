//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 pad14[6];
} MagicClockEffect;

#define MODEL_SIZE 0x21E4

extern MagicClockEffect g_BattleEffectSlots[];
extern s32 g_MagicClock[MODEL_SIZE / 4];
extern s32 g_MagicClosedClock[MODEL_SIZE / 4];
extern s16 g_MagicTargets;
extern SVECTOR g_MagicCenter;
extern MATRIX g_MagicMatrix;
extern u_long g_MagicTexture[];

void MagicDrawClock(void);
void BattleMatrixFromDirection(SVECTOR* direction, MATRIX* matrix);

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
    direction.vx = effect->velocity.vx = (g_MagicCenter.vx - effect->pos.vx) / 30;
    top = effect->pos.vy + 1000;
    direction.vy = effect->velocity.vy = (g_MagicCenter.vy - top) / 30;
    direction.vz = effect->velocity.vz = (g_MagicCenter.vz - effect->pos.vz) / 30;
    BattleMatrixFromDirection(&direction, &g_MagicMatrix);
    BattleAkaoCommand(0x20, BattleEntityGetStereoPan(targets), 0x41);
}
