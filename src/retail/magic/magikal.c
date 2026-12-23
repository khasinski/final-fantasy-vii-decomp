//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define STARS_PER_FRAME 1
#define STARS_END_FRAME 33
#define HIT_FRAME 45
#define LIGHTEN_FRAME 47
#define ATTACK_FRAMES 55
#define STAR_FLIGHT_FRAMES 17

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 scale;
    s16 growth;
    s16 pad18[4];
} MagicStarEffect;

// Where the stars go: a box around the targets.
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

extern MagicStarEffect g_BattleEffectSlots[];
extern SpriteRenderDesc g_MagicStar;
extern s32 g_MagicTargets;
extern s32 g_MagicCaster;
extern SVECTOR g_MagicMouth;
extern MagicStarEffect* g_MagicPageTask;
extern u_long g_MagicTexture[];

void MagicSelectPage(void);

void MagicDrawStar(void) {
    MagicStarEffect* effect = CURRENT_EFFECT;
    u8 level;

    if (effect->frame >= 10) {
        level = 0x80 - (effect->frame - 10) * 16;
    } else {
        level = 0x80;
    }
    g_MagicStar.color.r = g_MagicStar.color.g = g_MagicStar.color.b = level;
    BattleSetBillboardMatrix(&effect->pos, effect->scale, -(effect->scale >> 2));
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicStar, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 18) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        if (effect->frame < STAR_FLIGHT_FRAMES) {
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

void MagicUpdateStars(void) {
    MagicBreathEffect* effect;
    MagicStarEffect* star;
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
    if (effect->frame >= 2 && effect->frame < STARS_END_FRAME) {
        for (i = 0; i < STARS_PER_FRAME; i++) {
            star = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawStar)];
            star->pos = g_MagicMouth;
            x = effect->pos.vx + rand() % effect->width - effect->radius;
            y = effect->pos.vy - rand() % effect->height + effect->rise;
            z = effect->pos.vz + rand() % effect->width - effect->radius;
            star->velocity.vx = (x - g_MagicMouth.vx) / STAR_FLIGHT_FRAMES;
            star->velocity.vy = (y - g_MagicMouth.vy) / 9;
            star->velocity.vz = (z - g_MagicMouth.vz) / STAR_FLIGHT_FRAMES;
            if (star->velocity.vy > 0) {
                star->velocity.vy = -star->velocity.vy;
            }
            star->scale = 0;
            random = rand() % 4096 + 2048;
            star->growth = ((effect->scale * random) >> 12) / 11;
        }
    }
    if (effect->frame < 8) {
        g_BattleStageFarColor.r = g_BattleStageFarColor.g = g_BattleStageFarColor.b = 0;
        level = effect->frame * 256;
    } else if (effect->frame >= LIGHTEN_FRAME) {
        level = 0x800 - (effect->frame - LIGHTEN_FRAME) * 256;
        if (level < 0) {
            level = 0;
        }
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

void MagicBeginStars(void) {
    MagicBreathEffect* effect = (MagicBreathEffect*)CURRENT_EFFECT;
    s32 half;

    effect->startFrame = EFFECT_DONE;
    BattleGetPartPosition(g_MagicCaster, g_BattleModels[g_MagicCaster].boneIndices[8], &g_MagicMouth);
    effect = (MagicBreathEffect*)&g_BattleEffectSlots[BattleEffectRegister(MagicUpdateStars)];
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
    BattleEffectRegister(MagicBeginStars);
    g_MagicTargets = targets;
    g_MagicCaster = caster;
    BattleAkaoCommand(AKAO_PLAY_SOUND, BattleEntityGetStereoPan(targets), 0x9C);
}
