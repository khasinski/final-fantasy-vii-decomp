//! PSYQ=3.3 CC1=2.6.3
#include "catastro.h"

#define NO_TARGET -1

extern s32 g_MagicBeamStarted;
extern s32 g_MagicLastTarget;
extern s32 g_MagicNextTarget;
extern s32 g_MagicMoveLeft;
extern s32 g_MagicMoveSpeed;
extern s32 g_MagicNextSpeed;
extern VECTOR g_MagicMoveDirection;
extern VECTOR g_MagicNextDirection;
extern s32 g_MagicHitTargets;
extern s32 g_MagicStayTime;
extern s32 g_MagicTurnTime;
extern s32 g_MagicMoveTime;

s32 MagicEaseCamera(s32 progress, s32 strength);

// Moves the end of the beam over the hit targets, one after the other, and bends its way near each of them.
s32 MagicMoveBeam(SVECTOR* pos) {
    SVECTOR target;
    s32 ease;

    if (g_MagicBeamStarted == 0) {
        while (!((g_MagicHitTargets >> g_MagicNextTarget) & 1)) {
            g_MagicNextTarget++;
        }
        BattleGetPartPosition(g_MagicNextTarget, g_BattleModels[g_MagicNextTarget].boneIndices[0], &target);
        pos->vx = target.vx + (rand() % 2000 - 1000);
        pos->vy = 0;
        pos->vz = target.vz + (rand() % 2000 - 1000);
        g_MagicMoveLeft = 0;
        g_MagicBeamStarted++;
    }
    if (g_MagicMoveLeft == 0) {
        g_MagicLastTarget = g_MagicNextTarget++;
        if (g_MagicHitTargets < (1 << g_MagicNextTarget)) {
            g_MagicNextTarget = NO_TARGET;
        } else {
            while (!((g_MagicHitTargets >> g_MagicNextTarget) & 1)) {
                g_MagicNextTarget++;
            }
        }
        BattleGetPartPosition(g_MagicLastTarget, g_BattleModels[g_MagicLastTarget].boneIndices[0], &target);
        g_MagicMoveDirection.vx = target.vx - pos->vx;
        g_MagicMoveDirection.vy = 0;
        g_MagicMoveDirection.vz = target.vz - pos->vz;
        g_MagicMoveSpeed = SquareRoot0(VectorNormal(&g_MagicMoveDirection, &g_MagicMoveDirection)) / g_MagicTurnTime;
        g_MagicMoveLeft = g_MagicMoveTime;
    }
    if (g_MagicMoveLeft > g_MagicStayTime) {
        pos->vx += g_MagicMoveDirection.vx * g_MagicMoveSpeed >> 12;
        pos->vz += g_MagicMoveDirection.vz * g_MagicMoveSpeed >> 12;
    } else if (g_MagicNextTarget != NO_TARGET) {
        BattleGetPartPosition(g_MagicNextTarget, g_BattleModels[g_MagicNextTarget].boneIndices[0], &target);
        g_MagicNextDirection.vx = target.vx - pos->vx;
        g_MagicNextDirection.vy = 0;
        g_MagicNextDirection.vz = target.vz - pos->vz;
        g_MagicNextSpeed = SquareRoot0(VectorNormal(&g_MagicNextDirection, &g_MagicNextDirection)) / g_MagicStayTime;
        ease = MagicEaseCamera((g_MagicMoveLeft << 12) / g_MagicStayTime, 0x130);
        pos->vx += ((g_MagicMoveDirection.vx * ease + g_MagicNextDirection.vx * (0x1000 - ease)) >> 12) *
                       ((g_MagicMoveSpeed * ease + g_MagicNextSpeed * (0x1000 - ease)) >> 12) >> 12;
        pos->vz += ((g_MagicMoveDirection.vz * ease + g_MagicNextDirection.vz * (0x1000 - ease)) >> 12) *
                       ((g_MagicMoveSpeed * ease + g_MagicNextSpeed * (0x1000 - ease)) >> 12) >> 12;
    } else {
        pos->vx += g_MagicMoveDirection.vx * g_MagicMoveSpeed >> 12;
        pos->vz += g_MagicMoveDirection.vz * g_MagicMoveSpeed >> 12;
        g_MagicMoveLeft++;
    }
    g_MagicMoveLeft--;
    return 0;
}
