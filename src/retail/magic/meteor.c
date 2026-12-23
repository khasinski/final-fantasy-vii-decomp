//! PSYQ=3.3 CC1=2.6.3
#include "meteor_rain.h"

#define METEOR_SPARKS 1

typedef struct {
    MATRIX world;
    MATRIX view;
    MATRIX halo;
    SVECTOR offset; // of a spark from the rock
    VECTOR pos;
} MeteorWork;

#define WORK ((MeteorWork*)0x1F800000)

extern ModelRenderDesc g_MagicMeteorHalo;
extern ModelRenderDesc g_MagicMeteor;
extern SVECTOR g_MagicHaloRotation;
extern VECTOR g_MagicMeteorScale;
extern MATRIX g_MagicShadowMatrix;
extern ModelRenderDesc g_MagicMeteorShadow;

void MagicDrawMeteorSpark(void) {
    MagicMeteorEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    TILE_1* tile = g_MagicPrimBuffer;
    s32 otz;
    s32 p;
    s32 flag;

    SetRotMatrix(&g_BattleWorldView);
    SetTransMatrix(&g_BattleWorldView);
    otz = RotTransPers(&effect->pos, (s32*)&tile->x0, &p, &flag);
    if (!(flag & 0x60000)) {
        SetTile1(tile);
        tile->r0 = 255;
        tile->g0 = rand();
        tile->b0 = 0;
        AddPrim(&g_cDb->ot[otz >> 2], tile);
        g_MagicPrimBuffer = tile + 1;
    }
    if (!g_BattlePaused) {
        if (effect->frame < 3) {
            effect->pos.vx += effect->velocity.vx;
            effect->pos.vy += effect->velocity.vy;
            effect->pos.vz += effect->velocity.vz;
        }
        if (++effect->frame >= 5) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// The falling rock in its burning halo, and its shadow on the ground.
void MagicDrawMeteor(void) {
    MagicMeteorEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    MagicMeteorEffect* spark;
    SVECTOR direction;
    SVECTOR* offset = &WORK->offset;
    VECTOR* pos = &WORK->pos;
    s32 flag;
    s32 angle;
    s32 i;

    g_MagicMeteorScale.vx = g_MagicMeteorScale.vy = g_MagicMeteorScale.vz = effect->index;
    g_MagicShadowMatrix.m[0][0] = g_MagicShadowMatrix.m[1][1] = g_MagicShadowMatrix.m[2][2] =
        (effect->index << 12) / METEOR_SIZE;
    direction.vx = -effect->velocity.vx;
    direction.vy = -effect->velocity.vy;
    direction.vz = -effect->velocity.vz;
    BattleMatrixFromDirection(&direction, &WORK->world);
    WORK->world.t[0] = effect->pos.vx;
    WORK->world.t[1] = effect->pos.vy;
    WORK->world.t[2] = effect->pos.vz;
    ScaleMatrix(&WORK->world, &g_MagicMeteorScale);
    CompMatrix(&g_BattleWorldView, &WORK->world, &WORK->view);
    SetRotMatrix(&WORK->view);
    SetTransMatrix(&WORK->view);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicMeteor, g_cDb->ot, 12, g_MagicPrimBuffer);
    RotMatrixYXZ(&g_MagicHaloRotation, &WORK->halo);
    CompMatrix(&WORK->view, &WORK->halo, &WORK->halo);
    SetRotMatrix(&WORK->halo);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicMeteorHalo, g_cDb->ot, 12, g_MagicPrimBuffer);
    g_MagicShadowMatrix.t[0] = effect->pos.vx;
    g_MagicShadowMatrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView, &g_MagicShadowMatrix, &WORK->view);
    SetRotMatrix(&WORK->view);
    SetTransMatrix(&WORK->view);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicMeteorShadow, g_cDb->otShadow, 1, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        SetRotMatrix(&WORK->world);
        SetTransMatrix(&WORK->world);
        for (i = 0; i < METEOR_SPARKS; i++) {
            angle = i * 4096 / METEOR_SPARKS + rand() % 4096;
            offset->vx = (rsin(angle) * 1000) >> 12;
            offset->vy = (rcos(angle) * 1000) >> 12;
            offset->vz = rand() % 1000;
            RotTrans(offset, pos, &flag);
            spark = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawMeteorSpark)];
            spark->pos.vx = pos->vx;
            spark->pos.vy = pos->vy;
            spark->pos.vz = pos->vz;
            offset->vz = 0;
            ApplyRotMatrix(offset, pos);
            spark->velocity.vx = -pos->vx / 3;
            spark->velocity.vy = -pos->vy / 3;
            spark->velocity.vz = -pos->vz / 3;
        }
        g_MagicMeteor.uvOffset ^= 0x80;
        g_MagicHaloRotation.vx += 128;
        g_MagicHaloRotation.vy += 256;
        g_MagicHaloRotation.vz += 384;
        if (++effect->frame >= 6) {
            effect->startFrame = EFFECT_DONE;
        }
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
    }
}
