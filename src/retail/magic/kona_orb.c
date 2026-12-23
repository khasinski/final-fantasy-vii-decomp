//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"


// Slots of their own, laid out like those of the effects.
typedef struct {
    s16 state; // 1 while in use, EFFECT_DONE at its end
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 angle;
    s16 radius;
    s16 scale;
    s16 picture;
    s16 pad1C[2];
} MagicOrb;

extern MagicOrb g_MagicOrbs[];
extern s16 g_MagicOrbIndex;
extern s32 g_MagicOrbFrameCount; // of its animation
extern SpriteRenderDesc g_MagicOrb;
extern SpriteRenderDesc g_MagicMoon;
extern s32 g_MagicMoonFrameCount;

// An orb with a smaller one around it.
void MagicDrawOrb(void) {
    SVECTOR pos;
    MagicOrb* effect = &g_MagicOrbs[g_MagicOrbIndex];

    BattleSetBillboardMatrix(&effect->pos, 0x2000, 0);
    g_MagicOrb.frameIndex = effect->picture;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicOrb, g_cDb->ot, 12, g_MagicPrimBuffer);
    pos.vx = effect->pos.vx + ((rcos(effect->angle) * effect->radius) >> 12);
    pos.vy = effect->pos.vy + ((rsin(effect->angle) * effect->radius) >> 12);
    pos.vz = effect->pos.vz;
    BattleSetBillboardMatrix(&pos, effect->scale, 0);
    g_MagicMoon.frameIndex = effect->frame % g_MagicMoonFrameCount;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicMoon, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        effect->angle += 0x100;
        if (++effect->frame >> 1 == g_MagicOrbFrameCount) {
            effect->state = EFFECT_DONE;
        }
    }
}
