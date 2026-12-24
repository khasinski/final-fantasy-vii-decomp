//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

// Drops of water splash everywhere in a box around the targets, on a stage in dark blue.
#define DROP_COUNT 222
#define DROPS_PER_FRAME 2
#define DROP_GROW_FRAMES 6
#define DROP_FRAMES 13
#define MAX_DROP_SCALE 0x7000

#define RAIN_START 2
#define RAIN_END 33
#define HIT_FRAME 40 // the stage brightens from here on
#define RAIN_FRAMES 48
#define STAGE_LEVEL 0xC00 // how dark the stage gets
#define STAGE_LEVEL_STEP 384 // for each of eight frames

typedef struct {
    SVECTOR pos;
    s16 size;
    s16 scale;
    s16 growth;
    s16 shrink;
} MagicDrop;

// Of the drops: a box around the targets.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 radius;
    s16 width;
    s16 bottom; // of the box, below pos
    s16 height;
    s16 scale;
    s16 pad16;
    s16 firstDrop;
    s16 pad1A[3];
} MagicRainEffect;

extern MagicRainEffect g_BattleEffectSlots[];
extern SpriteRenderDesc g_MagicSplash;
extern s32 g_MagicTargets;
extern s32 g_MagicNextDrop;
extern MagicDrop g_MagicDrops[DROP_COUNT];
extern MagicRainEffect* g_MagicPageTask;
extern u_long g_MagicTexture[];

void MagicSelectPage(void);

// The drops of one frame. Each grows to its size and shrinks away.
void MagicDrawDrops(void) {
    MagicRainEffect* effect = CURRENT_EFFECT;
    s32 drop = effect->firstDrop;
    s32 i;

    for (i = 0; i < DROPS_PER_FRAME; i++) {
        BattleSetBillboardMatrix(&g_MagicDrops[drop].pos, g_MagicDrops[drop].scale, -(g_MagicDrops[drop].scale >> 2));
        g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicSplash, g_cDb->ot, 12, g_MagicPrimBuffer);
        if (!g_BattlePaused) {
            if (effect->frame < DROP_GROW_FRAMES) {
                g_MagicDrops[drop].scale += g_MagicDrops[drop].growth;
                if (g_MagicDrops[drop].scale > MAX_DROP_SCALE) {
                    g_MagicDrops[drop].scale = MAX_DROP_SCALE;
                }
            } else if (effect->frame >= DROP_GROW_FRAMES + 1) {
                g_MagicDrops[drop].scale -= g_MagicDrops[drop].shrink;
                if (g_MagicDrops[drop].scale < 0) {
                    g_MagicDrops[drop].scale = 0;
                }
            } else {
                g_MagicDrops[drop].scale = g_MagicDrops[drop].size;
            }
        }
        if (++drop >= DROP_COUNT) {
            drop = 0;
        }
    }
    if (effect->frame >= DROP_FRAMES) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

// Adds drops, darkens the stage, and hits all targets near the end.
void MagicUpdateRain(void) {
    MagicRainEffect* effect;
    MagicRainEffect* drops;
    s32 scale;
    s32 size;
    s32 drop;
    s32 i;
    s16 level;

    if (g_BattlePaused) {
        return;
    }
    effect = CURRENT_EFFECT;
    if (effect->frame >= RAIN_START && effect->frame < RAIN_END) {
        drop = g_MagicNextDrop;
        drops = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawDrops)];
        drops->firstDrop = drop;
        for (i = 0; i < DROPS_PER_FRAME; i++) {
            scale = rand() % 4096 + 2048;
            g_MagicDrops[drop].pos.vx = effect->pos.vx + rand() % effect->width - effect->radius;
            g_MagicDrops[drop].pos.vy = effect->pos.vy - rand() % effect->height + effect->bottom;
            g_MagicDrops[drop].pos.vz = effect->pos.vz + rand() % effect->width - effect->radius;
            size = (effect->scale * scale) >> 12;
            g_MagicDrops[drop].size = size;
            g_MagicDrops[drop].scale = 0;
            g_MagicDrops[drop].shrink = g_MagicDrops[drop].growth = size / DROP_GROW_FRAMES;
            if (++drop >= DROP_COUNT) {
                drop = 0;
            }
        }
        g_MagicNextDrop = drop;
    }
    if (effect->frame < 8) {
        g_BattleStageFarColor.r = g_BattleStageFarColor.g = 0;
        g_BattleStageFarColor.b = 48;
        level = effect->frame * STAGE_LEVEL_STEP;
    } else if (effect->frame >= HIT_FRAME) {
        level = STAGE_LEVEL - (effect->frame - HIT_FRAME) * STAGE_LEVEL_STEP;
        if (level < 0) {
            level = 0;
        }
    } else {
        level = STAGE_LEVEL;
    }
    if (effect->frame == HIT_FRAME) {
        for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
            if ((1 << i) & g_MagicTargets) {
                BattleQueueTargetImpact(i);
            }
        }
    }
    if (effect->frame >= RAIN_FRAMES) {
        level = 0;
        g_BattleStageFarColor.b = 0;
        effect->startFrame = EFFECT_DONE;
    }
    SET_STAGE_FADE(level);
    effect->frame++;
}

void MagicBeginRain(void) {
    MagicRainEffect* effect = CURRENT_EFFECT;
    s32 half;

    effect->startFrame = EFFECT_DONE;
    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateRain)];
    BattleEntityGetCenter(g_MagicTargets, &effect->pos);
    effect->pos.vy = -1536;
    effect->radius = 2560;
    effect->width = 5120;
    effect->scale = 2995;
    half = -(effect->pos.vy >> 1);
    effect->bottom = half;
    effect->height = half * 3;
    effect->bottom <<= 1;
}

void MagicStart(s32 targets, s32 caster) {
    g_MagicPageTask = &g_BattleEffectSlots[BattleEffectRegister(MagicSelectPage)];
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    BattleEffectRegister(MagicBeginRain);
    g_MagicTargets = targets;
    g_MagicNextDrop = 0;
    BattleAkaoCommand(AKAO_PLAY_SOUND, BattleEntityGetStereoPan(targets), 0x9D);
}
