//! PSYQ=3.3 CC1=2.6.3
#include "graviga1.h"

void MagicUpdateShot(void);
void MagicDrawGlow(void);
void MagicDrawCircle(void);
void MagicDrawHalo(void);

// Returns how many are left.
s32 MagicDrawStreaks(void) {
    s32 count = 0;
    s32 i;

    for (i = 0; i < STREAK_COUNT; i++) {
        if (g_MagicStreaks[i].startFrame != EFFECT_DONE) {
            MagicDrawStreak(&g_MagicStreaks[i]);
            count++;
        }
    }
    return count;
}

void MagicUpdateStreaks(void) {
    MagicGravityEffect* effect = CURRENT_EFFECT;
    VECTOR* direction = (VECTOR*)0x1F800000;
    SVECTOR* normal = (SVECTOR*)0x1F800010;
    MATRIX* matrix;
    s32 near;
    s32 far;
    s32 angle;
    s32 sine;
    s32 cosine;
    s32 i;
    s32 j;

    if (!g_BattlePaused) {
        if (effect->frame < 40) {
            for (i = 0; i < 5; i++) {
                for (j = 0; j < STREAK_COUNT; j++) {
                    if (g_MagicStreaks[j].startFrame == EFFECT_DONE) {
                        g_MagicStreaks[j].frame = 0;
                        g_MagicStreaks[j].startFrame = 0;
                        near = rand() % 1500 + 500;
                        far = (near + 1000) + rand() % 1000;
                        angle = rand() & 0xFFF;
                        sine = rsin(angle);
                        cosine = rcos(angle);
                        g_MagicStreaks[j].start.vx = (far * sine) >> 12;
                        g_MagicStreaks[j].start.vy = (far * cosine) >> 12;
                        g_MagicStreaks[j].end.vx = (near * sine) >> 12;
                        g_MagicStreaks[j].end.vy = (near * cosine) >> 12;
                        direction->vx = g_MagicStreaks[j].end.vy - g_MagicStreaks[j].start.vy;
                        direction->vy = g_MagicStreaks[j].start.vx - g_MagicStreaks[j].end.vx;
                        direction->vz = 0;
                        VectorNormalS(direction, normal);
                        g_MagicStreaks[j].startSide.vx = (normal->vx + normal->vy) >> 12;
                        g_MagicStreaks[j].startSide.vy = (normal->vy - normal->vx) >> 12;
                        g_MagicStreaks[j].endSide.vx = (normal->vy - normal->vx) >> 12;
                        g_MagicStreaks[j].endSide.vy = (-normal->vy - normal->vx) >> 12;
                        break;
                    }
                }
            }
        }
        effect->frame++;
    }
    matrix = BattleSetBillboardMatrix(&effect->pos, 0x1000, 0);
    BattleAddDrawModePrim(&g_cDb->ot[matrix->t[2] >> 4], BLEND_ADD);
    if (MagicDrawStreaks() == 0) {
        effect->startFrame = EFFECT_DONE;
    }
    BattleAddDrawModePrim(&g_cDb->ot[matrix->t[2] >> 4], BLEND_SUBTRACT);
}

void MagicUpdateAttack(void) {
    SVECTOR center;
    SVECTOR unused;
    MagicGravityEffect* effect = CURRENT_EFFECT;
    MagicGravityEffect* child;
    s32 frame;

    if (g_BattlePaused) {
        return;
    }
    frame = effect->frame;
    if (frame == 0) {
        BattleFixedPointRampUpdateInit(0x400, 4);
        g_BattleStageFarColor.b = g_BattleStageFarColor.g = g_BattleStageFarColor.r = 0xFF;
    }
    frame -= 4;
    if (frame == 0) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateShot)];
        BattleGetPartPosition(effect->caster, g_BattleModels[effect->caster].boneIndices[0], &child->pos);
        center = effect->pos;
        child->velocity.vx = (center.vx - child->pos.vx) / 8;
        child->velocity.vy = (center.vy - child->pos.vy) / 8;
        child->velocity.vz = (center.vz - child->pos.vz) / 8;
        BattleAkaoCommand(AKAO_PLAY_SOUND, BattlePositionToStereoPan(&child->pos), 0x50);
    }
    if (frame == 12) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawCircle)];
        child->startFrame = 0;
        child->pos = effect->pos;
        child->depth = 1000;
        child->velocity.vx = child->velocity.vy = child->velocity.vz = 0;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawCircle)];
        child->startFrame = 15;
        child->pos = effect->pos;
        child->depth = 1000;
        child->velocity.vx = 0;
        child->velocity.vy = 0x400;
        child->velocity.vz = 0;
    }
    if (frame == 8) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawHalo)];
        child->startFrame = 0;
        child->pos = effect->pos;
        child->velocity.vx = 0;
        child->velocity.vy = -500;
        child->depth = -g_BattleModels[effect->target].collisionRadius;
        child->size = 0x2000;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawHalo)];
        child->startFrame = 2;
        child->pos = effect->pos;
        child->velocity.vx = -300;
        child->velocity.vy = 0;
        child->depth = -g_BattleModels[effect->target].collisionRadius;
        child->size = 0x2000;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawHalo)];
        child->startFrame = 4;
        child->pos = effect->pos;
        child->velocity.vx = 300;
        child->velocity.vy = 200;
        child->depth = -g_BattleModels[effect->target].collisionRadius;
        child->size = 0x2000;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawGlow)];
        child->pos = effect->pos;
        child->depth = -g_BattleModels[effect->target].collisionRadius;
        BattleAkaoCommand(AKAO_PLAY_SOUND, BattlePositionToStereoPan(&child->pos), 0x4A);
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateStreaks)];
        child->pos = effect->pos;
    }
    if (frame == 15) {
        BattleQueueTargetImpact(effect->target);
    }
    if (frame >= 15) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}
