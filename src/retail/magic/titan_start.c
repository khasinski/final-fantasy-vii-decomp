//! PSYQ=3.3 CC1=2.6.3
#include "titan_lift.h"

#define FIRST_ENEMY 4
#define SUMMON_DISTANCE 3000

extern u8 g_MagicTextures[];
extern RECT g_MagicImageRect;
extern u_long g_MagicImage[];
extern VECTOR g_MagicPos;
extern s32 g_MagicHitTargets;
extern SVECTOR g_MagicAngles;
extern s16 g_BattleHitTargetMask;
extern s16 g_MagicCameraScriptA[];
extern s16 g_MagicCameraScriptB[];

void BattleEnqueueLoadImage(RECT* rect, u_long* image);
void MagicAimStones(void);
void MagicAimPieces(void);
void MagicUpdateSequence(void);
void MagicSpawnCamera(void* script, MATRIX* view, s32 target);

void MagicInit(s32 targets, s32 caster) {
    SVECTOR center;
    MATRIX unused[2]; // the original reserves this space
    s32 i;
    s32 j;

    BattleSetLoadTimToVram(g_MagicTextures, 0, 0, 0);
    BattleEnqueueLoadImage(&g_MagicImageRect, g_MagicImage);
    g_MagicPos.vx = g_MagicPos.vy = 0;
    g_MagicHitTargets = targets;
    BattleEntityGetCenter(targets, &center);
    if (center.vz < g_BattleModels[caster].rootTrans.vz) {
        g_MagicPos.vz = center.vz + SUMMON_DISTANCE;
        g_MagicAngles.vy = 0x800;
    } else {
        g_MagicPos.vz = center.vz - SUMMON_DISTANCE;
    }
    RotMatrixYXZ(&g_MagicAngles, &g_MagicView);
    MagicAimStones();
    MagicAimPieces();
    BattleEffectRegister(MagicUpdateSequence);
    // Those who stand where a target does go down with it.
    g_MagicTargets = g_BattleHitTargetMask;
    for (i = FIRST_ENEMY; i < NUM_BATTLE_ACTOR; i++) {
        g_MagicTargetPos[i] = g_BattleModels[i].rootTrans;
        if (!((g_BattleHitTargetMask >> i) & 1)) {
            for (j = FIRST_ENEMY; j < NUM_BATTLE_ACTOR; j++) {
                if (i != j && ((g_BattleHitTargetMask >> j) & 1) &&
                    g_BattleModels[i].rootTrans.vx == g_BattleModels[j].rootTrans.vx &&
                    g_BattleModels[i].rootTrans.vz == g_BattleModels[j].rootTrans.vz) {
                    g_MagicTargets |= 1 << i;
                }
            }
        }
    }
    if (rand() & 0x100) {
        MagicSpawnCamera(g_MagicCameraScriptA, &g_MagicView, caster);
    } else {
        MagicSpawnCamera(g_MagicCameraScriptB, &g_MagicView, caster);
    }
    g_BattleStageHideFlags |= STAGE_HIDE_RAIN;
    // Left from a debugging print.
    ((void (*)())SysNop)(g_MagicHitTargets, g_BattleHitTargetMask, g_MagicTargets);
}
