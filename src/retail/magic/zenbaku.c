//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define PUFF_COUNT 444

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 radius;
    s16 width;
    s16 bottom; // of the box, below pos
    s16 height;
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

// Draws the puffs of one blast. "last" is the last picture of the animation.
#define DRAW_PUFFS(name, desc, last)                                                                                   \
    void name(void) {                                                                                                  \
        MagicBlastEffect* effect = CURRENT_EFFECT;                                                                     \
        s32 index;                                                                                                     \
        s32 i;                                                                                                         \
                                                                                                                       \
        desc.frameIndex = effect->frame;                                                                               \
        index = effect->firstPuff;                                                                                     \
        for (i = 0; i < 1; i++) {                                                                                      \
            BattleSetBillboardMatrix(&g_MagicPuffs[index], g_MagicPuffs[index].pad, -(g_MagicPuffs[index].pad >> 4));  \
            g_MagicPrimBuffer = BattleSpriteAnimAdd(&desc, g_cDb->ot, 12, g_MagicPrimBuffer);                          \
            index++;                                                                                                   \
            if (index >= PUFF_COUNT) {                                                                                 \
                index = 0;                                                                                             \
            }                                                                                                          \
        }                                                                                                              \
        if (effect->frame >= last) {                                                                                   \
            effect->startFrame = EFFECT_DONE;                                                                          \
        }                                                                                                              \
        if (!g_BattlePaused) {                                                                                         \
            effect->frame++;                                                                                           \
        }                                                                                                              \
    }

DRAW_PUFFS(MagicDrawFire, g_MagicFire, 15)
DRAW_PUFFS(MagicDrawSmoke, g_MagicSmoke, 7)

// One or two puffs anywhere in the box
#define ADD_PUFFS(range, smallest)                                                                                     \
    count = (rand() & 1) + 1;                                                                                          \
    for (i = 0; i < count; i++) {                                                                                      \
        scale = rand() % range + smallest;                                                                             \
        g_MagicPuffs[index].vx = effect->pos.vx + rand() % effect->width - effect->radius;                             \
        g_MagicPuffs[index].vy = effect->pos.vy - rand() % effect->height + effect->bottom;                            \
        g_MagicPuffs[index].vz = effect->pos.vz + rand() % effect->width - effect->radius;                             \
        g_MagicPuffs[index].pad = (size * scale) >> 12;                                                                \
        index++;                                                                                                       \
        if (index >= PUFF_COUNT) {                                                                                     \
            index = 0;                                                                                                 \
        }                                                                                                              \
    }

// One or two blasts of each kind every frame, anywhere in the box. Only the first of the two is ever drawn.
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
        ADD_PUFFS(5120, 0x800);
        puffs = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSmoke)];
        puffs->firstPuff = index;
        size = (effect->size << 12) / 200;
        ADD_PUFFS(4352, 0x700);
        g_MagicNextPuff = index;
        if ((effect->frame & 1) == 0) {
            BattleAkaoCommand(AKAO_PLAY_SOUND, BattlePositionToStereoPan(&effect->pos), 0x7C);
        }
    }
    if (effect->frame == 44) {
        for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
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
    effect->bottom = -(effect->pos.vy >> 1);
    effect->height = effect->bottom * 3;
    effect->bottom <<= 1;
}

void MagicStart(s32 targets, s32 caster) {
    g_MagicPageTask = &g_BattleEffectSlots[BattleEffectRegister(MagicSelectPage)];
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    BattleEffectRegister(MagicBeginAnimation);
    g_MagicTargets = targets;
    g_MagicNextPuff = 0;
}
