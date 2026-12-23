//! PSYQ=3.3 CC1=2.6.3
#include "brizag.h"

extern MagicIceEffect g_BattleEffectSlots[];
#define PILLARS 18
#define PILLAR_SPAWN_FRAMES 4
#define SPIKES_FRAME 20
#define STAGE_FADE_FRAMES 10
#define ATTACK_FRAMES 50
#define MAX_ICE_SIZE 0x66C

// All words of a slot but the first one.
#define COPY_EFFECT_WORD(to, from, i) ((s32*)&(to)->pos)[i] = ((s32*)&(from)->pos)[i]

extern MagicIceEffect g_MagicPillars[PILLARS]; // startFrame: when to add it
extern u8 g_MagicTim[];
extern MagicIceEffect* g_MagicPageTask;

s32 BattleEntityGetStereoPan(s32 targets);
void MagicSpawnSpikes(void);
void MagicDrawPillar(void);
void MagicSelectPage(void);

// On several targets: pillars of light first.
void MagicUpdateAttack(void) {
    MagicIceEffect* effect;
    MagicIceEffect* pillar;
    MagicIceEffect* child;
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
        child->burst = 1;
        child->step = 0;
        BattleAkaoCommand(AKAO_PLAY_SLOT2, BattleEntityGetStereoPan(g_MagicTargets), 0x79);
    }
    if (effect->frame < STAGE_FADE_FRAMES) {
        g_BattleStageFarColor.r = g_BattleStageFarColor.g = g_BattleStageFarColor.b = 0;
        g_BattleStageFade = effect->frame * 204;
    } else {
        g_BattleStageFade = 0x800;
    }
    if (effect->frame >= ATTACK_FRAMES) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

// One target: the ice encloses it and falls apart. More targets: one large block bursts.
void MagicBeginAttack(void) {
    MagicIceEffect* effect;
    s32 count;
    s32 target;
    s32 i;

    for (i = 0, count = 0; i < NUM_BATTLE_ACTOR; i++) {
        if ((1 << i) & g_MagicTargets) {
            count++;
            if (count == 1) {
                target = i;
            }
        }
    }
    effect = CURRENT_EFFECT;
    effect->startFrame = EFFECT_DONE;
    ICE_WORK->model = g_MagicIce;
    ICE_WORK->opz = 10;
    ICE_WORK->lag = 12;
    if (count == 1) {
        effect = &g_BattleEffectSlots[BattleEffectRegister(MagicSpawnSpikes)];
        BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &effect->pos);
        effect->scale = g_BattleModels[target].collisionRadius + 0x100;
        if (effect->scale > MAX_ICE_SIZE) {
            effect->scale = MAX_ICE_SIZE;
        }
        effect->step = 0;
        effect->burst = 0;
        MagicInitFalling(ICE_WORK);
        BattleAkaoCommand(AKAO_PLAY_SOUND, BattleEntityGetStereoPan(g_MagicTargets), 0x79);
    } else {
        effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateAttack)];
        BattleEntityGetCenter(g_MagicTargets, &effect->pos);
        effect->pos.vy = -0x500;
        effect->scale = 0x700;
        g_MagicCenter = effect->pos;
        MagicInitBurst(ICE_WORK);
        BattleAkaoCommand(AKAO_PLAY_SLOT1, BattleEntityGetStereoPan(g_MagicTargets), 0xA3);
    }
}

void MagicStart(s32 targets) {
    g_MagicPageTask = &g_BattleEffectSlots[BattleEffectRegister(MagicSelectPage)];
    BattleSetLoadTimToVram(g_MagicTim, 0, 0, 0);
    BattleEffectRegister(MagicBeginAttack);
    g_MagicTargets = targets;
}
