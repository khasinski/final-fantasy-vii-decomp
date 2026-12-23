//! PSYQ=3.3 CC1=2.6.3
#include "flare_super.h"

extern s16 g_MagicSparkPitch[];
extern s16 g_MagicSparkYaw[];
extern s16 g_BattleReflectTargetMask;

// The statement macro ends a scheduling region: a plain assignment or an inline function gives one instruction less.
#define SET_VEIL_LEVEL(level)                                                                                          \
    do {                                                                                                               \
        g_MagicVeilLevel = level;                                                                                      \
    } while (0)

// Frames of the attack
#define SOUND_FRAME 24
#define GLINTS_START 25
#define GLINTS_END 37
#define EXPLOSION_FRAME 44
#define BANG_FRAME 45
#define THROW_FRAME 46
#define HIT_FRAME 65
#define FADE_FRAME 71
#define ATTACK_FRAMES 77

#define GATHER_FRAMES 8 // a spark needs to the target
#define THROW_FRAMES 21 // and away from it
#define MAX_RADIUS 1900

// Sets offset to the place of a spark on the sphere around the target.
#define AIM_SPARK(pitch, yaw)                                                                                          \
    rotation.vx = pitch;                                                                                               \
    rotation.vy = yaw;                                                                                                 \
    rotation.vz = 0;                                                                                                   \
    RotMatrix(&rotation, &matrix);                                                                                     \
    offset.vx = FLARE_SPARK_DISTANCE;                                                                                  \
    offset.vy = 0;                                                                                                     \
    offset.vz = 0;                                                                                                     \
    ApplyMatrixSV(&matrix, &offset, &offset);                                                                          \
    offset.vx += effect->pos.vx;                                                                                       \
    offset.vy += effect->pos.vy;                                                                                       \
    offset.vz += effect->pos.vz

#define THROW_SPARK()                                                                                                  \
    spark->pos = effect->pos;                                                                                          \
    spark->velocity.vx = (offset.vx - effect->pos.vx) / THROW_FRAMES;                                                  \
    spark->velocity.vy = (offset.vy - effect->pos.vy) / THROW_FRAMES;                                                  \
    spark->velocity.vz = (offset.vz - effect->pos.vz) / THROW_FRAMES;                                                  \
    spark->roll = 0;                                                                                                   \
    spark->size = rand() % 0x1C00 + 0x400;                                                                             \
    spark->outward = 1

void MagicStartSuperExplosion(void) {
    MagicFlareEffect* effect;
    MagicFlareEffect* ring;
    MagicFlareEffect* child;

    if (g_BattlePaused) {
        return;
    }
    effect = CURRENT_EFFECT;
    if (effect->frame == EXPLOSION_FRAME) {
        ring = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawFlareDisc)];
        ring->pos = effect->pos;
        ring->pos.vy = 0;
        ring->size = 0;
        ring->growth = (effect->size << 12) / 6912;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawFlareLens)];
        child->pos = ring->pos;
        child->pos.vy = -(effect->size >> 1);
        child->frameIndex = 0;
        child->spin = effect->size >> 3;
        child->size = 0;
        child->growth = (effect->size << 12) / 9216;
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

void MagicUpdateSuperFlare(void) {
    MagicFlareEffect* effect;
    MagicFlareEffect* glint;
    MagicFlareSpark* spark;
    SVECTOR rotation;
    SVECTOR offset;
    MATRIX matrix;
    s32 spread; // or the pitch of a spark
    s32 n;      // or its yaw
    s32 i;
    s16 level;
    TargetSequenceEvent* event;

    if (g_BattlePaused) {
        return;
    }
    effect = CURRENT_EFFECT;
    // Sparks gather around the target...
    if (effect->frameIndex < FLARE_SPARK_COUNT) {
        spark = (MagicFlareSpark*)&g_BattleEffectSlots[BattleEffectRegister(MagicDrawFlareSpark)];
        AIM_SPARK(g_MagicSparkPitch[effect->frameIndex], g_MagicSparkYaw[effect->frameIndex]);
        spark->pos = offset;
        spark->velocity.vx = (effect->pos.vx - offset.vx) / GATHER_FRAMES;
        spark->velocity.vy = (effect->pos.vy - offset.vy) / GATHER_FRAMES;
        spark->velocity.vz = (effect->pos.vz - offset.vz) / GATHER_FRAMES;
        spark->roll = -(effect->size >> 2);
        spark->outward = 0;
        effect->frameIndex++;
    }
    if (effect->frame >= GLINTS_START && effect->frame < GLINTS_END) {
        spread = 2600;
        n = spread / 2;
        for (i = 0; i < 2; i++) {
            glint = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawFlareGlint)];
            glint->pos.vx = effect->pos.vx + rand() % spread - n;
            glint->pos.vy = effect->pos.vy + rand() % spread - n;
            glint->pos.vz = effect->pos.vz + rand() % spread - n;
        }
    }
    // ...and fly apart in the explosion.
    if (effect->frameIndex < FLARE_SPARK_COUNT + FLARE_BURST_COUNT && effect->frame >= THROW_FRAME) {
        for (i = 0; i < 4; i++) {
            n = effect->frameIndex - FLARE_SPARK_COUNT;
            spark = (MagicFlareSpark*)&g_BattleEffectSlots[BattleEffectRegister(MagicDrawFlareSpark)];
            AIM_SPARK(g_MagicSparkPitch[n], g_MagicSparkYaw[n]);
            THROW_SPARK();
            effect->frameIndex++;
        }
        for (i = 0; i < 4; i++) {
            spark = (MagicFlareSpark*)&g_BattleEffectSlots[BattleEffectRegister(MagicDrawFlareSpark)];
            spread = rand() % 0x1000;
            n = rand() % 0x1000;
            AIM_SPARK(spread, n);
            THROW_SPARK();
        }
    }
    if (effect->frame == SOUND_FRAME) {
        BattleAkaoCommand(AKAO_PLAY_SOUND, BattlePositionToStereoPan(&effect->pos), 0x175);
    } else if (effect->frame == BANG_FRAME) {
        BattleAkaoCommand(AKAO_PLAY_SOUND, BattlePositionToStereoPan(&effect->pos), 0x176);
    }
    if (effect->frame < 10) {
        g_MagicVeilColor.r = g_MagicVeilColor.g = g_MagicVeilColor.b = 255;
        g_MagicVeilColor.cd = 1;
        level = effect->frame * 409;
    } else {
        level = 0x1000;
        if (effect->frame >= FADE_FRAME) {
            level = 0x1000 - (effect->frame - FADE_FRAME) * 682;
            if (level < 0) {
                level = 0;
            }
        }
    }
    if (effect->frame == HIT_FRAME) {
        if ((g_BattleReflectTargetMask >> g_MagicTarget) & 1) {
            event = (TargetSequenceEvent*)BattleEventQueuePush(BATTLE_EVENT_TARGET_REFLECT);
        } else {
            event = (TargetSequenceEvent*)BattleEventQueuePush(BATTLE_EVENT_TARGET_DAMAGE);
        }
        event->target = g_MagicTarget;
    }
    if (effect->frame >= ATTACK_FRAMES) {
        g_MagicVeilColor.cd = 0;
        effect->startFrame = EFFECT_DONE;
    }
    SET_VEIL_LEVEL(level);
    effect->frame++;
}

void MagicStartSuperFlare(void) {
    MagicFlareEffect* effect;
    MagicFlareEffect* explosion;

    effect = CURRENT_EFFECT;
    effect->startFrame = EFFECT_DONE;
    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateSuperFlare)];
    BattleGetPartPosition(g_MagicTarget, g_BattleModels[g_MagicTarget].boneIndices[0], &effect->pos);
    effect->frameIndex = 0;
    effect->size = g_BattleModels[g_MagicTarget].collisionRadius + 0x200;
    if (effect->size > MAX_RADIUS) {
        effect->size = MAX_RADIUS;
    }
    effect->pos.vy = -effect->size;
    explosion = &g_BattleEffectSlots[BattleEffectRegister(MagicStartSuperExplosion)];
    explosion->pos = effect->pos;
    explosion->size = effect->size << 1;
    BattleAkaoCommand(AKAO_PLAY_SOUND, BattlePositionToStereoPan(&effect->pos), 0x174);
}
