//! PSYQ=3.3 CC1=2.6.3
#include "card_sparkle.h"
#include "effect_prims.h"

#define SPAWN_FRAMES 30

#define SCRATCH_SPRITE ((BattleSpriteDesc*)0x1F800000)

extern u8 g_MagicSparkleColumns[];

void MagicDrawSparkle(void) {
    MagicSparkleEffect* effect = CURRENT_EFFECT;
    s32 frame;

    BattleSetBillboardMatrix(&effect->pos, effect->scale, -500);
    SCRATCH_SPRITE->x = SCRATCH_SPRITE->y = -16;
    SCRATCH_SPRITE->u = g_MagicSparkleColumns[effect->frame];
    SCRATCH_SPRITE->v = effect->row;
    SCRATCH_SPRITE->w = 31;
    SCRATCH_SPRITE->h = 31;
    SCRATCH_SPRITE->tpage = effect->tpage;
    *(u32*)&SCRATCH_SPRITE->r = FT4_GREY_TRANS;
    SCRATCH_SPRITE->clut = effect->clut;
    g_MagicPrimBuffer = BattleEffectSpriteAdd(SCRATCH_SPRITE, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        frame = ++effect->frame;
        if (effect->row == 0x80 ? frame >= 8 : frame >= 9) { // the last row has one picture less
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// Two sparkles a frame, on random parts of the target.
void MagicUpdateSparkles(void) {
    MagicSparkleEffect* effect = CURRENT_EFFECT;
    MagicSparkleEffect* sparkle;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    for (i = 0; i < 2; i++) {
        effect->part = (effect->part + (rand() & 3) + 1) % g_BattleModels[effect->target].numBones;
        sparkle = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSparkle)];
        BattleGetPartPosition(effect->target, effect->part, &sparkle->pos);
        sparkle->pos.vx += -250 + rand() % 500;
        sparkle->pos.vy += -250 + rand() % 500;
        sparkle->pos.vz += -250 + rand() % 500;
        sparkle->row = effect->row;
        sparkle->clut = effect->clut;
        sparkle->scale = (rand() & 0xFFF) + 0x1000;
        sparkle->tpage = effect->tpage;
    }
    if (++effect->frame >= SPAWN_FRAMES) {
        BattleQueueTargetImpact(effect->target);
        effect->startFrame = EFFECT_DONE;
    }
}
