//! PSYQ=3.3 CC1=2.6.3
#include "brizag2.h"
#include "ice_spike.h"

extern MagicSpikeEffect g_BattleEffectSlots[];

// Pushed in from outside, and gone at once.
void MagicDrawSpike(void) {
    SVECTOR angles;
    SVECTOR unused1; // the original reserves this space
    SVECTOR back;
    MATRIX matrix;
    MATRIX unused2; // the original reserves this space
    VECTOR scale;
    MagicSpikeEffect* effect = CURRENT_EFFECT;

    PLACE_SPIKE();
    SPIKE_MODEL->model = g_MagicSpikeModel;
    SPIKE_MODEL->flags = MODEL_SEMI_TRANS;
    SPIKE_MODEL->color = 0x80;
    SPIKE_MODEL->uvOffset = 0;
    SPIKE_MODEL->tpage = 0x20;
    SPIKE_MODEL->clut = 0;
    g_MagicPrimBuffer = BattleModelAddPrims(SPIKE_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= effect->duration) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        PUSH_SPIKE();
        effect->frame++;
    }
}

// Fades for its last six frames.
void MagicDrawFadingSpike(void) {
    SVECTOR angles;
    SVECTOR unused1; // the original reserves this space
    SVECTOR back;
    MATRIX matrix;
    MATRIX unused2; // the original reserves this space
    VECTOR scale;
    MagicSpikeEffect* effect = CURRENT_EFFECT;
    s32 level;

    PLACE_SPIKE();
    SPIKE_MODEL->model = g_MagicSpikeModel;
    SPIKE_MODEL->flags = MODEL_SEMI_TRANS;
    SPIKE_MODEL->uvOffset = 0;
    SPIKE_MODEL->color = level = 0x80;
    SPIKE_MODEL->tpage = 0x20;
    SPIKE_MODEL->clut = 0;
    if (effect->frame >= effect->duration) {
        SPIKE_MODEL->color = level - (effect->frame - effect->duration) * 21;
    }
    g_MagicPrimBuffer = BattleModelAddPrims(SPIKE_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= effect->duration + SPIKE_FADE_FRAMES) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        PUSH_SPIKE();
        effect->frame++;
    }
}
