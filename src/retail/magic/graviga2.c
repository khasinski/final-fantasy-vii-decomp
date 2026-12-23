//! PSYQ=3.3 CC1=2.6.3

#include <common.h>
#include <battle/battle.h>
#include <magic/magic_private.h>

// Demi 3: the air is sucked in from all around, a dark sphere swallows the targets
// and it bursts in rings of sparks.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // or the rotation
    u8 pad[12];
} MagicGravityEffect;

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])
#define RING_SPARKS 12
#define RING_RADIUS 1000

extern MagicGravityEffect g_BattleEffectSlots[];
extern void* g_MagicPrimBuffer;
extern ModelRenderDesc g_MagicTunnel;
extern SVECTOR g_MagicTunnelRotation;
extern BattleSpriteDesc g_MagicSpark;
extern CVECTOR g_MagicSparkColor;
extern ModelRenderDesc g_MagicSphere;
extern SpriteRenderDesc g_MagicHalo;
extern VECTOR g_MagicHaloScale;
extern VECTOR g_MagicHaloMirror;
extern ModelRenderDesc g_MagicShell;
extern s32 g_MagicHaloFrames[];
extern s32 g_MagicTargets;
extern SVECTOR g_MagicCenter;
extern s32 g_MagicDepth;
extern u_long g_MagicTexture[];
extern CVECTOR g_BattleStageFarColor;

s32 BattleEffectRegister(void (*callback)(void));
void BattleMatrixFromDirection(SVECTOR* direction, MATRIX* m);
void BattleFixedPointRampUpdateInit(s32 level, s32 frames);
void MagicFlipPage(void);
void* MagicAddDarkModel(ModelRenderDesc* desc, u_long* ot, s32 otLen, void* prim);

void MagicDrawTunnel(void) {
    MagicGravityEffect* effect = CURRENT_EFFECT;
    SVECTOR* point = (SVECTOR*)0x1F800000;
    MATRIX* matrix = (MATRIX*)0x1F800008;
    MATRIX* spin = (MATRIX*)0x1F800028;
    VECTOR* step = (VECTOR*)0x1F800048;
    s32 frame;
    s32 i;

    frame = effect->frame;
    if (frame < 15) {
        g_MagicTunnel.color = -(frame << 12) / 15 + 0x1000;
    } else if ((frame -= 15) < 30) {
        g_MagicTunnel.color = 0;
    } else if ((frame -= 30) < 10) {
        g_MagicTunnel.color = (frame << 12) / 10;
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    ApplyMatrixSV(&g_BattleWorldView.m, &effect->pos, point);
    point->vx += g_BattleWorldView.m.t[0];
    point->vy += g_BattleWorldView.m.t[1];
    point->vz += g_BattleWorldView.m.t[2];
    BattleMatrixFromDirection(point, matrix);
    step->vx = step->vy = step->vz = 0x5800;
    ScaleMatrix(matrix, step);
    g_MagicTunnelRotation.vz = effect->frame * 24;
    RotMatrixYXZ(&g_MagicTunnelRotation, spin);
    MulMatrix0(matrix, spin, matrix);
    matrix->t[0] = point->vx;
    matrix->t[1] = point->vy;
    matrix->t[2] = point->vz;
    SetRotMatrix(matrix);
    point->vx = 0;
    point->vy = 0;
    point->vz = -1000;
    ApplyRotMatrix(point, step);
    for (i = 0; i < 1; i++) {
        SetTransMatrix(matrix);
        g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicTunnel, g_cDb->ot, 12, g_MagicPrimBuffer);
        matrix->t[0] += step->vx;
        matrix->t[1] += step->vy;
        matrix->t[2] += step->vz;
    }
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

void MagicAddSpark(SVECTOR* pos, CVECTOR* color, s32 depth) {
    BattleSetBillboardMatrix(pos, 0x900, depth);
    g_MagicSpark.r = color->r;
    g_MagicSpark.g = color->g;
    g_MagicSpark.b = color->b;
    g_MagicPrimBuffer = BattleEffectSpriteAdd(&g_MagicSpark, g_cDb->ot, 12, g_MagicPrimBuffer);
}

void MagicDrawSuckedSpark(void) {
    MagicGravityEffect* effect = CURRENT_EFFECT;
    CVECTOR color;
    s32 frame;

    frame = effect->frame;
    if (frame < 5) {
        color.r = color.g = color.b = (frame << 7) / 5;
    } else if ((frame -= 5) < 5) {
        color.r = color.g = color.b = 0x80;
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    if (!g_BattlePaused) {
        effect->frame++;
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
    }
    MagicAddSpark(&effect->pos, &color, -14);
}

void MagicDrawThrownSpark(void) {
    MagicGravityEffect* effect = CURRENT_EFFECT;
    CVECTOR color;
    s32 frame;

    frame = effect->frame;
    if (frame < 10) {
        color.r = color.g = color.b = 0x80;
    } else if ((frame -= 10) < 5) {
        color.r = color.g = color.b = -(frame << 7) / 5 + 0x80;
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    if (!g_BattlePaused) {
        effect->frame++;
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
    }
    MagicAddSpark(&effect->pos, &color, -14);
}

// Sparks circle the sphere until they are thrown off.
void MagicDrawSparkRing(void) {
    MagicGravityEffect* effect = CURRENT_EFFECT;
    MagicGravityEffect* spark;
    SVECTOR* point = (SVECTOR*)0x1F800000;
    MATRIX* matrix = (MATRIX*)0x1F800008;
    s32 frame;
    s32 radius;
    s32 speed;
    s32 i;

    frame = effect->frame;
    if (frame < 5) {
        radius = frame * (RING_RADIUS / 5);
    } else if ((frame -= 5) < 20) {
        radius = RING_RADIUS;
    } else {
        RotMatrixYXZ(&effect->velocity, matrix);
        for (i = 0; i < RING_SPARKS; i++) {
            s32 angle;

            spark = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawThrownSpark)];
            angle = (i << 12) / RING_SPARKS;
            point->vx = (rsin(angle) * RING_RADIUS) >> 12;
            point->vy = 0;
            point->vz = (rcos(angle) * RING_RADIUS) >> 12;
            ApplyMatrixSV(matrix, point, point);
            spark->pos.vx = point->vx + effect->pos.vx;
            spark->pos.vy = point->vy + effect->pos.vy;
            spark->pos.vz = point->vz + effect->pos.vz;
            speed = rand() % 0x700 + 0x500;
            spark->velocity.vx = (point->vx * speed) >> 12;
            spark->velocity.vy = (point->vy * speed) >> 12;
            spark->velocity.vz = (point->vz * speed) >> 12;
        }
        effect->startFrame = EFFECT_DONE;
        return;
    }
    RotMatrixYXZ(&effect->velocity, matrix);
    for (i = 0; i < RING_SPARKS; i++) {
        s32 angle = (i << 12) / RING_SPARKS;

        point->vx = (radius * rsin(angle)) >> 12;
        point->vy = 0;
        point->vz = (radius * rcos(angle)) >> 12;
        ApplyMatrixSV(matrix, point, point);
        point->vx += effect->pos.vx;
        point->vy += effect->pos.vy;
        point->vz += effect->pos.vz;
        MagicAddSpark(point, &g_MagicSparkColor, g_MagicDepth - 14);
    }
    if (!g_BattlePaused) {
        effect->frame++;
        effect->velocity.vx += 8;
        effect->velocity.vy += 0x80;
        effect->velocity.vz += 0x20;
    }
}

void MagicUpdateSparks(void) {
    MagicGravityEffect* effect = CURRENT_EFFECT;
    MagicGravityEffect* spark;
    SVECTOR* point = (SVECTOR*)0x1F800000;
    SVECTOR* rotation = (SVECTOR*)0x1F800008;
    MATRIX* matrix = (MATRIX*)0x1F800010;
    s32 frame;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    frame = effect->frame;
    if (frame < 15) {
        for (i = 0; i < 2; i++) {
            spark = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSuckedSpark)];
            point->vx = rand() % 3000 + 3000;
            point->vy = 0;
            point->vz = 0;
            rotation->vx = 0;
            rotation->vy = rand() & 0xFFF;
            rotation->vz = rand() % 0xA00 - 0x100;
            RotMatrixYXZ(rotation, matrix);
            ApplyMatrixSV(matrix, point, point);
            spark->pos.vx = g_MagicCenter.vx + point->vx;
            spark->pos.vy = g_MagicCenter.vy + point->vy;
            spark->pos.vz = g_MagicCenter.vz + point->vz;
            spark->velocity.vx = -point->vx / 10;
            spark->velocity.vy = -point->vy / 10;
            spark->velocity.vz = -point->vz / 10;
        }
    } else if ((frame -= 15) >= 10) {
        for (i = 0; i < 3; i++) {
            spark = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSparkRing)];
            spark->pos = g_MagicCenter;
            spark->velocity.vx = (i << 9) / 3;
            spark->velocity.vy = 0;
            spark->velocity.vz = (i << 11) / 3;
        }
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

void MagicDrawSphere(void) {
    MagicGravityEffect* effect = CURRENT_EFFECT;
    MATRIX* scaled = (MATRIX*)0x1F800000;
    MATRIX* matrix;
    s32 frame;
    s32 size;

    frame = effect->frame;
    if (frame < 15) {
        size = frame * 0x3000 / 15;
    } else if ((frame -= 15) < 35) {
        size = 0x3000;
    } else if ((frame -= 35) < 15) {
        size = -(frame * 0x3000) / 15 + 0x3000;
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    g_MagicDepth = -(size * 500) >> 12;
    matrix = BattleSetBillboardMatrix(&effect->pos, (s16)size, g_MagicDepth);
    *scaled = *matrix;
    ScaleMatrix(scaled, &g_MagicHaloScale);
    SetRotMatrix(scaled);
    g_MagicHalo.frameIndex = effect->frame % g_MagicHaloFrames[0];
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicHalo, &g_cDb->ot[-1], 12, g_MagicPrimBuffer);
    *scaled = *matrix;
    ScaleMatrix(scaled, &g_MagicHaloMirror);
    SetRotMatrix(scaled);
    g_MagicHalo.frameIndex = (effect->frame + 5) % g_MagicHaloFrames[0];
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicHalo, &g_cDb->ot[-1], 12, g_MagicPrimBuffer);
    SetRotMatrix(matrix);
    g_MagicPrimBuffer = MagicAddDarkModel(&g_MagicSphere, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

void MagicDrawShell(void) {
    MagicGravityEffect* effect = CURRENT_EFFECT;
    MATRIX* matrix = (MATRIX*)0x1F800000;
    VECTOR* scale = (VECTOR*)0x1F800020;
    s32 frame;

    frame = effect->frame;
    if (frame < 1) {
        g_MagicShell.color = 0;
    } else if ((frame -= 1) < 15) {
        g_MagicShell.color = (frame << 12) / 15;
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    scale->vx = scale->vy = scale->vz = effect->frame * 0x600;
    RotMatrixYXZ(&effect->velocity, matrix);
    ScaleMatrix(matrix, scale);
    matrix->t[0] = effect->pos.vx;
    matrix->t[1] = effect->pos.vy;
    matrix->t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, matrix, matrix);
    SetRotMatrix(matrix);
    SetTransMatrix(matrix);
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = MagicAddDarkModel(&g_MagicShell, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

void MagicUpdateShells(void) {
    MagicGravityEffect* effect = CURRENT_EFFECT;
    MagicGravityEffect* shell;

    if (g_BattlePaused) {
        return;
    }
    if (!(effect->frame & 3)) {
        shell = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawShell)];
        shell->pos = g_MagicCenter;
        shell->velocity.vx = (rand() & 0x3FF) - 0x200;
        shell->velocity.vy = 0;
        shell->velocity.vz = (rand() & 0x3FF) - 0x200;
    }
    if (++effect->frame >= 16) {
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicUpdate(void) {
    MagicGravityEffect* effect = CURRENT_EFFECT;
    MagicGravityEffect* child;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        BattleFixedPointRampUpdateInit(0x800, 4);
        g_BattleStageFarColor.b = g_BattleStageFarColor.g = g_BattleStageFarColor.r = 0x80;
    }
    if (effect->frame == 4) {
        BattleEffectRegister(MagicUpdateSparks);
    }
    if (effect->frame == 4) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSphere)];
        child->pos = g_MagicCenter;
    }
    if (effect->frame == 10) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawTunnel)];
        child->pos = g_MagicCenter;
    }
    if (effect->frame == 54) {
        BattleEffectRegister(MagicUpdateShells);
    }
    if (effect->frame == 69) {
        for (i = 0; i < 10; i++) {
            if ((g_MagicTargets >> i) & 1) {
                BattleQueueTargetImpact(i);
            }
        }
    }
    if (effect->frame == 69) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}
