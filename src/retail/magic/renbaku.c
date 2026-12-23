//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define TARGET_COUNT 10
#define PUFF_COUNT 311
#define PUFFS_PER_FRAME 4
#define FLIGHT_SPEED 249

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 angle;
    s16 spin;
    s16 radius;
    s16 width;
    s16 size;
    s16 pad16;
    s16 firstPuff; // of the whole effect: how far it sways, by 8
    s16 pad1A[3];
} MagicBlastEffect;

extern MagicBlastEffect g_BattleEffectSlots[];
extern SpriteRenderDesc g_MagicPuff;
extern s32 g_MagicTargets;
extern s32 g_MagicNextPuff;
extern SVECTOR g_MagicPuffs[PUFF_COUNT]; // pad: scale
extern SVECTOR g_MagicCenter;
extern SVECTOR g_MagicPathPos;
extern VECTOR g_MagicFromCamera;
extern VECTOR g_MagicSideways;
extern VECTOR g_MagicPathStep;
extern SVECTOR g_BattleCameraPos;
extern MagicBlastEffect* g_MagicPageTask;
extern u_long g_MagicTexture[];

void MagicSelectPage(void);

// The puffs are drawn towards the point that moves.
void MagicDrawPuffs(void) {
    MagicBlastEffect* effect = CURRENT_EFFECT;
    VECTOR direction;
    s32 index;
    s32 speed;
    s32 i;

    g_MagicPuff.frameIndex = effect->frame;
    index = effect->firstPuff;
    for (i = 0; i < PUFFS_PER_FRAME; i++) {
        if (!g_BattlePaused) {
            direction.vx = g_MagicCenter.vx - g_MagicPuffs[index].vx;
            direction.vy = g_MagicCenter.vy - g_MagicPuffs[index].vy;
            direction.vz = g_MagicCenter.vz - g_MagicPuffs[index].vz;
            speed = SquareRoot0(VectorNormal(&direction, &direction)) >> 5;
            g_MagicPuffs[index].vx += (speed * direction.vx) >> 12;
            g_MagicPuffs[index].vy += (speed * direction.vy) >> 12;
            g_MagicPuffs[index].vz += (speed * direction.vz) >> 12;
        }
        BattleSetBillboardMatrix(&g_MagicPuffs[index], g_MagicPuffs[index].pad, -(g_MagicPuffs[index].pad >> 3));
        g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicPuff, g_cDb->ot, 12, g_MagicPrimBuffer);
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

void MagicUpdateBlasts(void) {
    MagicBlastEffect* effect;
    MagicBlastEffect* puffs;
    s32 index;
    s32 scale;
    s32 i;
    SVECTOR unused[5]; // the original reserves this space

    if (g_BattlePaused) {
        return;
    }
    effect = CURRENT_EFFECT;
    if (effect->frame >= 2 && effect->frame < 35) {
        index = g_MagicNextPuff;
        puffs = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawPuffs)];
        puffs->firstPuff = index;
        for (i = 0; i < PUFFS_PER_FRAME; i++) {
            scale = rand() % 4096 + 0x800;
            g_MagicPuffs[index].vx = effect->pos.vx + rand() % effect->width - effect->radius;
            g_MagicPuffs[index].vy = effect->pos.vy + rand() % effect->width - effect->radius;
            g_MagicPuffs[index].vz = effect->pos.vz + rand() % effect->width - effect->radius;
            g_MagicPuffs[index].pad = (effect->size * scale) >> 12;
            index++;
            if (index >= PUFF_COUNT) {
                index = 0;
            }
        }
        g_MagicNextPuff = index;
        if ((effect->frame & 3) == 0) {
            BattleAkaoCommand(0x20, BattlePositionToStereoPan(&effect->pos), 0x7C);
        }
    }
    if (effect->frame == 37) {
        for (i = 0; i < TARGET_COUNT; i++) {
            if ((1 << i) & g_MagicTargets) {
                BattleQueueTargetImpact(i);
            }
        }
    }
    if (effect->frame >= 43) {
        effect->startFrame = EFFECT_DONE;
    }
    g_MagicPathPos.vx += g_MagicPathStep.vx;
    g_MagicPathPos.vy = 0;
    g_MagicPathPos.vz += g_MagicPathStep.vz;
    // `index` is not read again, but the original keeps the product in its register.
    scale = ((index = effect->firstPuff << 3) * rsin(effect->angle)) >> 12;
    effect->angle += effect->spin;
    effect->pos.vx = ((scale * g_MagicSideways.vx) >> 12) + g_MagicPathPos.vx;
    effect->pos.vz = ((scale * g_MagicSideways.vz) >> 12) + g_MagicPathPos.vz;
    g_MagicCenter = effect->pos;
    effect->frame++;
}

// The path begins nearer the camera and leads away from it past the targets.
void MagicBeginAnimation(void) {
    MagicBlastEffect* effect;
    SVECTOR start;
    SVECTOR unused[5]; // the original reserves this space
    s32 distance = 0xEA0;
    s32 speed;

    CURRENT_EFFECT->startFrame = EFFECT_DONE;
    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateBlasts)];
    BattleEntityGetCenter(g_MagicTargets, &effect->pos);
    effect->angle = effect->spin = rand() % 60 + 200;
    effect->radius = 0x360;
    effect->width = 0x6C0;
    effect->size = 0x170A;
    g_MagicFromCamera.vx = effect->pos.vx - g_BattleCameraPos.vx;
    g_MagicFromCamera.vy = 0;
    g_MagicFromCamera.vz = effect->pos.vz - g_BattleCameraPos.vz;
    VectorNormal(&g_MagicFromCamera, &g_MagicFromCamera);
    start.vx = effect->pos.vx - ((g_MagicFromCamera.vx * distance) >> 12);
    start.vy = effect->pos.vy;
    start.vz = effect->pos.vz - ((g_MagicFromCamera.vz * distance) >> 12);
    speed = FLIGHT_SPEED;
    effect->firstPuff = speed;
    g_MagicPathPos = start;
    g_MagicSideways.vx = -g_MagicFromCamera.vz;
    g_MagicSideways.vy = 0;
    g_MagicSideways.vz = g_MagicFromCamera.vx;
    g_MagicPathStep.vx = (g_MagicFromCamera.vx * speed) >> 12;
    g_MagicPathStep.vy = 0;
    g_MagicPathStep.vz = (g_MagicFromCamera.vz * speed) >> 12;
    effect->pos = g_MagicPathPos;
    g_MagicCenter = effect->pos;
}

void MagicStart(s32 targets, s32 caster) {
    g_MagicPageTask = &g_BattleEffectSlots[BattleEffectRegister(MagicSelectPage)];
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    BattleEffectRegister(MagicBeginAnimation);
    g_MagicTargets = targets;
    g_MagicNextPuff = 0;
}
