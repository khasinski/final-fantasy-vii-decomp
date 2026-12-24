// A list of its own for the many small pieces of an effect, beside that of the battle. Included by alex_sub_pool.c,
// fullcare.c, gospel_particles.c, jaki.c, tupon_particles.c and vahamut0_sub_pool.c, which define PARTICLE_COUNT, their
// own MagicParticle and the two arrays.

#ifndef POOL_OWN_CLEAR
void MagicClearParticles(void) {
    s32 i;

    for (i = 0; i < PARTICLE_COUNT; i++) {
        g_MagicParticleTasks[i] = NULL;
    }
}
#endif

// Takes a free particle.
MagicParticle* MagicAddParticle(MagicParticleTask task) {
    s32 i;

    for (i = 0; i < PARTICLE_COUNT; i++) {
        if (g_MagicParticleTasks[i] == NULL) {
            g_MagicParticleTasks[i] = task;
            g_MagicParticles[i].startFrame = 0;
            g_MagicParticles[i].frame = 0;
            return &g_MagicParticles[i];
        }
    }
    return NULL;
}

// Runs the particles; the effect ends with the last one.
void MagicUpdateParticles(void) {
    EffectPosSlot* effect = (EffectPosSlot*)CURRENT_EFFECT;
    s32 count;
    s32 i;

    count = 0;
    for (i = 0; i < PARTICLE_COUNT; i++) {
        if (g_MagicParticleTasks[i] != NULL) {
            g_MagicParticleTasks[i](&g_MagicParticles[i]);
            if (g_MagicParticles[i].startFrame == EFFECT_DONE) {
                g_MagicParticleTasks[i] = NULL;
            } else {
                count++;
            }
        }
    }
    if (count == 0 && g_BattleEffectCount < 2) {
        effect->startFrame = EFFECT_DONE;
    }
}
