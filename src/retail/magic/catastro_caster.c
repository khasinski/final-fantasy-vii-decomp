//! PSYQ=3.3 CC1=2.6.3
#include "catastro.h"

#define JUMP_HEIGHT 10000
#define ACTOR_ANIM_STOPPED 2 // the animation of the actor stands still

typedef struct {
    u8 pad0[0xC];
    u16 flags;
    u8 padE[0x66];
} MagicActorState;

extern MagicActorState g_BattleActorStates[];

void MagicAddSparkles(void);

// The caster jumps out of the picture, waits there and falls back at the end.
void MagicMoveCaster(void) {
    MagicCatastroEffect* effect = CURRENT_EFFECT;
    s32 frame;

    if (!g_BattlePaused) {
        frame = effect->frame + 1;
        if (frame < PHASE_DRAW) {
        } else if ((frame -= PHASE_DRAW) < PHASE_JUMP) {
            if (frame == 0) {
                BattleEffectRegister(MagicAddSparkles);
            }
            g_BattleModels[g_MagicCaster].rootTrans.vy = frame * frame * 100 - frame * 2000;
        } else if ((frame -= PHASE_JUMP) < PHASE_WAIT) {
        } else if ((frame -= PHASE_WAIT) < PHASE_BEAM) {
            if (frame == 49) {
                g_BattleActorStates[g_MagicCaster].flags |= ACTOR_ANIM_STOPPED;
            } else if (frame == PHASE_BEAM - 1) {
                g_BattleActorStates[g_MagicCaster].flags &= ~ACTOR_ANIM_STOPPED;
            }
        } else if ((frame -= PHASE_BEAM) < PHASE_LAND) {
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

// Whitens the whole screen, and gives the stage its light back while nothing can be seen.
void MagicFadeStage(void) {
    MagicCatastroEffect* effect = CURRENT_EFFECT;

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
