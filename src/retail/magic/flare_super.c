//! PSYQ=3.3 CC1=2.6.3
#include "flare_spell.h"

extern s16 g_MagicSparkPitch[];
extern s16 g_MagicSparkYaw[];
extern s32 g_MagicTarget;
extern CVECTOR g_MagicVeilColor;
extern s16 g_MagicVeilLevel;
extern s16 g_BattleReflectTargetMask;

// The statement macro ends a scheduling region: a plain assignment or an inline function gives one instruction less.
#define SET_VEIL_LEVEL(level)                                                                                          \
    do {                                                                                                               \
        g_MagicVeilLevel = level;                                                                                      \
    } while (0)

void MagicStartSuperExplosion(void) {
    MagicFlareEffect* effect;
    MagicFlareEffect* ring;
    MagicFlareEffect* child;

    if (g_BattlePaused) {
        return;
    }
    effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    if (effect->frame == 44) {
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
    s16* event;

    if (g_BattlePaused) {
        return;
    }
    effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    // Sparks gather around the target...
    if (effect->frameIndex < FLARE_SPARK_COUNT) {
        spark = (MagicFlareSpark*)&g_BattleEffectSlots[BattleEffectRegister(MagicDrawFlareSpark)];
        rotation.vx = g_MagicSparkPitch[effect->frameIndex];
        rotation.vy = g_MagicSparkYaw[effect->frameIndex];
        rotation.vz = 0;
        RotMatrix(&rotation, &matrix);
        offset.vx = FLARE_SPARK_DISTANCE;
        offset.vy = 0;
        offset.vz = 0;
        ApplyMatrixSV(&matrix, &offset, &offset);
        offset.vx += effect->pos.vx;
        offset.vy += effect->pos.vy;
        offset.vz += effect->pos.vz;
        spark->pos = offset;
        spark->velocity.vx = (effect->pos.vx - offset.vx) / 8;
        spark->velocity.vy = (effect->pos.vy - offset.vy) / 8;
        spark->velocity.vz = (effect->pos.vz - offset.vz) / 8;
        spark->roll = -(effect->size >> 2);
        spark->outward = 0;
        effect->frameIndex++;
    }
    if (effect->frame >= 25 && effect->frame < 37) {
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
    if (effect->frameIndex < FLARE_SPARK_COUNT + FLARE_BURST_COUNT && effect->frame >= 46) {
        for (i = 0; i < 4; i++) {
            n = effect->frameIndex - FLARE_SPARK_COUNT;
            spark = (MagicFlareSpark*)&g_BattleEffectSlots[BattleEffectRegister(MagicDrawFlareSpark)];
            rotation.vx = g_MagicSparkPitch[n];
            rotation.vy = g_MagicSparkYaw[n];
            rotation.vz = 0;
            RotMatrix(&rotation, &matrix);
            offset.vx = FLARE_SPARK_DISTANCE;
            offset.vy = 0;
            offset.vz = 0;
            ApplyMatrixSV(&matrix, &offset, &offset);
            offset.vx += effect->pos.vx;
            offset.vy += effect->pos.vy;
            offset.vz += effect->pos.vz;
            spark->pos = effect->pos;
            spark->velocity.vx = (offset.vx - effect->pos.vx) / 21;
            spark->velocity.vy = (offset.vy - effect->pos.vy) / 21;
            spark->velocity.vz = (offset.vz - effect->pos.vz) / 21;
            spark->roll = 0;
            spark->size = rand() % 0x1C00 + 0x400;
            spark->outward = 1;
            effect->frameIndex++;
        }
        for (i = 0; i < 4; i++) {
            spark = (MagicFlareSpark*)&g_BattleEffectSlots[BattleEffectRegister(MagicDrawFlareSpark)];
            spread = rand() % 0x1000;
            n = rand() % 0x1000;
            rotation.vx = spread;
            rotation.vy = n;
            rotation.vz = 0;
            RotMatrix(&rotation, &matrix);
            offset.vx = FLARE_SPARK_DISTANCE;
            offset.vy = 0;
            offset.vz = 0;
            ApplyMatrixSV(&matrix, &offset, &offset);
            offset.vx += effect->pos.vx;
            offset.vy += effect->pos.vy;
            offset.vz += effect->pos.vz;
            spark->pos = effect->pos;
            spark->velocity.vx = (offset.vx - effect->pos.vx) / 21;
            spark->velocity.vy = (offset.vy - effect->pos.vy) / 21;
            spark->velocity.vz = (offset.vz - effect->pos.vz) / 21;
            spark->roll = 0;
            spark->size = rand() % 0x1C00 + 0x400;
            spark->outward = 1;
        }
    }
    if (effect->frame == 24) {
        BattleAkaoCommand(0x20, BattlePositionToStereoPan(&effect->pos), 0x175);
    } else if (effect->frame == 45) {
        BattleAkaoCommand(0x20, BattlePositionToStereoPan(&effect->pos), 0x176);
    }
    if (effect->frame < 10) {
        g_MagicVeilColor.r = g_MagicVeilColor.g = g_MagicVeilColor.b = 255;
        g_MagicVeilColor.cd = 1;
        level = effect->frame * 409;
    } else {
        level = 0x1000;
        if (effect->frame >= 71) {
            level = 0x1000 - (effect->frame - 71) * 682;
            if (level < 0) {
                level = 0;
            }
        }
    }
    if (effect->frame == 65) {
        if ((g_BattleReflectTargetMask >> g_MagicTarget) & 1) {
            event = BattleEventQueuePush(BATTLE_EVENT_TARGET_REFLECT);
        } else {
            event = BattleEventQueuePush(BATTLE_EVENT_TARGET_DAMAGE);
        }
        *event = g_MagicTarget;
    }
    if (effect->frame >= 77) {
        g_MagicVeilColor.cd = 0;
        effect->startFrame = EFFECT_DONE;
    }
    SET_VEIL_LEVEL(level);
    effect->frame++;
}

void MagicStartSuperFlare(void) {
    MagicFlareEffect* effect;
    MagicFlareEffect* explosion;

    effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    effect->startFrame = EFFECT_DONE;
    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateSuperFlare)];
    BattleGetPartPosition(g_MagicTarget, g_BattleModels[g_MagicTarget].boneIndices[0], &effect->pos);
    effect->frameIndex = 0;
    effect->size = g_BattleModels[g_MagicTarget].collisionRadius + 0x200;
    if (effect->size > 0x76C) {
        effect->size = 0x76C;
    }
    effect->pos.vy = -effect->size;
    explosion = &g_BattleEffectSlots[BattleEffectRegister(MagicStartSuperExplosion)];
    explosion->pos = effect->pos;
    explosion->size = effect->size << 1;
    BattleAkaoCommand(0x20, BattlePositionToStereoPan(&effect->pos), 0x174);
}
