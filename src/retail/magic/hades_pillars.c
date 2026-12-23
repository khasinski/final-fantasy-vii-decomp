//! PSYQ=3.3 CC1=2.6.3
#include "hades.h"

#define PILLAR_COUNT 4
#define PILLAR_HEIGHT 2805
#define PILLAR_WIDTH 320

typedef struct {
    s16 state;
    s16 frame;
    SVECTOR pos;
    s16 pad0C;
    s16 rise;
    s16 pad10;
    s16 riseStep; // of the dust
    s16 pad14[2];
    s16 floor; // of the dust: how many clouds to start
    s16 floorStep;
    s16 index;
    s16 frames;
} HadesPillarEffect;

extern HadesPillarEffect g_BattleEffectSlots[];
extern s32 g_MagicPillarWidths[PILLAR_COUNT];
extern s32 g_MagicPillarHeights[PILLAR_COUNT];
extern s32 g_MagicPillarAngles[PILLAR_COUNT];
extern s32 g_MagicPillarRiseFrames[PILLAR_COUNT];
extern s32 g_MagicPillarX[PILLAR_COUNT];
extern s32 g_MagicPillarZ[PILLAR_COUNT];
extern s32 g_MagicPillarStarts[PILLAR_COUNT];
extern s32 g_MagicPillarDepths[PILLAR_COUNT];

// A pillar comes out of the ground. What is still below it stays hidden.
void MagicUpdatePillar(void) {
    SVECTOR rot;
    MATRIX mat;
    VECTOR scale;
    HadesPillarEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    HadesDrawCtx* ctx = SCRATCHPAD;
    s32 index = slot->index;

    rot.vx = 0;
    rot.vy = g_MagicPillarAngles[index];
    rot.vz = 0;
    RotMatrix(&rot, &mat);
    mat.t[0] = slot->pos.vx;
    mat.t[1] = slot->pos.vy;
    mat.t[2] = slot->pos.vz;
    scale.vx = scale.vz = (g_MagicPillarWidths[index] << 12) / PILLAR_WIDTH;
    scale.vy = (g_MagicPillarHeights[index] << 12) / PILLAR_HEIGHT;
    ScaleMatrix(&mat, &scale);
    CompMatrix(&g_MagicWorldMat, &mat, &mat);
    SetRotMatrix(&mat);
    SetTransMatrix(&mat);

    ctx->model = g_MagicPillarModel;
    ctx->otShift = 12;
    ctx->ot = g_cDb->ot;
    ctx->prim = g_BattlePrim;
    g_BattlePrim = MagicDrawPillarModel(ctx, slot->floor);

    if (g_MagicFinished < 0) {
        slot->state = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        if (slot->frame < slot->frames) {
            slot->pos.vy += slot->rise;
            slot->rise -= slot->rise >> 3;
            if (slot->pos.vy < 0) {
                slot->pos.vy = 0;
            }
            slot->floor += slot->floorStep;
            slot->floorStep -= slot->floorStep >> 3;
            if (slot->floor > 0) {
                slot->floor = 0;
            }
        }
        slot->frame++;
    }
}

void MagicSpawnPillars(void) {
    HadesPillarEffect* slot;
    HadesPillarEffect* pillar;
    HadesPillarEffect* puffs;
    s32 i;
    s32 j;

    if (!g_BattlePaused) {
        slot = &g_BattleEffectSlots[g_BattleEffectCursor];
        for (i = 0; i < PILLAR_COUNT; i++) {
            if (slot->frame == g_MagicPillarStarts[i]) {
                pillar = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdatePillar)];
                pillar->pos.vx = g_MagicPillarX[i];
                pillar->pos.vy = g_MagicPillarDepths[i];
                pillar->pos.vz = g_MagicPillarZ[i];
                pillar->rise = -(pillar->pos.vy / 7);
                pillar->floor = -PILLAR_HEIGHT;
                pillar->floorStep = 400;
                pillar->index = i;
                pillar->frames = g_MagicPillarRiseFrames[i];
                puffs = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdatePillarPuffs)];
                puffs->pos = pillar->pos;
                puffs->pos.vy = -70;
                puffs->rise = 110;
                puffs->riseStep = -8;
                puffs->floor = 2;
                puffs->index = i + 1;
                for (j = 0; j < HADES_PUFF_COUNT; j++) {
                    g_MagicParticles->u.puffs[i + 1][j].active = 0;
                }
            }
        }
        if (slot->frame >= g_MagicPillarStarts[PILLAR_COUNT - 1]) {
            slot->state = EFFECT_DONE;
        }
        slot->frame++;
    }
}
