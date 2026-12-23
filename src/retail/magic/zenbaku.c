//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define TARGET_COUNT 10
#define PUFF_COUNT 444
#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 radius;
    s16 width;
    s16 height;
    s16 depth;
    s16 size;
    s16 pad16;
    s16 firstPuff;
    s16 pad1A[3];
} MagicBlastEffect;

extern MagicBlastEffect g_BattleEffectSlots[];
extern SpriteRenderDesc g_MagicFire;
extern SpriteRenderDesc g_MagicSmoke;
extern s32 g_MagicTargets;
extern s32 g_MagicNextPuff;
extern SVECTOR g_MagicPuffs[PUFF_COUNT]; // pad: scale
extern MagicBlastEffect* g_MagicPageTask;
extern u_long g_MagicTexture[];

void MagicSelectPage(void);

void MagicDrawFire(void) {
    MagicBlastEffect* effect = CURRENT_EFFECT;
    s32 index;
    s32 i;

    g_MagicFire.frameIndex = effect->frame;
    index = effect->firstPuff;
    for (i = 0; i < 1; i++) {
        BattleSetBillboardMatrix(&g_MagicPuffs[index], g_MagicPuffs[index].pad, -(g_MagicPuffs[index].pad >> 4));
        g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicFire, g_cDb->ot, 12, g_MagicPrimBuffer);
        index++;
        if (index >= PUFF_COUNT) {
            index = 0;
        }
    }
    if (effect->frame >= 15) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

void MagicDrawSmoke(void) {
    MagicBlastEffect* effect = CURRENT_EFFECT;
    s32 index;
    s32 i;

    g_MagicSmoke.frameIndex = effect->frame;
    index = effect->firstPuff;
    for (i = 0; i < 1; i++) {
        BattleSetBillboardMatrix(&g_MagicPuffs[index], g_MagicPuffs[index].pad, -(g_MagicPuffs[index].pad >> 4));
        g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicSmoke, g_cDb->ot, 12, g_MagicPrimBuffer);
        index++;
        if (index >= PUFF_COUNT) {
            index = 0;
        }
    }
    if (effect->frame >= 7) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

// One or two blasts of each kind every frame, anywhere in the box.
void MagicUpdateBlasts(void) {
    MagicBlastEffect* effect;
    MagicBlastEffect* puffs;
    s32 index;
    s32 count;
    s32 scale;
    s32 size;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    effect = CURRENT_EFFECT;
    if (effect->frame >= 2 && effect->frame < 37) {
        index = g_MagicNextPuff;
        puffs = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawFire)];
        puffs->firstPuff = index;
        size = (effect->size << 12) / 180;
        count = (rand() & 1) + 1;
        for (i = 0; i < count; i++) {
            scale = rand() % 5120 + 0x800;
            g_MagicPuffs[index].vx = effect->pos.vx + rand() % effect->width - effect->radius;
            g_MagicPuffs[index].vy = effect->pos.vy - rand() % effect->depth + effect->height;
            g_MagicPuffs[index].vz = effect->pos.vz + rand() % effect->width - effect->radius;
            g_MagicPuffs[index].pad = (size * scale) >> 12;
            index++;
            if (index >= PUFF_COUNT) {
                index = 0;
            }
        }
        puffs = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSmoke)];
        puffs->firstPuff = index;
        size = (effect->size << 12) / 200;
        count = (rand() & 1) + 1;
        for (i = 0; i < count; i++) {
            scale = rand() % 4352 + 0x700;
            g_MagicPuffs[index].vx = effect->pos.vx + rand() % effect->width - effect->radius;
            g_MagicPuffs[index].vy = effect->pos.vy - rand() % effect->depth + effect->height;
            g_MagicPuffs[index].vz = effect->pos.vz + rand() % effect->width - effect->radius;
            g_MagicPuffs[index].pad = (size * scale) >> 12;
            index++;
            if (index >= PUFF_COUNT) {
                index = 0;
            }
        }
        g_MagicNextPuff = index;
        if ((effect->frame & 1) == 0) {
            BattleAkaoCommand(0x20, BattlePositionToStereoPan(&effect->pos), 0x7C);
        }
    }
    if (effect->frame == 44) {
        for (i = 0; i < TARGET_COUNT; i++) {
            if ((1 << i) & g_MagicTargets) {
                BattleQueueTargetImpact(i);
            }
        }
    }
    if (effect->frame >= 52) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

void MagicBeginAnimation(void) {
    MagicBlastEffect* effect;

    effect = CURRENT_EFFECT;
    effect->startFrame = EFFECT_DONE;
    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateBlasts)];
    BattleEntityGetCenter(g_MagicTargets, &effect->pos);
    effect->pos.vy = -0x540;
    effect->radius = 0x9A0;
    effect->width = 0x1340;
    effect->size = 0x380;
    effect->height = -(effect->pos.vy >> 1);
    effect->depth = effect->height * 3;
    effect->height <<= 1;
}

void MagicStart(s32 targets, s32 caster) {
    g_MagicPageTask = &g_BattleEffectSlots[BattleEffectRegister(MagicSelectPage)];
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    BattleEffectRegister(MagicBeginAnimation);
    g_MagicTargets = targets;
    g_MagicNextPuff = 0;
}
