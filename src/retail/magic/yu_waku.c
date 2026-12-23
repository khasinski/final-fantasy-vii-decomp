//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

// A heart floats over to the target, trailing smaller ones, and sinks into it.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of the path: where the target is
    s16 heading;
    s16 angle; // of the small ones: the kind
    s16 scale;
    s16 swing;
    s16 target;
    s16 pad1E;
} MagicCharmEffect;

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])
#define FLIGHT_FRAMES 20
#define HEART_FRAMES 40
#define PATH_FRAMES 60
#define SPARK_COUNT 16
#define KIND_COUNT 4

extern MagicCharmEffect g_BattleEffectSlots[];
extern s32 g_MagicHeartOutline[];
extern s32 g_MagicSparkFrameCount;
extern SpriteRenderDesc g_MagicSpark;
extern SpriteRenderDesc g_MagicBubble;
extern SpriteAnim* g_MagicBubbleFrames[KIND_COUNT];
extern SpriteRenderDesc g_MagicDrop;
extern SpriteAnim* g_MagicDropFrames[KIND_COUNT];
extern ModelRenderDesc g_MagicHeart;
extern s32* g_MagicHeartModels[7];
extern s16 g_MagicFlashLevel;
extern s16 g_MagicDropAngle;
extern u8 g_MagicPages[][0xC000];
extern u_long g_MagicTexture[];

void MagicAnimationRegister(s32 targetMask, s32 caster, s32 delay, void (*callback)(s32, s32));
void MagicSpawnPath(s32 target, s32 caster);

void MagicFlipPageAndFade(void) {
    MagicCharmEffect* effect = CURRENT_EFFECT;

    g_MagicPrimBuffer = g_MagicPages[effect->frame];
    effect->frame ^= 1;
    if (g_BattleEffectCount < 2) {
        BattleFixedPointRampUpdateInit(0, 10);
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicDrawSpark(void) {
    MagicCharmEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, 0x1000, 0);
    g_MagicSpark.frameIndex = effect->frame;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicSpark, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        effect->velocity.vx -= effect->velocity.vx / 8;
        effect->velocity.vy -= effect->velocity.vy / 8;
        effect->velocity.vz -= effect->velocity.vz / 8;
        if (++effect->frame == g_MagicSparkFrameCount) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawBubble(void) {
    MagicCharmEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, 0x2000, 0);
    g_MagicBubble.frameIndex = effect->frame % g_MagicBubbleFrames[effect->angle]->frameCount;
    g_MagicBubble.frames = g_MagicBubbleFrames[effect->angle];
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicBubble, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->swing++;
        effect->pos.vy += (rsin(effect->swing << 9) * 50) >> 12;
        if (++effect->frame == g_MagicBubbleFrames[effect->angle]->frameCount * 2) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawDrop(void) {
    MagicCharmEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, 0x2000, 0);
    g_MagicDrop.frameIndex = effect->frame;
    g_MagicDrop.frames = g_MagicDropFrames[effect->angle];
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicDrop, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->pos.vy += 180;
        if (++effect->frame == g_MagicDropFrames[effect->angle]->frameCount) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

#define SET_HEART_TRANSFORM()                                                                                          \
    RotMatrixYXZ(&rotation, &matrix);                                                                                  \
    ScaleMatrix(&matrix, &scale);                                                                                      \
    matrix.t[0] = effect->pos.vx + (rsin((effect->swing << 12) / 20) >> 2);                                            \
    matrix.t[1] = effect->pos.vy;                                                                                      \
    matrix.t[2] = effect->pos.vz;                                                                                      \
    CompMatrix(&g_BattleWorldView.m, &matrix, &view);                                                                  \
    SetRotMatrix(&view);                                                                                               \
    SetTransMatrix(&view);

void MagicDrawHeart(void) {
    MagicCharmEffect* effect = CURRENT_EFFECT;
    MagicCharmEffect* child;
    MATRIX matrix;
    MATRIX view;
    VECTOR scale;
    SVECTOR rotation;
    s16 i;

    scale.vx = scale.vy = scale.vz = (effect->scale * 9) >> 2;
    rotation.vx = -0x400;
    rotation.vy = effect->angle;
    rotation.vz = 0;
    SET_HEART_TRANSFORM();
    SetFarColor(0, 0, 0);
    g_MagicHeart.flags = 0x88;
    g_MagicHeart.model = g_MagicHeartOutline;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicHeart, g_cDb->ot, 12, g_MagicPrimBuffer);
    scale.vx = scale.vy = scale.vz = effect->scale;
    SET_HEART_TRANSFORM();
    g_MagicHeart.flags = 0x80;
    g_MagicHeart.model = g_MagicHeartModels[(s16)(effect->frame % 7)];
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicHeart, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (g_BattlePaused) {
        return;
    }
    if (effect->frame < FLIGHT_FRAMES) {
        effect->angle += 0x80;
        effect->swing++;
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vz += effect->velocity.vz;
        for (i = 0; i < 2; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBubble)];
            child->pos.vx = effect->pos.vx + rand() % 400 - 200;
            child->pos.vy = effect->pos.vy + rand() % 400 - 200;
            child->pos.vz = effect->pos.vz + rand() % 400 - 200;
            child->angle = rand() % KIND_COUNT;
            child->swing = rand();
        }
    }
    if (effect->frame >= FLIGHT_FRAMES) {
        effect->angle += 0x200;
        effect->pos.vy += 40;
        effect->scale -= 200;
        for (i = 0; i < 2; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawDrop)];
            g_MagicDropAngle = rand() % 4096;
            child->pos.vx = effect->pos.vx + ((rsin(g_MagicDropAngle) * effect->scale / 12) >> 12);
            child->pos.vz = effect->pos.vz + ((rcos(g_MagicDropAngle) * effect->scale / 12) >> 12);
            child->pos.vy = effect->pos.vy + rand() % 200 - 100;
            child->angle = rand() % KIND_COUNT;
        }
    }
    if (++effect->frame == HEART_FRAMES) {
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicUpdatePath(void) {
    MagicCharmEffect* effect = CURRENT_EFFECT;
    MagicCharmEffect* child;
    SVECTOR rotation;
    SVECTOR unused;
    SVECTOR offset;
    MATRIX matrix;
    s16 i;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawHeart)];
        child->pos.vx = effect->pos.vx;
        child->pos.vy = effect->pos.vy;
        child->pos.vz = effect->pos.vz;
        child->swing = 0;
        child->angle = 0;
        child->scale = 0x1000;
        child->heading = ratan2(effect->velocity.vx - effect->pos.vx, effect->velocity.vz - effect->pos.vz);
        child->pos.vy = -1600;
        child->velocity.vx = (effect->velocity.vx - effect->pos.vx) / FLIGHT_FRAMES;
        child->velocity.vy = 0;
        child->velocity.vz = (effect->velocity.vz - effect->pos.vz) / FLIGHT_FRAMES;
    }
    if (effect->frame == 40) {
        for (i = 0; i < SPARK_COUNT; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSpark)];
            BattleGetPartPosition(effect->target, g_BattleModels[effect->target].boneIndices[0], &child->pos);
            offset.vx = 0;
            offset.vy = 0;
            offset.vz = 80;
            rotation.vx = i * 256;
            rotation.vy = rand();
            rotation.vz = 0;
            RotMatrixYXZ(&rotation, &matrix);
            ApplyMatrixSV(&matrix, &offset, &child->velocity);
            child->pos.vx += child->velocity.vx * 4;
            child->pos.vy += child->velocity.vy * 4;
            child->pos.vz += child->velocity.vz * 4;
        }
        BattleQueueTargetImpact(effect->target);
    }
    if (effect->frame < 8) {
        g_MagicFlashLevel += 6;
    }
    if (effect->frame >= 53) {
        g_MagicFlashLevel -= 6;
    }
    if (++effect->frame == PATH_FRAMES) {
        effect->startFrame = EFFECT_DONE;
    }
}
