//! PSYQ=3.3 CC1=2.6.3
#include "rising_sparkle.h"
#include "effect_data.h"
#include "effect_prims.h"

// Work area in the scratchpad
typedef struct {
    SVECTOR step;
    MATRIX matrix;
} SparkleWork;

// It turns upwards as it slows down.
void MagicDrawSparkle(void) {
    BattleSpriteDesc sprite = {
        -SPARKLE_SIZE / 2, -SPARKLE_SIZE / 2, 0, 0, SPARKLE_SIZE - 1, SPARKLE_SIZE - 1,
        0x80, 0x80, 0x80, PRIM_POLY_FT4 | PRIM_TRANS, TPAGE(1, 1, 768, 0), getClut(768, 255),
    };
    SparkleWork* work = (SparkleWork*)0x1F800000;
    SVECTOR* step = &work->step;
    MATRIX* matrix = &work->matrix;
    MagicSparkleEffect* effect = CURRENT_EFFECT;
    s32 frame;

    frame = effect->frame;
    if (frame < 13) {
        sprite.r = sprite.g = sprite.b = 0x80;
    } else {
        frame -= 13;
        if (frame < 4) {
            sprite.r = sprite.g = sprite.b = -(frame << 7) / 4 + 0x80;
        } else {
            effect->startFrame = EFFECT_DONE;
            return;
        }
    }
    BattleSetBillboardMatrix(&effect->pos, effect->scale, 0);
    SPARKLE_BUFFER = BattleEffectSpriteAdd(&sprite, g_cDb->ot, 12, SPARKLE_BUFFER);
    if (!g_BattlePaused) {
        effect->frame++;
        step->vx = effect->speed;
        step->vy = 0;
        step->vz = 0;
        RotMatrixYXZ(&effect->rotation, matrix);
        ApplyMatrixSV(matrix, step, step);
        effect->pos.vx += step->vx >> 4;
        effect->pos.vy += step->vy >> 4;
        effect->pos.vz += step->vz >> 4;
        effect->speed -= (effect->speed * SPARKLE_DRAG) >> 4;
        effect->rotation.vz += ((-0x400 - effect->rotation.vz) * SPARKLE_DRAG) >> 4;
        effect->rotation.vx += effect->spin;
    }
}
