//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

// The flames of heatbu; magikal.c makes the stars of magikal out of the same code.
#ifndef BREATH_SOUND
#define BREATH_SOUND 0x165
#define BREATH_RED 32 // the glow of the stage; without it the stage darkens
#define BREATH_LEVEL_STEP 320
#define BREATH_END_SOUND 0
#endif
#define BREATH_LEVEL (8 * BREATH_LEVEL_STEP)

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 scale;
    s16 growth;
    s16 pad18[4];
} MagicPuffEffect;

// Where the puffs go: a box around the targets.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 radius;
    s16 width;
    s16 rise;
    s16 height;
    s16 scale;
    s16 pad16[5];
} MagicBreathEffect;

#define PUFFS_PER_FRAME 1

extern MagicPuffEffect g_BattleEffectSlots[];
extern s16 g_BattleStageFade;
extern SpriteRenderDesc g_MagicPuff;
extern s32 g_MagicTargets;
extern s32 g_MagicCaster;
extern SVECTOR g_MagicMouth;
extern MagicPuffEffect* g_MagicPageTask;
extern u_long g_MagicTexture[];

void MagicSelectPage(void);

// Flies to its place in the box, then rises, slows down and fades.
void MagicDrawPuff(void) {
    MagicPuffEffect* effect = CURRENT_EFFECT;
    u8 level;

    if (effect->frame >= 10) {
        level = 0x80 - (effect->frame - 10) * 16;
    } else {
        level = 0x80;
    }
    g_MagicPuff.color.r = g_MagicPuff.color.g = g_MagicPuff.color.b = level;
    BattleSetBillboardMatrix(&effect->pos, effect->scale, -(effect->scale >> 2));
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicPuff, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 18) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        if (effect->frame < 17) {
            effect->pos.vx += effect->velocity.vx;
            effect->pos.vz += effect->velocity.vz;
        }
        if (effect->frame >= 7) {
            effect->pos.vy += effect->velocity.vy;
            if (effect->frame >= 16) {
                effect->velocity.vy >>= 1;
            }
        }
        if (effect->frame < 11) {
            effect->scale += effect->growth;
        }
        effect->frame++;
    }
}

// Breathes puffs into the box while the stage changes its colour.
void MagicUpdateBreath(void) {
    MagicBreathEffect* effect;
    MagicPuffEffect* puff;
    s32 x;
    s32 y;
    s32 z;
    s32 random;
    s32 i;
    s16 level;

    if (g_BattlePaused) {
        return;
    }
    effect = (MagicBreathEffect*)CURRENT_EFFECT;
    if (effect->frame >= 2 && effect->frame < 33) {
        for (i = 0; i < PUFFS_PER_FRAME; i++) {
            puff = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawPuff)];
            puff->pos = g_MagicMouth;
            x = effect->pos.vx + rand() % effect->width - effect->radius;
            y = effect->pos.vy - rand() % effect->height + effect->rise;
            z = effect->pos.vz + rand() % effect->width - effect->radius;
            puff->velocity.vx = (x - g_MagicMouth.vx) / 17;
            puff->velocity.vy = (y - g_MagicMouth.vy) / 9;
            puff->velocity.vz = (z - g_MagicMouth.vz) / 17;
            if (puff->velocity.vy > 0) {
                puff->velocity.vy = -puff->velocity.vy;
            }
            puff->scale = 0;
            random = rand() % 4096 + 2048;
            puff->growth = ((effect->scale * random) >> 12) / 11;
        }
    }
    if (effect->frame < 8) {
#ifdef BREATH_RED
        g_BattleStageFarColor.r = BREATH_RED;
        g_BattleStageFarColor.g = g_BattleStageFarColor.b = 0;
#else
        g_BattleStageFarColor.r = g_BattleStageFarColor.g = g_BattleStageFarColor.b = 0;
#endif
        level = effect->frame * BREATH_LEVEL_STEP;
    } else if (effect->frame >= 47) {
        level = BREATH_LEVEL - (effect->frame - 47) * BREATH_LEVEL_STEP;
        if (level < 0) {
            level = 0;
        }
    } else {
        level = BREATH_LEVEL;
    }
    if (effect->frame == 45) {
        for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
            if ((1 << i) & g_MagicTargets) {
                BattleQueueTargetImpact(i);
            }
        }
    }
    if (effect->frame >= 55) {
        level = 0;
#ifdef BREATH_END_SOUND
        BattleAkaoCommand(AKAO_PLAY_SOUND, BattleEntityGetStereoPan(g_MagicTargets), BREATH_END_SOUND);
        g_BattleStageFarColor.r = 0;
#endif
        effect->startFrame = EFFECT_DONE;
    }
    SET_STAGE_FADE(level);
    effect->frame++;
}

void MagicBeginBreath(void) {
    MagicBreathEffect* effect = (MagicBreathEffect*)CURRENT_EFFECT;
    s32 half;

    effect->startFrame = EFFECT_DONE;
    BattleGetPartPosition(g_MagicCaster, g_BattleModels[g_MagicCaster].boneIndices[8], &g_MagicMouth);
    effect = (MagicBreathEffect*)&g_BattleEffectSlots[BattleEffectRegister(MagicUpdateBreath)];
    BattleEntityGetCenter(g_MagicTargets, &effect->pos);
    effect->pos.vy = -1536;
    effect->radius = 2048;
    effect->width = 4096;
    effect->scale = 2621;
    half = -(effect->pos.vy >> 1);
    effect->rise = half;
    effect->height = half * 3;
    effect->rise <<= 1;
}

void MagicStart(s32 targets, s32 caster) {
    g_MagicPageTask = &g_BattleEffectSlots[BattleEffectRegister(MagicSelectPage)];
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    BattleEffectRegister(MagicBeginBreath);
    g_MagicTargets = targets;
    g_MagicCaster = caster;
    BattleAkaoCommand(AKAO_PLAY_SOUND, BattleEntityGetStereoPan(targets), BREATH_SOUND);
}
