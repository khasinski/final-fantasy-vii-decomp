//! PSYQ=3.3 CC1=2.6.3
#include "brizag.h"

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
    s16 burst; // or a duration
    s16 step;
    s16 pad1C[2];
} MagicIceEffect;

extern MagicIceEffect g_BattleEffectSlots[];
// All words of a slot but the first one.
#define COPY_EFFECT_WORD(to, from, i) ((s32*)&(to)->pos)[i] = ((s32*)&(from)->pos)[i]

extern MagicIceEffect g_MagicPillars[18]; // startFrame: when to add it
extern s32 g_MagicIce[];
extern s32 g_MagicTargets;
extern SVECTOR g_MagicCenter;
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
        child->burst = 1;
        child->step = 0;
        BattleAkaoCommand(0x28, BattleEntityGetStereoPan(g_MagicTargets), 0x79);
    }
    if (effect->frame < 10) {
        g_BattleStageFarColor.r = g_BattleStageFarColor.g = g_BattleStageFarColor.b = 0;
        g_BattleStageFade = effect->frame * 204;
    } else {
        g_BattleStageFade = 0x800;
    }
    if (effect->frame >= 50) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

void MagicBeginAttack(void) {
    MagicIceEffect* effect;
    s32 count;
    s32 target;
    s32 i;

    for (i = 0, count = 0; i < 10; i++) {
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
        if (effect->scale > 0x66C) {
            effect->scale = 0x66C;
        }
        effect->step = 0;
        effect->burst = 0;
        MagicInitFalling(ICE_WORK);
        BattleAkaoCommand(0x20, BattleEntityGetStereoPan(g_MagicTargets), 0x79);
    } else {
        effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateAttack)];
        BattleEntityGetCenter(g_MagicTargets, &effect->pos);
        effect->pos.vy = -0x500;
        effect->scale = 0x700;
        g_MagicCenter = effect->pos;
        MagicInitBurst(ICE_WORK);
        BattleAkaoCommand(0x29, BattleEntityGetStereoPan(g_MagicTargets), 0xA3);
    }
}

void MagicStart(s32 targets) {
    g_MagicPageTask = &g_BattleEffectSlots[BattleEffectRegister(MagicSelectPage)];
    BattleSetLoadTimToVram(g_MagicTim, 0, 0, 0);
    BattleEffectRegister(MagicBeginAttack);
    g_MagicTargets = targets;
}
