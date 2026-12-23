//! PSYQ=3.3 CC1=2.6.3
#include "daisenp.h"

extern SpriteRenderDesc g_MagicPuff;
extern SpriteRenderDesc g_MagicDustSprite;
extern s32 g_MagicWandering;
extern SVECTOR g_MagicDust[DUST_COUNT];
extern SVECTOR g_MagicWindPos;

void MagicStart(s32 targets);

void MagicStartWhirlwind(s32 targets) {
    g_MagicWandering = 0;
    MagicStart(targets);
}

void MagicStartWanderingWhirlwind(s32 targets) {
    g_MagicWandering = 1;
    MagicStart(targets);
}

void MagicDrawPuff(void) {
    MagicWindEffect* effect = CURRENT_EFFECT;
    SVECTOR rotation;
    SVECTOR pos;
    MATRIX matrix;

    g_MagicPuff.frameIndex = effect->frame;
    rotation.vx = 0;
    rotation.vy = effect->angle;
    rotation.vz = 0;
    RotMatrix(&rotation, &matrix);
    pos.vx = effect->radius;
    pos.vy = 0;
    pos.vz = 0;
    ApplyMatrixSV(&matrix, &pos, &pos);
    pos.vx += effect->pos.vx;
    pos.vy += effect->pos.vy;
    pos.vz += effect->pos.vz;
    BattleSetBillboardMatrix(&pos, effect->size, -(effect->size >> 2));
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicPuff, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= PUFF_FRAMES) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->pos.vy += effect->rise;
        effect->angle -= effect->spin;
        effect->size += effect->size >> 8;
        effect->radius += effect->growth;
        effect->growth += effect->growth >> 4;
        effect->frame++;
    }
}

// The dust is drawn towards the wind.
void MagicDrawDust(void) {
    MagicWindEffect* effect = CURRENT_EFFECT;
    VECTOR direction;
    s32 distance;
    s32 dust;
    s32 i;

    g_MagicDustSprite.frameIndex = effect->frame;
    dust = effect->first;
    for (i = 0; i < DUST_PER_FRAME; i++) {
        if (!g_BattlePaused) {
            direction.vx = g_MagicWindPos.vx - g_MagicDust[dust].vx;
            direction.vy = g_MagicWindPos.vy - g_MagicDust[dust].vy;
            direction.vz = g_MagicWindPos.vz - g_MagicDust[dust].vz;
            distance = SquareRoot0(VectorNormal(&direction, &direction)) >> 5;
            g_MagicDust[dust].vx += (distance * direction.vx) >> 12;
            g_MagicDust[dust].vy += (distance * direction.vy) >> 12;
            g_MagicDust[dust].vz += (distance * direction.vz) >> 12;
        }
        BattleSetBillboardMatrix(&g_MagicDust[dust], g_MagicDust[dust].pad, -(g_MagicDust[dust].pad >> 2));
        g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicDustSprite, g_cDb->ot, 12, g_MagicPrimBuffer);
        if (++dust >= DUST_COUNT) {
            dust = 0;
        }
    }
    if (effect->frame >= PUFF_FRAMES) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->frame++;
    }
}
