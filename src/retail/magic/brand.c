//! PSYQ=3.3 CC1=2.6.3
#include "brand.h"
#include "effect_prims.h"

#define BRAND_MATRIX ((MATRIX*)0x1F800000)

// Three slashes with a flash of the screen with each, smoke, then light that rises from the ground
#define SLASH_FRAME 55 // and every second one after it
#define SMOKE_FRAME 65
#define RINGS_FRAME 75
#define HIT_FRAME 85

#define SLASH_HOLD_FRAMES 5
#define SLASH_FADE_FRAMES 5
#define RING_FRAMES 8
#define RING_SPAWN_FRAMES 15
#define WAVE_HOLD_FRAMES 5
#define WAVE_FADE_FRAMES 10

extern SpriteAnim g_MagicSmokeA;
extern u8 g_MagicSmokeFrameCount;
extern SpriteAnim g_MagicSmokeB;
extern SpriteRenderDesc g_MagicSlash;
extern VECTOR g_MagicSlashScale;
extern SpriteRenderDesc g_MagicSmoke;
extern ModelRenderDesc g_MagicRing;
extern ModelRenderDesc g_MagicWave;
extern MATRIX g_MagicWaveMatrix;

void BattleSetMatrixPosition(SVECTOR* pos, s16 depth, MATRIX* m);

void MagicDrawSlash(void) {
    MagicBrandEffect* effect = CURRENT_EFFECT;
    MATRIX* matrix = BRAND_MATRIX;
    s32 frame = effect->frame;

    if (frame < SLASH_HOLD_FRAMES) {
        *(s32*)&g_MagicSlash.color = FT4_GREY_TRANS;
    } else if ((frame -= SLASH_HOLD_FRAMES) < SLASH_FADE_FRAMES) {
        g_MagicSlash.color.cd = PRIM_POLY_FT4 | PRIM_TRANS;
        g_MagicSlash.color.r = g_MagicSlash.color.g = g_MagicSlash.color.b = -(frame << 7) / SLASH_FADE_FRAMES + 0x80;
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    RotMatrixYXZ(&effect->velocity, matrix);
    ScaleMatrix(matrix, &g_MagicSlashScale);
    BattleSetMatrixPosition(&effect->pos, effect->depth, matrix);
    SetRotMatrix(matrix);
    SetTransMatrix(matrix);
    g_MagicSlash.frameIndex = effect->startFrame;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicSlash, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

void MagicDrawSmoke(void) {
    MagicBrandEffect* effect = CURRENT_EFFECT;

    g_MagicSmoke.frames = effect->startFrame == 0 ? &g_MagicSmokeA : &g_MagicSmokeB;
    g_MagicSmoke.frameIndex = effect->frame;
    BattleSetBillboardMatrix(&effect->pos, 0x1800, effect->depth);
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicSmoke, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->pos.vy += effect->velocity.vy;
        if (++effect->frame >= g_MagicSmokeFrameCount) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawRing(void) {
    MATRIX matrix = {{{0, 0, 0}, {0, 0, 0}, {0, 0, 0}}, {0, 0, 0}};
    MagicBrandEffect* effect = CURRENT_EFFECT;

    g_MagicRing.color = effect->frame * 0x200;
    matrix.m[0][0] = matrix.m[1][1] = matrix.m[2][2] = effect->size;
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, BRAND_MATRIX);
    SetRotMatrix(BRAND_MATRIX);
    SetTransMatrix(BRAND_MATRIX);
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicRing, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame >= RING_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// Rings one above the other from the ground up: wider to half the height, then narrower again.
void MagicSpawnRings(void) {
    MagicBrandEffect* effect = CURRENT_EFFECT;
    MagicBrandEffect* ring;
    s32 angle;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    for (i = 0; i < 2; i++) {
        ring = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawRing)];
        angle = ((effect->frame * 2 + i) << 11) / (RING_SPAWN_FRAMES * 2);
        ring->pos.vx = effect->pos.vx;
        ring->pos.vy = -(((0x1000 - rcos(angle)) * 500) >> 12);
        ring->pos.vz = effect->pos.vz;
        ring->size = (rsin(angle) * 0x3000) >> 16;
    }
    if (++effect->frame >= RING_SPAWN_FRAMES) {
        effect->startFrame = EFFECT_DONE;
    }
}

// Spreads over the ground below the rings.
void MagicDrawWave(void) {
    MagicBrandEffect* effect = CURRENT_EFFECT;
    MATRIX* matrix = BRAND_MATRIX;
    s32 frame = effect->frame;

    if (frame < WAVE_HOLD_FRAMES) {
        g_MagicWave.color = 0;
    } else if ((frame -= WAVE_HOLD_FRAMES) < WAVE_FADE_FRAMES) {
        g_MagicWave.color = (frame << 12) / WAVE_FADE_FRAMES;
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    g_MagicWaveMatrix.m[0][0] = g_MagicWaveMatrix.m[1][1] = g_MagicWaveMatrix.m[2][2] =
        (effect->frame << 12) / (WAVE_HOLD_FRAMES + WAVE_FADE_FRAMES);
    g_MagicWaveMatrix.t[0] = effect->pos.vx;
    g_MagicWaveMatrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &g_MagicWaveMatrix, matrix);
    SetRotMatrix(matrix);
    SetTransMatrix(matrix);
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicWave, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

#define SPAWN_SLASH(picture, roll)                                                                                     \
    child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSlash)];                                                \
    child->startFrame = picture;                                                                                       \
    child->pos.vx = effect->pos.vx;                                                                                    \
    child->pos.vy = 0;                                                                                                 \
    child->pos.vz = effect->pos.vz;                                                                                    \
    child->velocity.vx = 0;                                                                                            \
    child->velocity.vy = 0;                                                                                            \
    child->velocity.vz = roll;                                                                                         \
    child->depth = effect->depth;                                                                                      \
    BattleFixedPointRampInit(1);

void MagicUpdateBrand(void) {
    MagicBrandEffect* effect = CURRENT_EFFECT;
    MagicBrandEffect* child;
    s32 angle;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == SLASH_FRAME) {
        SPAWN_SLASH(0, -0x100);
    }
    if (effect->frame == SLASH_FRAME + 1) {
        BattleFixedPointRampReconfigure(1);
    }
    if (effect->frame == SLASH_FRAME + 2) {
        SPAWN_SLASH(0, 0x100);
    }
    if (effect->frame == SLASH_FRAME + 3) {
        BattleFixedPointRampReconfigure(1);
    }
    if (effect->frame == SLASH_FRAME + 4) {
        SPAWN_SLASH(1, 0);
    }
    if (effect->frame == SLASH_FRAME + 5) {
        BattleFixedPointRampReconfigure(1);
    }
    if (effect->frame >= SMOKE_FRAME && effect->frame < SMOKE_FRAME + 5) {
        for (i = 0; i < 3; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSmoke)];
            child->startFrame = rand() & 1;
            angle = rand() & 0xFFF;
            child->pos.vx = effect->pos.vx + ((rsin(angle) * 400) >> 12);
            child->pos.vy = -(rand() % 1000);
            child->pos.vz = effect->pos.vz + ((rcos(angle) * 400) >> 12);
            child->velocity.vy = -(rand() % 50 + 50);
            child->depth = 0;
        }
    }
    if (effect->frame == RINGS_FRAME) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicSpawnRings)];
        child->pos = effect->pos;
    }
    if (effect->frame == RINGS_FRAME) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawWave)];
        child->pos.vx = effect->pos.vx;
        child->pos.vz = effect->pos.vz;
    }
    if (effect->frame == HIT_FRAME) {
        BattleQueueTargetImpact(effect->startFrame);
    }
    if (effect->frame == HIT_FRAME) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

void MagicSpawnBrand(s32 target, s32 caster) {
    MagicBrandEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateBrand)];

    effect->startFrame = target;
    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &effect->pos);
    effect->depth = -g_BattleModels[target].collisionRadius;
}

void MagicUpdateSounds(void) {
    MagicBrandEffect* effect = CURRENT_EFFECT;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == SLASH_FRAME) {
        BattleAkaoCommand(AKAO_PLAY_SOUND, BattlePositionToStereoPan(&effect->pos), 0x13A);
    } else if (effect->frame == RINGS_FRAME) {
        BattleAkaoCommand(AKAO_PLAY_SOUND, BattlePositionToStereoPan(&effect->pos), 0x174);
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}
