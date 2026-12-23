//! PSYQ=3.3 CC1=2.6.3
#include "biora.h"

extern SpriteRenderDesc g_MagicBubble;
extern SpriteRenderDesc g_MagicSplash;

#include "bio_bubble.c"

#include "bio_splash.c"

void MagicUpdateBubbles(void) {
    MagicBioraEffect* effect = CURRENT_EFFECT;
    MagicBioraEffect* child;
    s32 spread;
    s32 frame;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame >= 0 && effect->frame < 15) {
        if (effect->frame % 4 == 0) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBubble)];
            spread = 500;
            child->pos.vx = effect->pos.vx - spread + rand() % 1000;
            child->pos.vy = 0;
            child->pos.vz = effect->pos.vz - spread + rand() % 1000;
            child->size = rand() % 1280 + 0x1000;
            child->speed = rand() % 90 + 60;
        }
        if (effect->frame >= 0 && effect->frame < 15 && effect->frame % 2 == 0) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSplash)];
            child->pos.vx = effect->pos.vx + rand() % 800 - 400;
            child->pos.vy = effect->pos.vy + rand() % 800 - 400;
            child->pos.vz = effect->pos.vz + rand() % 800 - 400;
            child->size = rand() % 2304 + 0x700;
        }
    }
    frame = effect->frame;
    if (frame == 15) {
        BattleQueueTargetImpact(effect->target);
        if (effect->frame == frame) {
            effect->startFrame = EFFECT_DONE;
        }
    }
    effect->frame++;
}
