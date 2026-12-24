//! PSYQ=3.3 CC1=2.6.3
#include "vahamut2.h"
#include "model_prims.h"

extern SpriteRenderDesc g_MagicBoltSprite;
extern SpriteAnim g_MagicBoltAnim;
extern SpriteRenderDesc g_MagicDustSprite;
extern SpriteAnim g_MagicDustAnim;

#define RIM_CORNERS 24
#define RIM_OFFSET 0x188 // of the first corner of the rim in the vertex pool of the ground

// A jagged bolt that stands on the ground. Its page subtracts, so it is dark; all bolts end by the 45th frame.
void MagicDrawBolt(void) {
    Vahamut2Effect* effect = CURRENT_EFFECT;
    s32 depth = MagicSetSpriteMatrix(&effect->pos, effect->scale, -1000)->t[2];

    if (depth > 0) {
        // The draw mode goes to the entry's content instead of its address, so it is lost.
        BattleAddDrawModePrim((u_long*)g_cDb->ot[depth >> 4], BLEND_ADD);
        g_MagicBoltSprite.frameIndex = effect->frame;
        g_BattlePrim = BattleSpriteAnimAdd(&g_MagicBoltSprite, g_cDb->ot, 12, g_BattlePrim);
    }
    if (!g_BattlePaused) {
        if (++effect->frame >= (u8)g_MagicBoltAnim.frameCount || effect->frame + effect->startFrame >= 45) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// Sets a random point on the rim of the ground.
void MagicSetRimPoint(SVECTOR* pos) {
    u8* pool = MODEL_POOL(g_MagicGroundModel);
    SVECTOR* from;
    SVECTOR* to;
    s32 t;
    s32 rest;

    t = rand() % RIM_CORNERS;
    from = MODEL_VERTEX(pool, t * sizeof(SVECTOR) + RIM_OFFSET);
    to = MODEL_VERTEX(pool, (t + 1) % RIM_CORNERS * sizeof(SVECTOR) + RIM_OFFSET);
    t = rand() & 0xFFF;
    rest = 0x1000 - t;
    pos->vx = (from->vx * t + to->vx * rest) >> 12;
    pos->vy = (from->vy * t + to->vy * rest) >> 12;
    pos->vz = (from->vz * t + to->vz * rest) >> 12;
}

// More and more bolts stand up from the rim of the ground.
void MagicSpawnBolts(void) {
    Vahamut2Effect* effect = CURRENT_EFFECT;
    Vahamut2Effect* child;
    s32 frame;
    s32 rate;

    if (!g_BattlePaused) {
        frame = effect->frame;
        if (frame < 20) {
            rate = ((((frame << 12) / 20) * 0x80) >> 12) + 0x80;
        } else {
            frame -= 20;
            if (frame < 25) {
                rate = 0x100;
            } else {
                effect->startFrame = EFFECT_DONE;
                return;
            }
        }
        ADD_FRACTION(rate, effect->frame);
        while (rate >= ONE_PIECE) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBolt)];
            child->startFrame = effect->frame;
            MagicSetRimPoint(&child->pos);
            child->scale = rand() % 0x1000 + 0x3000;
            rate -= ONE_PIECE;
        }
        effect->frame++;
    }
}

// A cloud of dust; ends with its animation, also during a pause.
void MagicDrawDust(void) {
    Vahamut2Effect* effect = CURRENT_EFFECT;

    MagicSetSpriteMatrix(&effect->pos, effect->scale, 0);
    g_MagicDustSprite.frameIndex = effect->frame | SPRITE_CLUT_BIAS;
    g_BattlePrim = BattleSpriteAnimAdd(&g_MagicDustSprite, g_cDb->ot, 12, g_BattlePrim);
    if (++effect->frame >= (u8)g_MagicDustAnim.frameCount) {
        effect->startFrame = EFFECT_DONE;
    }
}

// Four frames with four clouds of dust each, when the ground breaks.
void MagicSpawnDust(void) {
    Vahamut2Effect* effect = CURRENT_EFFECT;
    Vahamut2Effect* child;
    s32 rate;

    if (!g_BattlePaused) {
        rate = 4 * ONE_PIECE;
        ADD_FRACTION(rate, effect->frame);
        while (rate >= ONE_PIECE) {
            rate -= ONE_PIECE;
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawDust)];
            MagicSetRimPoint(&child->pos);
            child->scale = rand() % 0x3000 + 0x5000;
        }
        if (++effect->frame >= 4) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
