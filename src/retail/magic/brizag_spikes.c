//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 angles[2];
    s16 scale;
    s16 pad12;
    s16 length;
    s16 speed;
    s16 duration; // of a spike; here: the ice bursts
    s16 step;
    s16 pad1C[2];
} MagicIceEffect;

extern MagicIceEffect g_BattleEffectSlots[];
#define SPIKE_ROUNDS 6

extern s16 g_MagicSpikePitches[6];
extern s16 g_MagicSpikeYaws[6];
extern s16 g_MagicRoundFrames[SPIKE_ROUNDS];
extern s16 g_MagicRoundLengths[SPIKE_ROUNDS];
extern s16 g_MagicRoundPitches[SPIKE_ROUNDS];
extern s16 g_MagicRoundYaws[SPIKE_ROUNDS];

void MagicDrawSpike(void);
void MagicDrawFadingSpike(void);
void MagicDrawFallingIce(void);
void MagicDrawBurstingIce(void);

// Six rounds of six spikes. Those of the last three stay until the ice breaks.
void MagicSpawnSpikes(void) {
    MagicIceEffect* effect;
    MagicIceEffect* child;
    s32 step;
    s32 size;
    s32 scale;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    effect = CURRENT_EFFECT;
    step = effect->step;
    if (effect->frame == g_MagicRoundFrames[step] && step < SPIKE_ROUNDS) {
        size = effect->scale;
        if (size > 1000) {
            size = 1000;
        }
        scale = (size << 12) / 1250;
        for (i = 0; i < 6; i++) {
            if (step < 3) {
                child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawFadingSpike)];
                child->length = rand() % 2000 + 4000;
                child->duration = g_MagicRoundLengths[step] + (child->length & 3);
                child->speed = child->length / child->duration;
            } else {
                child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSpike)];
                child->length = rand() % 2000 + 4000;
                child->speed = child->length / (g_MagicRoundLengths[step] + (child->length & 3));
                child->duration = 24 - g_MagicRoundFrames[step];
            }
            child->pos = effect->pos;
            child->angles[0] = g_MagicSpikePitches[i] + g_MagicRoundPitches[step];
            child->angles[1] = g_MagicSpikeYaws[i] + g_MagicRoundYaws[step];
            child->scale = scale;
        }
        effect->step = ++step;
    }
    if (effect->frame == 24) {
        BattleFixedPointRampInit(1);
    } else if (effect->frame == 26) {
        BattleFixedPointRampReconfigure(4);
        child = &g_BattleEffectSlots[BattleEffectRegister(effect->duration ? MagicDrawBurstingIce : MagicDrawFallingIce)];
        child->pos = effect->pos;
        child->scale = (effect->scale << 12) / 1000;
        effect->startFrame = EFFECT_DONE;
    }
    if (effect->duration == 0) {
        if (effect->frame < 10) {
            g_BattleStageFarColor.r = g_BattleStageFarColor.g = g_BattleStageFarColor.b = 0;
            g_BattleStageFade = effect->frame * 204;
        } else {
            g_BattleStageFade = 0x800;
        }
    }
    effect->frame++;
}
