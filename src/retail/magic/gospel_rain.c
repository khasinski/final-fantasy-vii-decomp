//! PSYQ=3.3 CC1=2.6.3
#include "gospel.h"

void MagicDrawDrop(MagicParticle* drop);

// The rain grows, stays and stops again. While it stops, it falls closer to the middle.
void MagicAddRain(void) {
    MagicGospelEffect* effect = CURRENT_EFFECT;
    MagicParticle* drop;
    s32 frame;
    s32 count;
    s32 shift;

    if (!g_BattlePaused) {
        frame = effect->frame;
        if (frame < 22) {
            shift = 0;
            frame = frame * 0x1000 / 22;
            count = frame * 0x1000 >> 12;
        } else if ((frame -= 22) < 18) {
            count = 0x1000;
            shift = 0;
        } else {
            frame -= 18;
            if (frame >= 20) {
                effect->startFrame = EFFECT_DONE;
                return;
            }
            shift = 1;
            frame = frame * 0x1000 / 20;
            count = (0x1000 - frame) * 0x1000 >> 12;
        }
        for (count += (count * effect->frame) & 0xFF; count >= 256;) {
            count -= 256;
            drop = MagicAddParticle(MagicDrawDrop);
            drop->pos.vx = (rand() % 4000 - 2000) >> shift;
            drop->pos.vy = rand() % 500 - 5000;
            drop->pos.vz = (rand() % 4000 - 2000) >> shift;
            drop->velocity.vx = 0;
            drop->velocity.vy = 500;
            drop->velocity.vz = -50;
        }
        effect->frame++;
    }
}
