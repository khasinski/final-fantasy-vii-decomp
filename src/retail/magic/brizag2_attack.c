//! PSYQ=3.3 CC1=2.6.3
#include "brizag2.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 pad0C[2];
    s16 scale;
    s16 growth;
    s16 height;
    s16 fall;
    s16 pad18;
    s16 step;
    s16 pad1C[2];
} MagicIceEffect;

extern MagicIceEffect g_BattleEffectSlots[];
// All words of a slot but the first one.
#define COPY_EFFECT_WORD(to, from, i) ((s32*)&(to)->pos)[i] = ((s32*)&(from)->pos)[i]

extern MagicIceEffect g_MagicPillars[18]; // startFrame: when to add it
extern s32 g_MagicCrystal[];
extern s32 g_MagicRock[];
extern MagicShard g_MagicCrystalShards[];
extern MagicShard g_MagicRockShards[];
extern s32 g_MagicTargets;

s32 BattleEntityGetStereoPan(s32 targets);
void MagicDrawFlare(void);
void MagicDrawCrystal(void);
void MagicDrawRock(void);
void MagicDrawWave(void);
void MagicSpawnSpikes(void);
void MagicSpawnNeedles(void);
void MagicDrawPillar(void);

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
    if (effect->frame < 4) {
        for (i = 0; i < 18; i++) {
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
    if (effect->frame == 20) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicSpawnSpikes)];
        child->pos = effect->pos;
        child->scale = effect->scale;
        child->step = 0;
    }
    if (effect->frame == 18) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawCrystal)];
        child->pos = effect->pos;
        child->pos.vy = 0;
        child->scale = 0;
        child->growth = (effect->scale << 12) / 9900;
        BattleAkaoCommand(0x28, BattleEntityGetStereoPan(g_MagicTargets), 0x1DF);
    }
    if (effect->frame == 28) {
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
    if (effect->frame == 52) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawRock)];
        child->pos = effect->pos;
        child->pos.vy -= 350;
        child->scale = (effect->scale << 12) / 1100;
        child->height = -6000;
        child->fall = 3000;
    }
    if (effect->frame == 54) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawWave)];
        child->pos = effect->pos;
        child->pos.vy = 0;
        child->scale = 0;
        child->growth = (effect->scale << 12) / 3600;
    }
    if (effect->frame == 53) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicSpawnNeedles)];
        child->pos = effect->pos;
        child->scale = effect->scale;
    }
    if (effect->frame < 10) {
        g_BattleStageFarColor.r = g_BattleStageFarColor.g = g_BattleStageFarColor.b = 0;
        level = effect->frame * 204;
    } else if (effect->frame >= 60) {
        level = 0x800 - (effect->frame - 60) * 204;
    } else {
        level = 0x800;
    }
    if (effect->frame == 62) {
        for (i = 0; i < 10; i++) {
            if ((1 << i) & g_MagicTargets) {
                BattleQueueTargetImpact(i);
            }
        }
    }
    if (effect->frame >= 70) {
        level = 0;
        effect->startFrame = EFFECT_DONE;
    }
    SET_STAGE_FADE(level);
    effect->frame++;
}
