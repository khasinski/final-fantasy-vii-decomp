//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

// Two crossed slashes and a stab, then the ground cracks: dust, a pillar of rings and a wave.
typedef struct {
    s16 startFrame; // of the attack: its target; of what is only drawn: the picture
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of a slash: its rotation
    s16 depth;
    s16 size;
    s16 pad18[4];
} MagicBrandEffect;

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])
#define BRAND_MATRIX ((MATRIX*)0x1F800000)

extern MagicBrandEffect g_BattleEffectSlots[];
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

    if (frame < 5) {
        *(s32*)&g_MagicSlash.color = 0x2E808080;
    } else if ((frame -= 5) < 5) {
        g_MagicSlash.color.cd = 0x2E;
        g_MagicSlash.color.r = g_MagicSlash.color.g = g_MagicSlash.color.b = -(frame << 7) / 5 + 0x80;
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
        if (++effect->frame >= 8) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// Rings leap out of the ground and fall back, growing and shrinking on the way.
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
        angle = ((effect->frame * 2 + i) << 11) / 30;
        ring->pos.vx = effect->pos.vx;
        ring->pos.vy = -(((0x1000 - rcos(angle)) * 500) >> 12);
        ring->pos.vz = effect->pos.vz;
        ring->size = (rsin(angle) * 0x3000) >> 16;
    }
    if (++effect->frame >= 15) {
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicDrawWave(void) {
    MagicBrandEffect* effect = CURRENT_EFFECT;
    MATRIX* matrix = BRAND_MATRIX;
    s32 frame = effect->frame;

    if (frame < 5) {
        g_MagicWave.color = 0;
    } else if ((frame -= 5) < 10) {
        g_MagicWave.color = (frame << 12) / 10;
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    g_MagicWaveMatrix.m[0][0] = g_MagicWaveMatrix.m[1][1] = g_MagicWaveMatrix.m[2][2] = (effect->frame << 12) / 15;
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
    if (effect->frame == 55) {
        SPAWN_SLASH(0, -0x100);
    }
    if (effect->frame == 56) {
        BattleFixedPointRampReconfigure(1);
    }
    if (effect->frame == 57) {
        SPAWN_SLASH(0, 0x100);
    }
    if (effect->frame == 58) {
        BattleFixedPointRampReconfigure(1);
    }
    if (effect->frame == 59) {
        SPAWN_SLASH(1, 0);
    }
    if (effect->frame == 60) {
        BattleFixedPointRampReconfigure(1);
    }
    if (effect->frame >= 65 && effect->frame < 70) {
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
    if (effect->frame == 75) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicSpawnRings)];
        child->pos = effect->pos;
    }
    if (effect->frame == 75) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawWave)];
        child->pos.vx = effect->pos.vx;
        child->pos.vz = effect->pos.vz;
    }
    if (effect->frame == 85) {
        BattleQueueTargetImpact(effect->startFrame);
    }
    if (effect->frame == 85) {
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
    if (effect->frame == 55) {
        BattleAkaoCommand(0x20, BattlePositionToStereoPan(&effect->pos), 0x13A);
    } else if (effect->frame == 75) {
        BattleAkaoCommand(0x20, BattlePositionToStereoPan(&effect->pos), 0x174);
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}
