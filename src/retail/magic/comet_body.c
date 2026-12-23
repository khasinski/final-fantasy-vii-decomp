//! PSYQ=3.3 CC1=2.6.3

#include <common.h>
#include <battle/battle.h>
#include <magic/magic_private.h>

#ifndef COMET_FRAMES
#define COMET_FRAMES 15
#endif

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    u8 pad[12];
} MagicCometEffect;

// Scratchpad work area
#define COMET_WORLD ((MATRIX*)0x1F800000)
#define COMET_VIEW ((MATRIX*)0x1F800020)
#define COMET_SPIN ((MATRIX*)0x1F800040)
#define COMET_LOCAL_POINT ((SVECTOR*)0x1F800060)
#define COMET_WORLD_POINT ((VECTOR*)0x1F800068)

extern MagicCometEffect g_BattleEffectSlots[];
extern void* g_MagicPrimBuffer;
extern ModelRenderDesc g_MagicCometCore;
extern ModelRenderDesc g_MagicCometTail;
extern SVECTOR g_MagicCometRotation;
extern VECTOR g_MagicCometScale;
extern MATRIX g_MagicCometShadowMatrix;
extern ModelRenderDesc g_MagicCometShadow;

s32 BattleEffectRegister(void (*callback)(void));
void BattleMatrixFromDirection(SVECTOR* direction, MATRIX* m);
void MagicDrawSpark(void);

// Draw the tail along the flight path, the tumbling core and the shadow, then shed
// three sparks from a ring around the head.
void MagicDrawComet(void) {
    MagicCometEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    MagicCometEffect* spark;
    SVECTOR* local = COMET_LOCAL_POINT;
    VECTOR* world = COMET_WORLD_POINT;
    SVECTOR direction;
    s32 flag;
    s32 angle;
    s32 i;

    direction.vx = -effect->velocity.vx;
    direction.vy = -effect->velocity.vy;
    direction.vz = -effect->velocity.vz;
    BattleMatrixFromDirection(&direction, COMET_WORLD);
    COMET_WORLD->t[0] = effect->pos.vx;
    COMET_WORLD->t[1] = effect->pos.vy;
    COMET_WORLD->t[2] = effect->pos.vz;
    ScaleMatrix(COMET_WORLD, &g_MagicCometScale);
    CompMatrix(&g_BattleWorldView.m, COMET_WORLD, COMET_VIEW);
    SetRotMatrix(COMET_VIEW);
    SetTransMatrix(COMET_VIEW);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicCometTail, g_cDb->ot, 12, g_MagicPrimBuffer);
    RotMatrixYXZ(&g_MagicCometRotation, COMET_SPIN);
    CompMatrix(COMET_VIEW, COMET_SPIN, COMET_SPIN);
    SetRotMatrix(COMET_SPIN);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicCometCore, g_cDb->ot, 12, g_MagicPrimBuffer);
    g_MagicCometShadowMatrix.t[0] = effect->pos.vx;
    g_MagicCometShadowMatrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &g_MagicCometShadowMatrix, COMET_VIEW);
    SetRotMatrix(COMET_VIEW);
    SetTransMatrix(COMET_VIEW);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicCometShadow, g_cDb->otShadow, 1, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        SetRotMatrix(COMET_WORLD);
        SetTransMatrix(COMET_WORLD);
        for (i = 0; i < 3; i++) {
            angle = i * 4096 / 3 + rand() % 1365;
            local->vx = (rsin(angle) * 1000) >> 12;
            local->vy = (rcos(angle) * 1000) >> 12;
            local->vz = rand() % 1000;
            RotTrans(local, world, &flag);
            spark = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSpark)];
            spark->pos.vx = world->vx;
            spark->pos.vy = world->vy;
            spark->pos.vz = world->vz;
            local->vz = 0;
            ApplyRotMatrix(local, world);
            spark->velocity.vx = -world->vx / 6;
            spark->velocity.vy = -world->vy / 6;
            spark->velocity.vz = -world->vz / 6;
        }
        g_MagicCometTail.uvOffset ^= 0x80;
        g_MagicCometRotation.vx += 0x80;
        g_MagicCometRotation.vy += 0x100;
        g_MagicCometRotation.vz += 0x180;
        if (++effect->frame >= COMET_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
    }
}
