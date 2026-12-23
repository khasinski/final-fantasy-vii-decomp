//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])
#define DROP_COUNT 222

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
    s16 rise;
    s16 height;
    s16 scale;
    s16 pad16;
    s16 firstDrop;
    s16 pad1A[3];
} MagicRainEffect;

extern MagicRainEffect g_BattleEffectSlots[];
extern CVECTOR g_BattleStageFarColor;
extern s16 g_BattleStageFade;
extern SpriteRenderDesc g_MagicSplash;
extern s32 g_MagicTargets;
extern s32 g_MagicNextDrop;
extern MagicDrop g_MagicDrops[DROP_COUNT];
extern MagicRainEffect* g_MagicPageTask;
extern u_long g_MagicTexture[];

void MagicSelectPage(void);

void MagicDrawDrops(void) {
    MagicRainEffect* effect = CURRENT_EFFECT;
    s32 drop = effect->firstDrop;
    s32 i;

    for (i = 0; i < 2; i++) {
        BattleSetBillboardMatrix(&g_MagicDrops[drop].pos, g_MagicDrops[drop].scale, -(g_MagicDrops[drop].scale >> 2));
        g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicSplash, g_cDb->ot, 12, g_MagicPrimBuffer);
        if (!g_BattlePaused) {
            if (effect->frame < 6) {
                g_MagicDrops[drop].scale += g_MagicDrops[drop].growth;
                if (g_MagicDrops[drop].scale > 0x7000) {
                    g_MagicDrops[drop].scale = 0x7000;
                }
            } else if (effect->frame >= 7) {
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
    if (effect->frame >= 13) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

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
    if (effect->frame >= 2 && effect->frame < 33) {
        drop = g_MagicNextDrop;
        drops = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawDrops)];
        drops->firstDrop = drop;
        for (i = 0; i < 2; i++) {
            scale = rand() % 4096 + 2048;
            g_MagicDrops[drop].pos.vx = effect->pos.vx + rand() % effect->width - effect->radius;
            g_MagicDrops[drop].pos.vy = effect->pos.vy - rand() % effect->height + effect->rise;
            g_MagicDrops[drop].pos.vz = effect->pos.vz + rand() % effect->width - effect->radius;
            size = (effect->scale * scale) >> 12;
            g_MagicDrops[drop].size = size;
            g_MagicDrops[drop].scale = 0;
            g_MagicDrops[drop].shrink = g_MagicDrops[drop].growth = size / 6;
            if (++drop >= DROP_COUNT) {
                drop = 0;
            }
        }
        g_MagicNextDrop = drop;
    }
    if (effect->frame < 8) {
        g_BattleStageFarColor.r = g_BattleStageFarColor.g = 0;
        g_BattleStageFarColor.b = 48;
        level = effect->frame * 384;
    } else if (effect->frame >= 40) {
        level = 0xC00 - (effect->frame - 40) * 384;
        if (level < 0) {
            level = 0;
        }
    } else {
        level = 0xC00;
    }
    if (effect->frame == 40) {
        for (i = 0; i < 10; i++) {
            if ((1 << i) & g_MagicTargets) {
                BattleQueueTargetImpact(i);
            }
        }
    }
    if (effect->frame >= 48) {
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
    effect->rise = half;
    effect->height = half * 3;
    effect->rise <<= 1;
}

void MagicStart(s32 targets, s32 caster) {
    g_MagicPageTask = &g_BattleEffectSlots[BattleEffectRegister(MagicSelectPage)];
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    BattleEffectRegister(MagicBeginRain);
    g_MagicTargets = targets;
    g_MagicNextDrop = 0;
    BattleAkaoCommand(0x20, BattleEntityGetStereoPan(targets), 0x9D);
}
