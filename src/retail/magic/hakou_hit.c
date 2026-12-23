//! PSYQ=3.3 CC1=2.6.3
#include "hakou.h"

extern SVECTOR g_MagicHitPos;
#ifndef RETAIL_JP
// The only matched code that writes this flag in the later releases knows it by its address.
#define g_BattleLimitSideTarget D_80163A98
#endif
extern u8 g_BattleLimitSideTarget; // the small waves of Blade Beam, which go on to the other enemies

// The wave flies to the first target. There it breaks into puffs, or into streaks when small waves go on to the
// other enemies.
void MagicUpdateHit(void) {
    SVECTOR unused; // the original reserves this space
    SVECTOR direction;
    MagicWaveEffect* effect = CURRENT_DETACHED;
    MagicWaveEffect* child;
    SVECTOR* point = (SVECTOR*)0x1F800000;
    SVECTOR* rotation = (SVECTOR*)0x1F800008;
    MATRIX* matrix = (MATRIX*)0x1F800010;
    MagicPiece* piece;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        child = &g_BattleDetachedSlots[BattleDetachedRegister(MagicDrawWave)];
        BattleGetPartPosition(effect->caster, FIRST_BONE(effect->caster), &child->pos);
        BattleGetPartPosition(effect->target, FIRST_BONE(effect->target), &g_MagicHitPos);
        g_MagicBounceStart = g_MagicHitPos;
        child->velocity.vx = (g_MagicHitPos.vx - child->pos.vx) / FLIGHT_FRAMES;
        child->velocity.vy = (g_MagicHitPos.vy - child->pos.vy) / FLIGHT_FRAMES;
        child->velocity.vz = (g_MagicHitPos.vz - child->pos.vz) / FLIGHT_FRAMES;
        direction.vx = -child->velocity.vx;
        direction.vy = -child->velocity.vy;
        direction.vz = -child->velocity.vz;
        BattleMatrixFromDirection(&direction, g_MagicNextMatrix);
        child->matrix = g_MagicNextMatrix++;
    }
    if (effect->frame == FLIGHT_FRAMES) {
        if (g_BattleLimitSideTarget == 0) {
            for (i = 0; i < PUFF_COUNT; i++) {
                piece = &g_MagicPieces[i];
                piece->picture = (rand() & 1) + 1;
                piece->size = rand() % 0x1000 + 0x2000;
                piece->pos = g_MagicHitPos;
                point->vx = 0;
                point->vy = 0;
                point->vz = rand() % 600 + 200;
                rotation->vx = rand() % 0x900 - 0x80;
                rotation->vy = rand() & 0xFFF;
                rotation->vz = 0;
                RotMatrixYXZ(rotation, matrix);
                ApplyMatrixSV(matrix, point, &piece->velocity);
            }
            BattleDetachedRegister(MagicDrawPuffs);
            child = &g_BattleDetachedSlots[BattleDetachedRegister(MagicUpdateBursts)];
            BattleGetPartPosition(effect->target, FIRST_BONE(effect->target), &child->pos);
        } else {
            for (i = 0; i < STREAK_COUNT; i++) {
                piece = &g_MagicPieces[i];
                piece->pos = g_MagicHitPos;
                piece->picture = 0;
                piece->size = 0;
                point->vx = 0;
                point->vy = 0;
                point->vz = rand() % 600 + 200;
                rotation->vx = rand() % 0x900 - 0x80;
                rotation->vy = rand() & 0xFFF;
                rotation->vz = 0;
                RotMatrixYXZ(rotation, matrix);
                ApplyMatrixSV(matrix, point, &piece->velocity);
            }
            BattleDetachedRegister(MagicDrawStreaks);
            BattleGetPartPosition(effect->target, FIRST_BONE(effect->target), point);
            g_BattleDetachedSlots[BattleDetachedRegister(MagicUpdateBursts)].pos = *point;
        }
    }
    if (effect->frame == FLIGHT_FRAMES) {
        BattleQueueTargetImpact(effect->target);
        BattleAkaoCommand(AKAO_PLAY_SOUND, BattlePositionToStereoPan(&g_BattleModels[effect->target].rootTrans), 0x1B);
    }
    if (effect->frame == HIT_END) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}
