//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR rotation;
    s16 scale;
    s16 width;
    s16 pad18[4];
} MagicOdinEffect;

extern MagicOdinEffect g_BattleEffectSlots[];
typedef struct MagicParticle {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
} MagicParticle;

extern s32 g_MagicRainNext;
extern MagicParticle g_MagicRain[360];

void MagicDrawRainDrop(MagicParticle* drop);

// Starts slowly and pours for the last 120 frames.
void MagicUpdateRain(void) {
    MagicOdinEffect* effect = CURRENT_EFFECT;
    MagicParticle* drop;
    s32 frame;
    s32 count;
    s32 i;
    s32 j;

    if (!g_BattlePaused) {
        if (effect->frame == 0) {
            for (j = 0; j < 360; j++) {
                g_MagicRain[j].startFrame = EFFECT_DONE;
            }
        }
        frame = effect->frame;
        count = 128;
        if (frame >= 110) {
            frame -= 110;
            if (frame < 15) {
                count = (((frame << 12) / 15 * 0xE80) >> 12) + 128;
            } else {
                frame -= 15;
                if (frame < 120) {
                    count = 0xF00;
                } else {
                    effect->startFrame = EFFECT_DONE;
                    return;
                }
            }
        }
        count += (count * effect->frame) & 0xFF;
        while (count >= 256) {
            drop = &g_MagicRain[g_MagicRainNext];
            drop->startFrame = 0;
            drop->frame = 0;
            g_MagicRainNext = (g_MagicRainNext + 1) % 360;
            count -= 256;
            drop->pos.vx = rand() % 9000 - 4500;
            drop->pos.vy = rand() % 500 - 5000;
            drop->pos.vz = rand() % 5000;
            drop->velocity.vx = 0;
            drop->velocity.vy = 500;
            drop->velocity.vz = -50;
        }
        effect->frame++;
    }
    for (i = 0; i < 360; i++) {
        if (g_MagicRain[i].startFrame != EFFECT_DONE) {
            MagicDrawRainDrop(&g_MagicRain[i]);
        }
    }
}
