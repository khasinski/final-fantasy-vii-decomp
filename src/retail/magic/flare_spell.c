//! PSYQ=3.3 CC1=2.6.3
#include "flare_spell.h"

extern s16 g_MagicSparkPitch[];
extern s16 g_MagicSparkYaw[];
extern s32 g_MagicTarget;

void MagicStartExplosion(void) {
    MagicFlareEffect* effect;
    MagicFlareEffect* glow;
    MagicFlareEffect* child;

    if (g_BattlePaused) {
        return;
    }
    effect = CURRENT_EFFECT;
    if (effect->frame == 44) {
        glow = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawFlareGlow)];
        glow->pos = effect->pos;
        glow->pos.vy = 0;
        glow->size = 0;
        glow->growth = (effect->size << 12) / 6912;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawFlareShell)];
        child->pos = glow->pos;
        child->angle = 0;
        child->phase = 0;
        child->spin = -0x80;
        child->size = 0;
        child->growth = (effect->size << 12) / 17200;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawFlareOuterShell)];
        child->pos = glow->pos;
        child->angle = 0;
        child->phase = 0;
        child->spin = -0x40;
        child->size = 0;
        child->growth = (effect->size << 12) / 23600;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawFlareRays)];
        child->pos = glow->pos;
        child->pos.vy = -(effect->size >> 1);
        child->angle = 0;
        child->phase = 0;
        child->spin = -0x80;
        child->size = 0;
        child->growth = (effect->size << 12) / 18000;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawFlareRays)];
        child->pos = glow->pos;
        child->pos.vy = -(effect->size >> 1);
        child->angle = 0;
        child->phase = 0x200;
        child->spin = -0x40;
        child->size = 0;
        child->growth = (effect->size << 12) / 19200;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawFlareBurst)];
        child->pos = glow->pos;
        child->pos.vy = -(effect->size >> 1);
        child->frameIndex = 0;
        child->spin = effect->size >> 3;
        child->size = 0;
        child->growth = (effect->size << 12) / 9216;
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

void MagicUpdateFlare(void) {
    MagicFlareEffect* effect;
    MagicFlareEffect* glint;
    MagicFlareSpark* spark;
    SVECTOR rotation;
    SVECTOR offset;
    MATRIX matrix;
    s32 radius; // later the index of a spark: with a variable of its own the code differs
    s32 i;
    s16 level;

    if (g_BattlePaused) {
        return;
    }
    effect = CURRENT_EFFECT;
    // Sparks fly from all sides into the target...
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
        spark->depthBias = -(effect->size >> 2);
        spark->outward = 0;
        effect->frameIndex++;
    }
    if (effect->frame >= 25 && effect->frame < 37) {
        s32 diameter = 2600;

        radius = 1300;
        for (i = 0; i < 2; i++) {
            glint = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawFlareGlint)];
            glint->pos.vx = effect->pos.vx + rand() % diameter - radius;
            glint->pos.vy = effect->pos.vy + rand() % diameter - radius;
            glint->pos.vz = effect->pos.vz + rand() % diameter - radius;
        }
    }
    // ...and fly apart in the explosion.
    if (effect->frameIndex < FLARE_SPARK_COUNT + FLARE_BURST_COUNT && effect->frame >= 46) {
        for (i = 0; i < 4; i++) {
            radius = effect->frameIndex - FLARE_SPARK_COUNT;
            spark = (MagicFlareSpark*)&g_BattleEffectSlots[BattleEffectRegister(MagicDrawFlareSpark)];
            rotation.vx = g_MagicSparkPitch[radius];
            rotation.vy = g_MagicSparkYaw[radius];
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
            spark->depthBias = 0;
            spark->size = rand() % 0x1C00 + 0x400;
            spark->outward = 1;
            effect->frameIndex++;
        }
    }
    if (effect->frame == 24) {
        BattleAkaoCommand(AKAO_PLAY_SOUND, BattlePositionToStereoPan(&effect->pos), 0x175);
    } else if (effect->frame == 45) {
        BattleAkaoCommand(AKAO_PLAY_SOUND, BattlePositionToStereoPan(&effect->pos), 0x176);
    }
    if (effect->frame < 10) {
        g_BattleStageTint.color.r = 32;
        g_BattleStageTint.color.g = g_BattleStageTint.color.b = 0;
        level = effect->frame * 358;
    } else {
        level = 0xE00;
        if (effect->frame >= 64) {
            level = 0xE00 - (effect->frame - 64) * 597;
            if (level < 0) {
                level = 0;
            }
        }
    }
    if (effect->frame == 58) {
        BattleQueueTargetImpact(g_MagicTarget);
    }
    if (effect->frame >= 70) {
        level = 0;
        g_BattleStageTint.color.r = 0;
        effect->startFrame = EFFECT_DONE;
    }
    g_BattleStageTint.level = level;
    effect->frame++;
}

void MagicBeginAnimation(void) {
    MagicFlareEffect* effect;
    MagicFlareEffect* explosion;

    effect = CURRENT_EFFECT;
    effect->startFrame = EFFECT_DONE;
    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateFlare)];
    BattleGetPartPosition(g_MagicTarget, g_BattleModels[g_MagicTarget].boneIndices[0], &effect->pos);
    effect->frameIndex = 0;
    effect->size = g_BattleModels[g_MagicTarget].collisionRadius + 0x200;
    if (effect->size > MAX_TARGET_RADIUS) {
        effect->size = MAX_TARGET_RADIUS;
    }
    effect->pos.vy = -effect->size;
    explosion = &g_BattleEffectSlots[BattleEffectRegister(MagicStartExplosion)];
    explosion->pos = effect->pos;
    explosion->size = effect->size << 1;
}

void MagicStart(s32 targets) {
    s32 count;
    s32 i;

    START_PAGE_TASK();
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    for (i = 0, count = 0; i < NUM_BATTLE_ACTOR; i++) {
        if ((targets >> i) & 1) {
            count++;
            if (count == 1) {
                g_MagicTarget = i;
            }
        }
    }
    BattleEffectRegister(MagicBeginAnimation);
    BattleAkaoCommand(AKAO_PLAY_SOUND, BattleEntityGetStereoPan(targets), 0x174);
}
