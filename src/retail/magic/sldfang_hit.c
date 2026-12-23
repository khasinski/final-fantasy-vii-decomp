//! PSYQ=3.3 CC1=2.6.3
#include "sldfang.h"

#define SPARK_SCALE 0xDDD
#define HIT_SPARKS 8
#define BIG_HIT_SPARKS 11

extern VECTOR g_MagicForward;

// Fills the next places of the ring of sparks: they start near the effect and fly back at the attacker.
#define THROW_SPARKS(number)                                                                                           \
    index = g_MagicNextSpark;                                                                                          \
        sparks = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSparks)];                                          \
        scale = SPARK_SCALE;                                                                                           \
        sparks->velocity.vx = number;                                                                                  \
        sparks->size = index;                                                                                          \
        angles.vx = 0;                                                                                                 \
        angles.vy = g_BattleModels[g_MagicCaster].rootRot.vy;                                                          \
        angles.vz = 0;                                                                                                 \
        RotMatrix(&angles, &matrix);                                                                                   \
        for (i = 0; i < number; i++) {                                                                                 \
            direction.vx = rand() % 4096 - 2048;                                                                       \
            direction.vy = rand() % 4096 - 2048;                                                                       \
            direction.vz = -(rand() % 2048 + 2048);                                                                    \
            VectorNormal(&direction, &direction);                                                                      \
            ApplyMatrixLV(&matrix, &direction, &direction);                                                            \
            g_MagicSparks[index].hidden = 0;                                                                           \
            speed = rand() % 260;                                                                                      \
            g_MagicSparks[index].pos.vx = effect->pos.vx + (speed * direction.vx >> 12);                               \
            g_MagicSparks[index].pos.vy = effect->pos.vy + (speed * direction.vy >> 12);                               \
            g_MagicSparks[index].pos.vz = effect->pos.vz + (speed * direction.vz >> 12);                               \
            speed = rand() % 120 + 290;                                                                                \
            g_MagicSparks[index].velocity.vx = speed * direction.vx >> 12;                                             \
            g_MagicSparks[index].velocity.vy = speed * direction.vy >> 12;                                             \
            g_MagicSparks[index].velocity.vz = speed * direction.vz >> 12;                                             \
            speed = rand() % 3072 + 3072;                                                                              \
            g_MagicSparks[index].size = scale * speed >> 12;                                                           \
            index++;                                                                                                   \
            if (index >= SPARKS) {                                                                                     \
                index = 0;                                                                                             \
            }                                                                                                          \
        }                                                                                                              \
        g_MagicNextSpark = index

// Throws a group of sparks back at the attacker for three frames.
void MagicAddHitSparks(void) {
    SVECTOR angles;
    MATRIX matrix;
    VECTOR direction;
    VECTOR side; // unused: left over, MagicAddBigHitSparks spreads its dust by it
    MagicFangEffect* effect;
    MagicFangEffect* sparks;
    s32 index;
    s32 speed;
    s32 scale;
    s32 i;

    if (!g_BattlePaused) {
        effect = CURRENT_EFFECT;
        if (effect->frame >= 0 && effect->frame < 3) {
            THROW_SPARKS(HIT_SPARKS);
        }
        if (effect->frame >= 6) {
            effect->startFrame = EFFECT_DONE;
        }
        effect->frame++;
    }
}

// The same with more sparks, and with dust on the ground.
void MagicAddBigHitSparks(void) {
    SVECTOR angles;
    MATRIX matrix;
    VECTOR direction;
    VECTOR side;
    MagicFangEffect* effect;
    MagicFangEffect* dust;
    MagicFangEffect* sparks;
    s32 index;
    s32 speed;
    s32 range;
    s32 scale;
    s32 i;

    if (!g_BattlePaused) {
        effect = CURRENT_EFFECT;
        if (effect->frame >= 1 && effect->frame < 5) {
            scale = 0x2333;
            angles.vx = 0;
            angles.vy = g_BattleModels[g_MagicCaster].rootRot.vy;
            angles.vz = 0;
            RotMatrix(&angles, &matrix);
            ApplyMatrixLV(&matrix, &g_MagicForward, &direction);
            range = 0x600;
            for (i = 0; i < 4; i++) {
                dust = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawDust)];
                side.vx = rand() % 4096 - 2048;
                side.vy = 0;
                side.vz = rand() % 2048;
                VectorNormal(&side, &side);
                ApplyMatrixLV(&matrix, &side, &side);
                speed = (range >> 1) + rand() % range;
                dust->pos.vx = effect->pos.vx + (speed * side.vx >> 12);
                dust->pos.vy = -80;
                dust->pos.vz = effect->pos.vz + (speed * side.vz >> 12);
                speed = rand() % 160 + 100;
                dust->velocity.vx = speed * direction.vx >> 12;
                dust->velocity.vy = 0;
                dust->velocity.vz = speed * direction.vz >> 12;
                speed = rand() % 3072 + 2560;
                dust->size = scale * speed >> 12;
            }
        }
        if (effect->frame >= 0 && effect->frame < 3) {
            THROW_SPARKS(BIG_HIT_SPARKS);
        }
        if (effect->frame >= 14) {
            effect->startFrame = EFFECT_DONE;
        }
        effect->frame++;
    }
}
