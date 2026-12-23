//! PSYQ=3.3 CC1=2.6.3
#include "titan_lift.h"
#include "titan.h"
#include "titan_shards.h"

#define PLATE_PIECES 204

extern SVECTOR g_MagicPlateAngles;
extern MATRIX g_MagicHoleMatrix;
extern ModelRenderDesc g_MagicPlate;
extern ModelRenderDesc g_MagicHole;
extern MagicShard g_MagicPieces[PLATE_PIECES];
extern SVECTOR g_MagicPlateVertices[]; // the first ones are its rim

void MagicBurst(void);
void MagicRaiseDust(void);
void MagicDrawRock(void);

#define PLATE_LOCAL ((MATRIX*)0x1F800000)

// Lifts the ground under the targets, turns it over and breaks it.
void MagicTurnGround(void) {
    MATRIX* local = PLATE_LOCAL;
    MATRIX* matrix = (MATRIX*)0x1F800020;
    VECTOR* world = (VECTOR*)0x1F800040;
    long* flag = (long*)0x1F800050;
    MagicSpriteEffect* effect = CURRENT_EFFECT;
    MagicSpriteEffect* added;
    SVECTOR* points;
    s32 frame;
    s32 i;

    frame = effect->frame;
    if (frame < 10) {
        if (frame == 0) {
            added = &g_BattleEffectSlots[BattleEffectRegister(MagicBurst)];
            added->pos = effect->pos;
        }
        g_MagicPlateAngles.vx = -((frame + 1) * 176 / 10);
        MagicLiftTargets(&g_MagicPlateAngles, 0);
        g_MagicPlateAngles.vx = -(frame * 176 / 10);
    } else if ((frame -= 10) < 20) {
        g_MagicPlateAngles.vx = -176;
        MagicLiftTargets(&g_MagicPlateAngles, 0);
    } else if ((frame -= 20) < 35) {
        g_MagicPlateAngles.vx = -((frame + 1) * (frame + 1) * 3 / 2 + 176);
        MagicLiftTargets(&g_MagicPlateAngles, frame);
        g_MagicPlateAngles.vx = -(frame * frame * 3 / 2 + 176);
    } else if ((frame -= 35) == 0) {
        added = &g_BattleEffectSlots[BattleEffectRegister(MagicRaiseDust)];
        added->pos = effect->pos;
    }
    RotMatrix(&g_MagicPlateAngles, local);
    g_MagicHoleMatrix.t[0] = local->t[0] = effect->pos.vx;
    g_MagicHoleMatrix.t[1] = local->t[1] = effect->pos.vy;
    g_MagicHoleMatrix.t[2] = local->t[2] = effect->pos.vz;
    CompMatrix(&g_MagicView, local, local);
    CompMatrix(&g_BattleWorldView.m, local, matrix);
    frame = effect->frame;
    if (frame < 65) {
        SetRotMatrix(matrix);
        SetTransMatrix(matrix);
        g_BattlePrim = BattleModelAddPrims(&g_MagicPlate, &g_cDb->ot[16], 12, g_BattlePrim);
        g_MagicHole.color = 0;
    } else if ((frame -= 65) < 15) {
        SetFarColor(0, 0, 0);
        g_BattlePrim = MagicAddShards(&g_MagicPlate, g_cDb->ot, 12, g_BattlePrim, matrix, g_MagicPieces);
        g_MagicHole.color = frame * 0x1000 / 15;
    } else {
        effect->startFrame = EFFECT_DONE;
    }
    CompMatrix(&g_MagicView, &g_MagicHoleMatrix, matrix);
    CompMatrix(&g_BattleWorldView.m, matrix, matrix);
    SetRotMatrix(matrix);
    SetTransMatrix(matrix);
    g_BattlePrim = BattleModelAddPrims(&g_MagicHole, &g_cDb->ot[4095], 0, g_BattlePrim);
    BattleAddDrawModePrim(&g_cDb->ot[4095], BLEND_SUBTRACT);
    if (!g_BattlePaused) {
        frame = effect->frame;
        if (frame < 64) {
            SetRotMatrix(local);
            SetTransMatrix(local);
            points = g_MagicPlateVertices;
            for (i = 0; i < 2; i++) {
                added = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawRock)];
                RotTrans(&points[rand() % 108], world, flag);
                added->pos.vx = world->vx;
                added->pos.vy = world->vy;
                added->pos.vz = world->vz;
                added->velocity.vx = 0;
                added->velocity.vy = 0;
                added->velocity.vz = 0;
                added->angles[0] = rand();
                added->angles[1] = rand();
                added->angles[2] = rand();
                added->spin[0] = rand() & 0xF;
                added->spin[1] = rand() & 0xF;
                added->spin[2] = rand() & 0xF;
                added->scale = rand() % 3072 + 1024;
            }
        } else if ((frame -= 64) < 15) {
            for (i = 0; i < PLATE_PIECES; i++) {
                g_MagicPieces[i].pos.vx += g_MagicPieces[i].velocity.vx;
                g_MagicPieces[i].pos.vy += g_MagicPieces[i].velocity.vy;
                g_MagicPieces[i].pos.vz += g_MagicPieces[i].velocity.vz;
                g_MagicPieces[i].velocity.vx = g_MagicPieces[i].velocity.vx * 15 >> 4;
                g_MagicPieces[i].velocity.vy = g_MagicPieces[i].velocity.vy * 15 >> 4;
                g_MagicPieces[i].velocity.vz = g_MagicPieces[i].velocity.vz * 15 >> 4;
                g_MagicPieces[i].rotation.vx += g_MagicPieces[i].spin.vx;
                g_MagicPieces[i].rotation.vy += g_MagicPieces[i].spin.vy;
                g_MagicPieces[i].rotation.vz += g_MagicPieces[i].spin.vz;
                g_MagicPieces[i].fade += SHARD_FADE_END / 15;
            }
        }
        effect->frame++;
    }
}
