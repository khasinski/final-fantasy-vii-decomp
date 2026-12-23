//! PSYQ=3.3 CC1=2.6.3
#include "catastro.h"

#define JUMP_HEIGHT 10000
#define ACTOR_HIDDEN 2

typedef struct {
    u8 pad0[0xC];
    u16 flags;
    u8 padE[0x66];
} MagicActorState;

extern MagicActorState g_BattleActorStates[];

void MagicAddSparkles(void);

// The caster jumps out of the picture, hides there and falls back at the end.
void MagicMoveCaster(void) {
    MagicSpriteEffect* effect = CURRENT_EFFECT;
    s32 frame;

    if (!g_BattlePaused) {
        frame = effect->frame + 1;
        if (frame < 54) {
        } else if ((frame -= 54) < 10) {
            if (frame == 0) {
                BattleEffectRegister(MagicAddSparkles);
            }
            g_BattleModels[g_MagicCaster].rootTrans.vy = frame * frame * 100 - frame * 2000;
        } else if ((frame -= 10) < 19) {
        } else if ((frame -= 19) < 115) {
            if (frame == 49) {
                g_BattleActorStates[g_MagicCaster].flags |= ACTOR_HIDDEN;
            } else if (frame == 114) {
                g_BattleActorStates[g_MagicCaster].flags &= ~ACTOR_HIDDEN;
            }
        } else if ((frame -= 115) < 10) {
            g_BattleModels[g_MagicCaster].rootTrans.vy = frame * frame * 100 - JUMP_HEIGHT;
        } else {
            BattleEffectRegister(MagicAddSparkles);
            g_BattleModels[g_MagicCaster].rootTrans.vy = 0;
            effect->startFrame = EFFECT_DONE;
            return;
        }
        effect->frame++;
    }
}

void MagicFadeStage(void) {
    MagicSpriteEffect* effect = CURRENT_EFFECT;

    if (!g_BattlePaused) {
        if (effect->frame == 0) {
            BattleFixedPointRampInit(4);
        }
        if (effect->frame == 4) {
            g_BattleStageFade = 0;
        }
        if (effect->frame == 5) {
            BattleFixedPointRampReconfigure(5);
            effect->startFrame = EFFECT_DONE;
        }
        effect->frame++;
    }
}
