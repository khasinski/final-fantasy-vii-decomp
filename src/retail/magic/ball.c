//! PSYQ=3.3 CC1=2.6.3

#include "ball.h"

extern SpriteRenderDesc g_MagicBall;
extern BattleSpriteDesc g_MagicBallGlow;

// One afterimage of the ball.
void MagicDrawBall(void) {
    MagicBallEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 depth = BattleSetBillboardMatrix(&effect->pos, 0xD00, 0)->t[2];

    if (depth > 0) {
#ifdef BALL_DARK
        BattleAddDrawModePrim((u_long*)&g_cDb->ot[depth >> 4], 0x20);
#endif
        g_MagicBall.frameIndex = effect->frame;
        g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicBall, g_cDb->ot, 12, g_MagicPrimBuffer);
    }
    if (!g_BattlePaused) {
        if (++effect->frame >= 5) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// Fly for eight frames and leave an afterimage in each of them.
void MagicUpdateBall(void) {
    MagicBallEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    MagicBallEffect* child;

    if (!g_BattlePaused) {
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBall)];
        child->pos = effect->pos;
        if (++effect->frame >= 8) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// The glow brightens for twenty frames while it shrinks, then keeps its brightness.
void MagicDrawBallGlow(void) {
    MagicBallEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 time = effect->frame;
    s16 scale = -(time * 0x3000) / 40 + 0x3000;
    s32 frame = time;
    s32 depth;

    if (frame < 20) {
        g_MagicBallGlow.r = g_MagicBallGlow.g = g_MagicBallGlow.b = frame * 128 / 20;
    } else {
        frame -= 20;
        if (frame < 20) {
            g_MagicBallGlow.r = g_MagicBallGlow.g = g_MagicBallGlow.b = 128;
        } else {
            effect->startFrame = EFFECT_DONE;
            return;
        }
    }
    depth = BattleSetBillboardMatrix(&effect->pos, scale, effect->depthBias)->t[2];
    if (depth > 0) {
#ifdef BALL_DARK
        BattleAddDrawModePrim((u_long*)&g_cDb->ot[depth >> 4], 0x20);
#endif
        g_MagicPrimBuffer = BattleEffectSpriteAdd(&g_MagicBallGlow, g_cDb->ot, 12, g_MagicPrimBuffer);
    }
    if (!g_BattlePaused) {
        effect->frame++;
    }
}
