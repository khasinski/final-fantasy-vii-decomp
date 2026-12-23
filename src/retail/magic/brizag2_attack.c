//! PSYQ=3.3 CC1=2.6.3
#include "brizag2.h"

extern MagicIceEffect g_BattleEffectSlots[];
#define PILLARS 18
#define PILLAR_SPAWN_FRAMES 4
#define CRYSTAL_FRAME 18
#define SPIKES_FRAME 20
#define FLARE_FRAME 28
#define ROCK_FRAME 52
#define NEEDLES_FRAME 53
#define WAVE_FRAME 54
#define HIT_FRAME 62
#define ATTACK_FRAMES 70
#define STAGE_FADE_FRAMES 10

// All words of a slot but the first one.
#define COPY_EFFECT_WORD(to, from, i) ((s32*)&(to)->pos)[i] = ((s32*)&(from)->pos)[i]

extern MagicIceEffect g_MagicPillars[PILLARS]; // startFrame: when to add it

void MagicDrawFlare(void);
void MagicDrawCrystal(void);
void MagicDrawRock(void);
void MagicDrawWave(void);
void MagicSpawnSpikes(void);
void MagicSpawnNeedles(void);
void MagicDrawPillar(void);

// Pillars and spikes, a crystal that grows, then a rock falls on it and both break.
void MagicUpdateAttack(void) {
    MagicIceEffect* effect;
    MagicIceEffect* pillar;
    MagicIceEffect* child;
    s32 level;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    effect = CURRENT_EFFECT;
    if (effect->frame < PILLAR_SPAWN_FRAMES) {
        for (i = 0; i < PILLARS; i++) {
            if (effect->frame == g_MagicPillars[i].startFrame) {
                pillar = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawPillar)];
                COPY_EFFECT_WORD(pillar, &g_MagicPillars[i], 0);
                COPY_EFFECT_WORD(pillar, &g_MagicPillars[i], 1);
                COPY_EFFECT_WORD(pillar, &g_MagicPillars[i], 2);
                COPY_EFFECT_WORD(pillar, &g_MagicPillars[i], 3);
                COPY_EFFECT_WORD(pillar, &g_MagicPillars[i], 4);
                COPY_EFFECT_WORD(pillar, &g_MagicPillars[i], 5);
                COPY_EFFECT_WORD(pillar, &g_MagicPillars[i], 6);
            }
        }
    }
    if (effect->frame == SPIKES_FRAME) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicSpawnSpikes)];
        child->pos = effect->pos;
        child->scale = effect->scale;
        child->step = 0;
    }
    if (effect->frame == CRYSTAL_FRAME) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawCrystal)];
        child->pos = effect->pos;
        child->pos.vy = 0;
        child->scale = 0;
        child->growth = (effect->scale << 12) / 9900;
        BattleAkaoCommand(AKAO_PLAY_SLOT2, BattleEntityGetStereoPan(g_MagicTargets), 0x1DF);
    }
    if (effect->frame == FLARE_FRAME) {
        g_BattleEffectSlots[BattleEffectRegister(MagicDrawFlare)].pos = effect->pos;
        ICE_WORK->model = g_MagicRock;
        ICE_WORK->shards = g_MagicRockShards;
        ICE_WORK->center.vx = 0;
        ICE_WORK->center.vy = 900;
        ICE_WORK->center.vz = 0;
        MagicInitShards(ICE_WORK);
        ICE_WORK->model = g_MagicCrystal;
        ICE_WORK->shards = g_MagicCrystalShards;
        ICE_WORK->center.vx = 0;
        ICE_WORK->center.vy = 300;
        ICE_WORK->center.vz = 0;
        MagicInitShards(ICE_WORK);
    }
    if (effect->frame == ROCK_FRAME) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawRock)];
        child->pos = effect->pos;
        child->pos.vy -= 350;
        child->scale = (effect->scale << 12) / 1100;
        child->height = -6000;
        child->fall = 3000;
    }
    if (effect->frame == WAVE_FRAME) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawWave)];
        child->pos = effect->pos;
        child->pos.vy = 0;
        child->scale = 0;
        child->growth = (effect->scale << 12) / 3600;
    }
    if (effect->frame == NEEDLES_FRAME) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicSpawnNeedles)];
        child->pos = effect->pos;
        child->scale = effect->scale;
    }
    if (effect->frame < STAGE_FADE_FRAMES) {
        g_BattleStageFarColor.r = g_BattleStageFarColor.g = g_BattleStageFarColor.b = 0;
        level = effect->frame * 204;
    } else if (effect->frame >= ATTACK_FRAMES - STAGE_FADE_FRAMES) {
        level = 0x800 - (effect->frame - (ATTACK_FRAMES - STAGE_FADE_FRAMES)) * 204;
    } else {
        level = 0x800;
    }
    if (effect->frame == HIT_FRAME) {
        for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
            if ((1 << i) & g_MagicTargets) {
                BattleQueueTargetImpact(i);
            }
        }
    }
    if (effect->frame >= ATTACK_FRAMES) {
        level = 0;
        effect->startFrame = EFFECT_DONE;
    }
    SET_STAGE_FADE(level);
    effect->frame++;
}
