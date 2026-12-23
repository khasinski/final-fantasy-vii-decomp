//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 angle;
    s16 kind;
    s16 scale;
    s16 speed;
    s16 target;
    s16 pad1E;
} MagicInkEffect;

extern MagicInkEffect g_BattleEffectSlots[];
extern SpriteRenderDesc g_MagicBlot;
extern SpriteAnim* g_MagicBlotFrames[4];

void MagicDrawBlot(void) {
    MagicInkEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, (s16)(effect->angle * 200), 0);
    g_MagicBlot.frameIndex = effect->frame;
    g_MagicBlot.frames = g_MagicBlotFrames[effect->kind];
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicBlot, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame == g_MagicBlotFrames[effect->kind]->frameCount) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
