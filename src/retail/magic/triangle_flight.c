//! PSYQ=3.3 CC1=2.6.3
#include "triangle.h"

#ifdef RETAIL_JP
#define INNER_RING_SCALE 0x3000
#define OUTER_RING_SCALE 0x5000
#define RING_COLOR_STEP 4
#else
#define INNER_RING_SCALE 0x1800
#define OUTER_RING_SCALE 0x2800
#define RING_COLOR_STEP 6
#endif

extern s16 g_MagicTriangleLevel;
extern ModelRenderDesc g_MagicTriangle;
extern ModelRenderDesc g_MagicTriangleShade;
extern s32* g_MagicTriangleModels[6];
extern ModelRenderDesc g_MagicCorner;
extern SpriteRenderDesc g_MagicBolt;
extern SpriteAnim* g_MagicBoltAnims[2];
extern s16 g_MagicRingLevel;
extern VECTOR g_MagicRingScale;
extern ModelRenderDesc g_MagicRing;
extern s32* g_MagicRingModels[4];
extern SpriteRenderDesc g_MagicFlash;
extern s16 g_MagicBoltDirections[12];

void MulMatrix0(MATRIX* m0, MATRIX* m1, MATRIX* m2);
void MagicDrawPulse(void);

// The triangle flickers up, flies to the target, spins and shrinks onto it.
void MagicDrawTriangle(void) {
    MATRIX rotation;
    MATRIX view;
    MATRIX world;
    MATRIX unused; // the original reserves this space
    VECTOR scale;
    SVECTOR angles;
    SVECTOR cornerAngles;
    s16 i;
    MagicTriangleEffect* effect = CURRENT_EFFECT;

    if (effect->frame >= 15 || !(effect->frame % 2)) {
        angles.vx = effect->angle;
        angles.vy = effect->angle + 0x800;
        angles.vz = 0;
        RotMatrixYXZ(&angles, &rotation);
        scale.vx = scale.vy = scale.vz = effect->scale;
        ScaleMatrix(&rotation, &scale);
        rotation.t[0] = effect->pos.vx;
        rotation.t[1] = effect->pos.vy;
        rotation.t[2] = effect->pos.vz;
        CompMatrix(&g_BattleWorldView.m, &rotation, &view);
        SetRotMatrix(&view);
        SetTransMatrix(&view);
        SetFarColor(0, 0, 0);
        g_MagicTriangle.color = g_MagicTriangleLevel;
        g_MagicTriangle.model = g_MagicTriangleModels[effect->frame % 6];
        g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicTriangle, g_cDb->ot, 12, g_MagicPrimBuffer);
        g_MagicTriangleShade.color = 0x1000 - (g_MagicTriangleLevel << 5);
        g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicTriangleShade, g_cDb->ot, 12, g_MagicPrimBuffer);
        g_MagicCorner.color = 0x1000 - (g_MagicTriangleLevel << 5);
        g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicCorner, g_cDb->ot, 12, g_MagicPrimBuffer);
        angles.vx = effect->angle;
        angles.vy = effect->angle + 0x800;
        angles.vz = 0;
        RotMatrixYXZ(&angles, &rotation);
        for (i = 0; i < 3; i++) {
            cornerAngles.vx = 0x4D8;
            cornerAngles.vy = i * (0x1000 / 3);
            cornerAngles.vz = 0;
            RotMatrixYXZ(&cornerAngles, &view);
            MulMatrix0(&rotation, &view, &world);
            ScaleMatrix(&world, &scale);
            world.t[0] = effect->pos.vx;
            world.t[1] = effect->pos.vy;
            world.t[2] = effect->pos.vz;
            CompMatrix(&g_BattleWorldView.m, &world, &world);
            SetRotMatrix(&world);
            SetTransMatrix(&world);
            g_MagicCorner.color = 0x1000 - (g_MagicTriangleLevel << 5);
            g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicCorner, g_cDb->ot, 12, g_MagicPrimBuffer);
        }
    }
    if (!g_BattlePaused) {
        if (effect->frame < 15) {
            g_MagicTriangleLevel += 8;
        }
        if (effect->frame >= 15 && effect->frame < 20) {
            effect->pos.vx += effect->velocity.vx;
            effect->pos.vy += effect->velocity.vy;
            effect->pos.vz += effect->velocity.vz;
            effect->angle += 0x80;
        }
        if (effect->frame >= 20 && effect->frame < 25) {
            effect->angle += 0x80;
        }
        if (effect->frame >= 25) {
            effect->angle += 0x100;
            effect->scale -= 2000;
            effect->pos.vy += 80;
            g_MagicTriangleLevel -= 4;
        }
        effect->frame++;
        if (effect->frame == TRIANGLE_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// One bolt of the flash; it goes through its pictures once.
void MagicDrawBolt(void) {
    MATRIX rotation;
    MATRIX transform;
    SVECTOR angles; // unused: the angles come from the effect
    s32 flag;
    s16 i;
    MagicTriangleEffect* effect = CURRENT_DETACHED;

    for (i = 0; i < 3; i++) {
        transform.m[0][i] = transform.m[1][i] = transform.m[2][i] = 0;
    }
    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    RotTrans(&effect->pos, (VECTOR*)transform.t, &flag);
    transform.m[0][0] = transform.m[1][1] = transform.m[2][2] = 0x3000;
    RotMatrixYXZ(&effect->velocity, &rotation);
    MulMatrix(&transform, &rotation);
    SetRotMatrix(&transform);
    SetTransMatrix(&transform);
    g_MagicBolt.frameIndex = effect->frame;
    g_MagicBolt.frames = g_MagicBoltAnims[effect->type];
    g_BattlePrim = BattleSpriteAnimAdd(&g_MagicBolt, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->frame++;
        if (effect->frame == g_MagicBoltAnims[effect->type]->frameCount) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// Two rings turning against each other on the ground.
void MagicDrawRings(void) {
    MATRIX matrix;
    SVECTOR angles;
    MagicTriangleEffect* effect = CURRENT_EFFECT;

    angles.vy = effect->frame << 6;
    angles.vx = angles.vz = 0;
    RotMatrix(&angles, &matrix);
    g_MagicRingScale.vx = g_MagicRingScale.vz = INNER_RING_SCALE;
    ScaleMatrix(&matrix, &g_MagicRingScale);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = 0;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    g_MagicRing.color = g_MagicRingLevel * RING_COLOR_STEP;
    g_MagicRing.model = g_MagicRingModels[effect->frame % 4];
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicRing, g_cDb->ot, 12, g_MagicPrimBuffer);
    angles.vy = -effect->frame << 6;
    angles.vx = angles.vz = 0;
    RotMatrix(&angles, &matrix);
    g_MagicRingScale.vx = g_MagicRingScale.vz = OUTER_RING_SCALE;
    ScaleMatrix(&matrix, &g_MagicRingScale);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = 0;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
#ifndef RETAIL_JP
    g_MagicRing.model = g_MagicRingModels[(effect->frame + 2) % 4];
#endif
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicRing, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (effect->frame < 8) {
            g_MagicRingLevel++;
        }
        if (effect->frame >= 13) {
            g_MagicRingLevel--;
        }
        effect->frame++;
        if (effect->frame == FLASH_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// The flash in the middle of the rings; it throws a bolt in every frame.
void MagicDrawFlash(void) {
    MagicTriangleEffect* bolt;
    MagicTriangleEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, (s16)(rsin(effect->frame * 102) * 4), 0);
    g_MagicFlash.frameIndex = effect->frame % 2;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicFlash, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (effect->frame < 12) {
            bolt = &g_BattleDetachedSlots[BattleDetachedRegister(MagicDrawBolt)];
            bolt->pos.vx = effect->pos.vx;
            bolt->pos.vy = effect->pos.vy;
            bolt->pos.vz = effect->pos.vz;
            bolt->velocity.vx = bolt->velocity.vy = 0;
            bolt->velocity.vz = g_MagicBoltDirections[effect->frame] * 340 + rand() % 200 - 100;
            bolt->type = rand() % 2;
        }
        effect->frame++;
        if (effect->frame == FLASH_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// The triangle, then rings and flash at the target, and at last a pulse with smoke.
void MagicUpdatePath(void) {
    MATRIX rotation; // unused, like the two below: for children that fly off in all directions
    SVECTOR angles; // the original reserves this space
    SVECTOR velocity; // the original reserves this space
    MagicTriangleEffect* effect = CURRENT_EFFECT;
    MagicTriangleEffect* child;
    s16 i;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawTriangle)];
        child->pos.vx = 0;
        child->pos.vy = -600;
        child->pos.vz = -1700;
        child->velocity.vx = (effect->velocity.vx - child->pos.vx) / FLIGHT_FRAMES;
        child->velocity.vy = (-2000 - child->pos.vy) / FLIGHT_FRAMES;
        child->velocity.vz = (effect->velocity.vz - child->pos.vz) / FLIGHT_FRAMES;
        child->angle = 0;
        child->scale = 0x6000;
#ifndef RETAIL_JP
        g_BattleStageFarColor.r = 0x20;
        g_BattleStageFarColor.g = g_BattleStageFarColor.b = 8;
        BattleFixedPointRampUpdateInit(0x1000, 20);
#endif
    }
    if (effect->frame == 38) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawRings)];
        child->pos.vx = effect->velocity.vx;
        child->pos.vy = effect->velocity.vy;
        child->pos.vz = effect->velocity.vz;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawFlash)];
        child->pos.vx = effect->velocity.vx;
        child->pos.vy = effect->velocity.vy;
        child->pos.vz = effect->velocity.vz;
#ifdef RETAIL_JP
        g_BattleStageFarColor.r = g_BattleStageFarColor.g = g_BattleStageFarColor.b = 0x20;
        BattleFixedPointRampUpdateInit(0x1000, 10);
#endif
    }
    if (effect->frame == 60) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawPulse)];
        child->pos.vx = effect->velocity.vx;
        child->pos.vy = effect->velocity.vy;
        child->pos.vz = effect->velocity.vz;
    }
    if (effect->frame == 63) {
        BattleQueueTargetImpact(effect->target);
        BattlePlaySoundAtActor(0x95, effect->target, 0);
    }
    if (effect->frame >= 59 && effect->frame < 63) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSmoke)];
        child->pos.vx = effect->velocity.vx;
        child->pos.vy = effect->velocity.vy;
        child->pos.vz = effect->velocity.vz;
        child->pos.vx += rand() % 600 - 300;
        child->pos.vy += rand() % 600 - 300;
        child->pos.vz += rand() % 600 - 300;
        child->type = rand() % 4;
        for (i = 0; i < 2; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSmoke)];
            child->pos.vx = effect->velocity.vx;
            child->pos.vy = effect->velocity.vy;
            child->pos.vz = effect->velocity.vz;
            child->pos.vx += rand() % 1600 - 800;
            child->pos.vy += rand() % 1600 - 800;
            child->pos.vz += rand() % 1600 - 800;
            child->type = SMOKE_PLAIN;
        }
    }
    effect->frame++;
    if (effect->frame == UPDATE_FRAMES) {
        BattleFixedPointRampUpdateInit(0, 10);
        effect->startFrame = EFFECT_DONE;
    }
}
