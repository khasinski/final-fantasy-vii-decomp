//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

// Exhaust fumes: puffs shoot at the target and burst into a cloud and twelve curling wisps.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of the cloud: where the target is
    s16 size;
    s16 kind; // of a wisp: the phase of its curl
    s16 target;
    s16 pad1A[3];
} MagicSmogEffect;

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])
#define WISP_SEGMENTS 8
#define WISP_FRAMES 20
#define PUFF_FRAMES 8
#define PUFF_COUNT 6
#define CLOUD_FRAMES 30

extern MagicSmogEffect g_BattleEffectSlots[];
extern SpriteRenderDesc g_MagicSmoke;
extern s16 g_MagicSmokeSizes[7];
extern SpriteAnim* g_MagicSmokeFrames[7];
extern SpriteRenderDesc g_MagicPuff;
extern s16 g_MagicPuffSizes[PUFF_COUNT];
extern u_long g_MagicTexture[];

void MagicAnimationRegister(s32 targetMask, s32 caster, s32 delay, void (*callback)(s32, s32));

void MagicDrawSmoke(void) {
    MagicSmogEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, g_MagicSmokeSizes[effect->kind], 0);
    g_MagicSmoke.frameIndex = effect->frame;
    g_MagicSmoke.frames = g_MagicSmokeFrames[effect->kind];
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicSmoke, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame == g_MagicSmokeFrames[effect->kind]->frameCount) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// A strip of smoke, bent into a sine wave.
void MagicAddWisp(s16 width, s16 phase, s16 step, s16 grey) {
    SVECTOR from[2];
    SVECTOR to[2];
    long p;
    long flag;
    u16 clut;
    u16 tpage;
    s32 color;
    s32 level;
    POLY_FT4* poly;
    s32 x;
    s32 x2;
    s32 otz;
    s16 i;

    level = grey;
    color = 0x2E000000 | (level << 16) | (level << 8) | level;
    tpage = GetTPage(0, 1, 960, 0);
    clut = GetClut(128, 483);
    poly = g_MagicPrimBuffer;
    for (i = 0; i < WISP_SEGMENTS; i++) {
        x = (rsin(phase + i * step) * width) >> 12;
        x2 = (rsin(phase + (i + 1) * step) * width) >> 12;
        from[0].vx = x - 64;
        from[1].vx = x + 64;
        from[0].vy = from[1].vy = i * 16 - 64;
        to[0].vx = x2 - 64;
        to[1].vx = x2 + 64;
        to[0].vy = to[1].vy = (i + 1) * 16 - 64;
        from[0].vx <<= 3;
        from[1].vx <<= 3;
        to[0].vx <<= 3;
        to[1].vx <<= 3;
        from[0].vy <<= 3;
        from[1].vy <<= 3;
        to[0].vy <<= 3;
        to[1].vy <<= 3;
        from[0].vz = from[1].vz = to[0].vz = to[1].vz = 0;
        otz = RotTransPers4(&from[0], &from[1], &to[0], &to[1], (long*)&poly->x0, (long*)&poly->x1, (long*)&poly->x2,
                            (long*)&poly->x3, &p, &flag);
        if (otz > 0) {
            *(s32*)poly = 0x09000000;
            *(s32*)&poly->r0 = color;
            poly->u1 = poly->u3 = 128;
            poly->v0 = poly->v1 = i * 16;
            poly->u0 = poly->u2 = 0;
            poly->v2 = poly->v3 = (i + 1) * 16;
            poly->tpage = tpage;
            poly->clut = clut;
            addPrim(&g_cDb->ot[otz >> 2], poly);
            poly++;
        }
    }
    g_MagicPrimBuffer = poly;
}

void MagicDrawWisp(void) {
    MagicSmogEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, 0x1800, 0);
    MagicAddWisp(8, effect->kind, 0x320, 120 - effect->frame * 6);
    effect->kind += 0x100;
    if (!g_BattlePaused) {
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        effect->velocity.vx -= effect->velocity.vx / 8;
        effect->velocity.vy -= effect->velocity.vy / 8;
        effect->velocity.vz -= effect->velocity.vz / 8;
        if (++effect->frame == WISP_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawPuff(void) {
    MagicSmogEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, (s16)(g_MagicPuffSizes[effect->size] * 3 >> 1), 0);
    g_MagicPuff.color.r = g_MagicPuff.color.g = g_MagicPuff.color.b = 0x80 - effect->frame * 4;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicPuff, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        if (++effect->frame == PUFF_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

#define SPAWN_SMOKE(range)                                                                                             \
    child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSmoke)];                                                \
    child->pos.vx = effect->velocity.vx + rand() % (range) - (range) / 2;                                              \
    child->pos.vy = effect->velocity.vy + rand() % (range) - (range) / 2;                                              \
    child->pos.vz = effect->velocity.vz + rand() % (range) - (range) / 2;

void MagicUpdateSmog(void) {
    MagicSmogEffect* effect = CURRENT_EFFECT;
    MagicSmogEffect* child;
    MATRIX matrix;
    SVECTOR direction;
    SVECTOR offset;
    s16 i;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        direction.vx = effect->velocity.vx - effect->pos.vx;
        direction.vy = effect->velocity.vy - effect->pos.vy;
        direction.vz = effect->velocity.vz - effect->pos.vz;
        BattleMatrixFromDirection(&direction, &matrix);
        offset.vx = 0;
        offset.vy = 0;
        offset.vz = 300;
        ApplyMatrixSV(&matrix, &offset, &offset);
        for (i = 0; i < PUFF_COUNT; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawPuff)];
            child->velocity.vx = direction.vx / 14;
            child->velocity.vy = direction.vy / 14;
            child->velocity.vz = direction.vz / 14;
            child->pos.vx = effect->pos.vx + offset.vx * (6 - i);
            child->pos.vy = effect->pos.vy + offset.vy * (6 - i);
            child->pos.vz = effect->pos.vz + offset.vz * (6 - i);
            child->size = i;
        }
    }
    if (effect->frame == 8) {
        SPAWN_SMOKE(600);
        child->kind = 1;
        for (i = 0; i < 4; i++) {
            SPAWN_SMOKE(1200);
            child->kind = 0;
        }
        for (i = 0; i < 12; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawWisp)];
            child->pos.vx = effect->velocity.vx;
            child->pos.vy = effect->velocity.vy;
            child->pos.vz = effect->velocity.vz;
            offset.vx = 0;
            offset.vy = 0;
            offset.vz = 200;
            direction.vx = rand() % 4096;
            direction.vy = rand() % 4096;
            direction.vz = 0;
            RotMatrixYXZ(&direction, &matrix);
            ApplyMatrixSV(&matrix, &offset, &child->velocity);
            child->kind = 0;
        }
    }
    if (effect->frame >= 9 && effect->frame < 28) {
        SPAWN_SMOKE(1000);
        child->kind = 6;
        SPAWN_SMOKE(1000);
        child->kind = rand() % 4 + 2;
    }
    if (effect->frame == 25) {
        BattleQueueTargetImpact(effect->target);
    }
    if (++effect->frame == CLOUD_FRAMES) {
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicSpawnSmog(s32 target, s32 caster) {
    MagicSmogEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateSmog)];

    BattleGetPartPosition(caster, g_BattleModels[caster].boneIndices[9], &effect->pos);
    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &effect->velocity);
    effect->target = target;
}

void MagicStart(s32 targets, s32 caster) {
    BattleEffectRegister(MagicFlipPage);
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    MagicAnimationRegister(targets, caster, 4, MagicSpawnSmog);
    BattlePlaySoundAtActor(0x8A, caster, 0x40);
}
