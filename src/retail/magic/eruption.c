//! PSYQ=3.3 CC1=2.6.3
#define MAGIC_CAMERA_RECHECK_PAUSE // g_BattlePaused is volatile here too

#include "eruption.h"

// Size of a new particle. Lava comes up larger and gets smaller with time.
#ifndef ERUPTION_SCALE
#define ERUPTION_SCALE(size, frame) ((size) * 512 + 0x800)
#endif

MagicParticle* MagicNewParticle(void) {
    s16 i;

    for (i = 0; i < ERUPTION_PARTICLES; i++) {
        if (g_MagicParticles[i].active == 0) {
            g_MagicParticles[i].active = 1;
            g_MagicParticles[i].frame = 0;
            return &g_MagicParticles[i];
        }
    }
    return NULL;
}

// Draw the particles, throw up new ones for sixty frames and let all of them fall.
void MagicDrawEruption(void) {
    MagicEruptionEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    MagicParticle* particle;
    s16 angle;
    s16 radius;
    s16 count;
    s16 vy;
    s16 i;

    for (i = 0; i < ERUPTION_PARTICLES; i++) {
        if (g_MagicParticles[i].active == 1) {
            g_MagicParticle.color.r = g_MagicParticle.color.g = g_MagicParticle.color.b =
                0x80 - g_MagicParticles[i].frame * 8;
            BattleSetBillboardMatrix(&g_MagicParticles[i].pos, g_MagicParticles[i].scale, 0);
            g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicParticle, g_cDb->ot, 12, g_MagicPrimBuffer);
        }
    }
    if (!g_BattlePaused) {
        if (effect->frame < 60) {
            for (i = 0; i < (60 - effect->frame) / 5 + 1; i++) {
                particle = MagicNewParticle();
                if (particle != NULL) {
#ifndef ERUPTION_ALL
                    angle = rand() % 4096;
                    radius = rand() % 200;
#endif
                    particle->pos.vx = g_MagicPathStart.vx + ((rcos(angle) * radius) >> 12);
                    particle->pos.vz = g_MagicPathStart.vz + ((rsin(angle) * radius) >> 12);
                    particle->pos.vy = g_MagicPathStart.vy;
                    angle = rand() % 4096;
#ifdef ERUPTION_ALL
                    radius = rand() % 200;
#else
                    radius = rand() % 100;
#endif
                    particle->velocity.vx = (rcos(angle) * radius) >> 12;
                    particle->velocity.vz = (rsin(angle) * radius) >> 12;
                    particle->velocity.vy = ((rsin(effect->frame << 10) * 20) >> 12) + (s16)(effect->frame * 2 - 350);
                    particle->scale = ERUPTION_SCALE(rand() % 4, effect->frame);
                }
            }
        }
        for (i = 0, count = 0, particle = g_MagicParticles; i < ERUPTION_PARTICLES; i++) {
            if (particle->active == 1) {
                particle->pos.vx += particle->velocity.vx;
                particle->pos.vy += particle->velocity.vy;
                particle->pos.vz += particle->velocity.vz;
                vy = particle->velocity.vy;
                particle->velocity.vy += 20;
                if (particle->frame == 0) {
                    if (vy < 0 && particle->velocity.vy >= 0) {
                        particle->frame = 1;
                    }
                } else if (++particle->frame == 16) {
                    particle->active = 0;
                }
                count++;
            }
            particle++;
        }
        if (++effect->frame > 60 && count == 0) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
