//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 scale;
    s16 growth;
    s16 pad18[4];
} MagicFlameEffect;

// Where the flames go: a box around the targets.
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

#define FLAMES_PER_FRAME 1
#define FLIGHT_FRAMES 17 // to the place in the box
#define RISE_START 7
#define RISE_FRAMES 9 // before it slows down
#define GROW_FRAMES 11
#define FLAME_FADE 10 // the frame in which a flame begins to fade
#define FADE_LEVEL 0xA00 // of the stage
#define FADE_FRAMES 8
#define IMPACT_FRAME 45
#define BRIGHTEN_FRAME 47
#define BREATH_FRAMES 55

extern MagicFlameEffect g_BattleEffectSlots[];
extern SpriteRenderDesc g_MagicFlame;
extern s32 g_MagicTargets;
extern s32 g_MagicCaster;
extern SVECTOR g_MagicMouth;
extern MagicFlameEffect* g_MagicPageTask;
extern u_long g_MagicTexture[];

void MagicSelectPage(void);

// Flies to its place in the box, then rises, slows down and fades.
void MagicDrawFlame(void) {
    MagicFlameEffect* effect = CURRENT_EFFECT;
    u8 level;

    if (effect->frame >= FLAME_FADE) {
        level = 0x80 - (effect->frame - FLAME_FADE) * 16;
    } else {
        level = 0x80;
    }
    g_MagicFlame.color.r = g_MagicFlame.color.g = g_MagicFlame.color.b = level;
    BattleSetBillboardMatrix(&effect->pos, effect->scale, -(effect->scale >> 2));
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicFlame, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame > FLIGHT_FRAMES) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        if (effect->frame < FLIGHT_FRAMES) {
            effect->pos.vx += effect->velocity.vx;
            effect->pos.vz += effect->velocity.vz;
        }
        if (effect->frame >= RISE_START) {
            effect->pos.vy += effect->velocity.vy;
            if (effect->frame >= RISE_START + RISE_FRAMES) {
                effect->velocity.vy >>= 1;
            }
        }
        if (effect->frame < GROW_FRAMES) {
            effect->scale += effect->growth;
        }
        effect->frame++;
    }
}

// Breathes flames into the box while the stage glows red.
void MagicUpdateBreath(void) {
    MagicBreathEffect* effect;
    MagicFlameEffect* flame;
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
        for (i = 0; i < FLAMES_PER_FRAME; i++) {
            flame = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawFlame)];
            flame->pos = g_MagicMouth;
            x = effect->pos.vx + rand() % effect->width - effect->radius;
            y = effect->pos.vy - rand() % effect->height + effect->rise;
            z = effect->pos.vz + rand() % effect->width - effect->radius;
            flame->velocity.vx = (x - g_MagicMouth.vx) / FLIGHT_FRAMES;
            flame->velocity.vy = (y - g_MagicMouth.vy) / RISE_FRAMES;
            flame->velocity.vz = (z - g_MagicMouth.vz) / FLIGHT_FRAMES;
            if (flame->velocity.vy > 0) {
                flame->velocity.vy = -flame->velocity.vy;
            }
            flame->scale = 0;
            random = rand() % 4096 + 2048;
            flame->growth = ((effect->scale * random) >> 12) / GROW_FRAMES;
        }
    }
    if (effect->frame < FADE_FRAMES) {
        g_BattleStageFarColor.r = 32;
        g_BattleStageFarColor.g = g_BattleStageFarColor.b = 0;
        level = effect->frame * (FADE_LEVEL / FADE_FRAMES);
    } else if (effect->frame >= BRIGHTEN_FRAME) {
        level = FADE_LEVEL - (effect->frame - BRIGHTEN_FRAME) * (FADE_LEVEL / FADE_FRAMES);
        if (level < 0) {
            level = 0;
        }
    } else {
        level = FADE_LEVEL;
    }
    if (effect->frame == IMPACT_FRAME) {
        for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
            if ((1 << i) & g_MagicTargets) {
                BattleQueueTargetImpact(i);
            }
        }
    }
    if (effect->frame >= BREATH_FRAMES) {
        level = 0;
        BattleAkaoCommand(AKAO_PLAY_SOUND, BattleEntityGetStereoPan(g_MagicTargets), 0);
        g_BattleStageFarColor.r = 0;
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
    BattleAkaoCommand(AKAO_PLAY_SOUND, BattleEntityGetStereoPan(targets), 0x165);
}
