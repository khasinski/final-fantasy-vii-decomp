//! PSYQ=3.3 CC1=2.6.3
#include "biora.h"

#define SMOKE_VERTICES 746
#define SMOKE_SHAPES 15
#define TARGET_COUNT 10

extern SVECTOR g_MagicSmokeVertices[SMOKE_VERTICES];
extern SVECTOR* g_MagicSmokeShapes[SMOKE_SHAPES];
extern ModelRenderDesc g_MagicSmoke;
extern MATRIX g_MagicSmokeMatrix;
extern SpriteRenderDesc g_MagicBubble;
extern SpriteRenderDesc g_MagicSplash;
extern SVECTOR g_MagicCenter;
extern s32 g_MagicTargets;
extern u8 g_BattleEffectOnlyAction;
extern u_long g_MagicTexture[];
extern u_long g_MagicSplashTexture[];

// A cloud that spreads over all targets, stepping through its shapes.
void MagicDrawSmoke(void) {
    MagicBioraEffect* effect = CURRENT_EFFECT;
    MATRIX* matrix;
    SVECTOR* vertex;
    SVECTOR* shape;
    s32 frame;
    s32 i;

    g_MagicSmoke.color = (((rsin((effect->frame % 5 << 12) / 5) + 0x1000) * 159) >> 13) + 0x60;
    g_MagicSmokeMatrix.m[0][0] = effect->frame * 0x2500 / 30 + 0xB00;
    g_MagicSmokeMatrix.m[1][1] = effect->frame * 0x1A00 / 30 + 0xB00;
    g_MagicSmokeMatrix.m[2][2] = effect->frame * 0x2500 / 30 + 0xB00;
    matrix = (MATRIX*)0x1F800000;
    frame = effect->frame;
    if (frame >= 20) {
        frame -= 20;
        if (frame >= 10) {
            effect->startFrame = EFFECT_DONE;
            return;
        }
        g_MagicSmoke.color = g_MagicSmoke.color * (10 - frame) / 10;
    }
    vertex = g_MagicSmokeVertices;
    shape = g_MagicSmokeShapes[effect->frame % SMOKE_SHAPES];
    for (i = 0; i < SMOKE_VERTICES; i++) {
        *vertex++ = *shape++;
    }
    g_MagicSmokeMatrix.t[0] = effect->pos.vx;
    g_MagicSmokeMatrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &g_MagicSmokeMatrix, matrix);
    SetRotMatrix(matrix);
    SetTransMatrix(matrix);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicSmoke, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

void MagicDrawBubble(void) {
    MagicBioraEffect* effect = CURRENT_EFFECT;
    s32 frame;

    frame = effect->frame;
    if (frame < 10) {
        *(s32*)&g_MagicBubble.color = 0x2C808080;
    } else if ((frame -= 10) < 15) {
        g_MagicBubble.color.cd = 0x2E;
        g_MagicBubble.color.r = g_MagicBubble.color.g = g_MagicBubble.color.b = -(frame * 0x80) / 15 - 0x80;
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    g_MagicBubble.frameIndex = effect->frame % 7;
    BattleSetBillboardMatrix(&effect->pos, effect->size, 0);
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicBubble, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
        effect->pos.vy -= effect->speed;
    }
}

void MagicDrawSplash(void) {
    MagicBioraEffect* effect = CURRENT_EFFECT;

    g_MagicSplash.frameIndex = effect->frame;
    BattleSetBillboardMatrix(&effect->pos, effect->size, 0);
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicSplash, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame >= 6) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicUpdateSplashes(void) {
    MagicBioraEffect* effect = CURRENT_EFFECT;
    MagicBioraEffect* splash;
    s32 frame;

    if (g_BattlePaused) {
        return;
    }
    frame = effect->frame;
    if (frame < 25) {
        if (!(frame & 1)) {
            splash = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSplash)];
            BattleGetPartPosition(effect->target, g_BattleModels[effect->target].boneIndices[0], &splash->pos);
            splash->pos.vx += rand() % 1000 - 500;
            splash->pos.vy += rand() % 1000 - 500;
            splash->pos.vz += rand() % 1000 - 500;
            splash->size = rand() % 4096 + 0x1000;
        }
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    effect->frame++;
}

void MagicUpdateBioga(void) {
    MagicBioraEffect* effect = CURRENT_EFFECT;
    MagicBioraEffect* child;
    s32 start = 0;
    s32 frame;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        BattleFixedPointRampUpdateInit(0x800, 5);
        g_BattleStageFarColor.r = 0;
        g_BattleStageFarColor.g = 0x50;
        g_BattleStageFarColor.b = 0;
    }
    frame = effect->frame - 5;
    if (frame == start) {
        BattleAkaoCommand(0x20, BattleEntityGetStereoPan(g_MagicTargets), 0x52);
    }
    if (frame == 0) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSmoke)];
        child->pos = g_MagicCenter;
    }
    if (frame >= 0 && frame < 15 && !(frame & 1)) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBubble)];
        child->pos.vx = g_MagicCenter.vx + (rand() % 4000 - 2000);
        child->pos.vy = 0;
        child->pos.vz = g_MagicCenter.vz + (rand() % 4000 - 2000);
        child->size = rand() % 6912 + 0x1500;
        child->speed = rand() % 50 + 50;
    }
    if (frame == 0) {
        for (i = 0; i < TARGET_COUNT; i++) {
            if ((g_MagicTargets >> i) & 1) {
                child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateSplashes)];
                child->target = i;
            }
        }
    }
    if (frame == 20) {
        for (i = 0; i < TARGET_COUNT; i++) {
            if ((g_MagicTargets >> i) & 1) {
                BattleQueueTargetImpact(i);
            }
        }
    }
    if (frame == 30) {
        BattleFixedPointRampUpdateInit(0, 5);
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}
