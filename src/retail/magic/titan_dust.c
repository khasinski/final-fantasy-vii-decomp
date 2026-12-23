//! PSYQ=3.3 CC1=2.6.3
#include "titan.h"

extern SpriteRenderDesc g_MagicDust;
extern SpriteAnim g_MagicDustFrames;
extern SVECTOR g_MagicDustRotation;
extern SVECTOR g_MagicDustTilt;
extern VECTOR g_MagicDustScale;
extern MagicPoints g_MagicCrack;
extern SVECTOR g_MagicAngles;

#define DUST_MATRIX ((MATRIX*)0x1F800000)
#define DUST_ROTATION ((MATRIX*)0x1F800020)
#define DUST_SCALE ((VECTOR*)0x1F800040)

// Leans the way it goes.
void MagicDrawDust(void) {
    MagicSpriteEffect* effect = CURRENT_EFFECT;

    BattleMatrixFromDirection(&effect->velocity, DUST_MATRIX);
    g_MagicDustRotation.vx = effect->roll;
    RotMatrixYXZ(&g_MagicDustRotation, DUST_ROTATION);
    MulMatrix(DUST_MATRIX, DUST_ROTATION);
    DUST_MATRIX->t[0] = effect->pos.vx;
    DUST_MATRIX->t[1] = effect->pos.vy;
    DUST_MATRIX->t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, DUST_MATRIX, DUST_MATRIX);
    BattleMatrixOrthonormalize(DUST_MATRIX);
    DUST_SCALE->vx = DUST_SCALE->vy = DUST_SCALE->vz = effect->scale;
    ScaleMatrix(DUST_MATRIX, DUST_SCALE);
    SetRotMatrix(DUST_MATRIX);
    SetTransMatrix(DUST_MATRIX);
    g_MagicDust.frameIndex = effect->frame;
    g_BattlePrim = BattleSpriteAnimAdd(&g_MagicDust, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->frame++;
        if (effect->frame >= (u8)g_MagicDustFrames.frameCount) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// Ten clouds a frame along the crack in the ground.
void MagicRaiseDust(void) {
    MagicSpriteEffect* effect = CURRENT_EFFECT;
    VECTOR* world;
    SVECTOR* pos;
    MagicSpriteEffect* dust;
    SVECTOR* points;
    SVECTOR* point;
    s32 dx;
    s32 dz;
    s32 flag;
    s32 count;
    s32 i;

    if (!g_BattlePaused) {
        world = (VECTOR*)0x1F800020;
        pos = (SVECTOR*)0x1F800030;
        points = g_MagicCrack.vertices;
        count = g_MagicCrack.count / 8;
        RotMatrixYXZ(&g_MagicDustTilt, DUST_MATRIX);
        DUST_MATRIX->t[0] = effect->pos.vx;
        DUST_MATRIX->t[1] = effect->pos.vy;
        DUST_MATRIX->t[2] = effect->pos.vz;
        CompMatrix(&g_MagicView, DUST_MATRIX, DUST_MATRIX);
        ScaleMatrix(DUST_MATRIX, &g_MagicDustScale);
        SetRotMatrix(DUST_MATRIX);
        SetTransMatrix(DUST_MATRIX);
        for (i = 0; i < 10; i++) {
            dust = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawDust)];
            point = &points[rand() % count];
            dx = rand() % 600 - 300;
            pos->vx = point->vx + dx;
            pos->vy = 0;
            dz = rand() % 600 - 300;
            pos->vz = point->vz + dz;
            if (g_MagicAngles.vy == 0) {
                dust->velocity.vx = pos->vx;
                dust->velocity.vy = 0;
                dust->velocity.vz = -pos->vz;
            } else {
                dust->velocity.vx = -pos->vx;
                dust->velocity.vy = 0;
                dust->velocity.vz = pos->vz;
            }
            RotTrans(pos, world, (long*)&flag);
            dust->pos.vx = world->vx;
            dust->pos.vy = world->vy;
            dust->pos.vz = world->vz;
            dust->scale = rand() % 10240 + 10240;
            dust->roll = -(rand() % 512 + 512);
        }
        effect->frame++;
        if (effect->frame >= 6) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
