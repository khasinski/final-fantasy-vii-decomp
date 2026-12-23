//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // or the target
    s16 angle;
    s16 type;
    s16 radius;
    s16 step; // or the frame of arrival
    s16 target;
    s16 caster;
} MagicSerpentEffect;

#define TRAIL_LENGTH 16
#define SEGMENT_COUNT 14
#define FULL_LEVEL 16
#define SHADOW_FRAMES 60
#define PUFF_FRAMES 30
#define RING_COUNT 32

extern MagicSerpentEffect g_BattleEffectSlots[];
extern SVECTOR g_MagicTrail[TRAIL_LENGTH];
extern SpriteRenderDesc g_MagicPuff;
extern SpriteAnim* g_MagicPuffAnims[3];
extern s16 g_MagicTrailCursor;
extern ModelRenderDesc g_MagicSegment;
extern s32* g_MagicSegmentModels[SEGMENT_COUNT];
extern s32* g_MagicHeadModels[4];
extern s32* g_MagicHeadLights[3];
extern s16 g_MagicSegmentLevel;
extern s16 g_MagicSegmentScales[SEGMENT_COUNT];
extern ModelRenderDesc g_MagicShadow;
extern SVECTOR g_MagicShadowAngles;
extern SpriteRenderDesc g_MagicRing;
extern SpriteAnim* g_MagicRingAnims[2];

void MagicDrawPuff(void) {
    MagicSerpentEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, 0x3000, 0);
    g_MagicPuff.frameIndex = effect->frame;
    g_MagicPuff.frames = g_MagicPuffAnims[effect->type];
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicPuff, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (effect->type == 2) {
            effect->pos.vy -= 100;
        }
        effect->frame++;
        if (effect->frame == g_MagicPuffAnims[effect->type]->frameCount) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// The serpent follows the trail its head leaves, one segment to a point.
void MagicDrawSerpent(void) {
    MATRIX world;
    MATRIX view;
    SVECTOR pos;
    SVECTOR next;
    SVECTOR direction;
    VECTOR scale;
    SVECTOR* point;
    SVECTOR* ahead;
    SVECTOR* near;
    MagicSerpentEffect* puff;
    s16 segment;
    s16 i;
    MagicSerpentEffect* effect = CURRENT_EFFECT;

    if (effect->frame >= 15) {
        for (segment = 0; segment < SEGMENT_COUNT; segment++) {
            point = &g_MagicTrail[(g_MagicTrailCursor + segment + 1) & (TRAIL_LENGTH - 1)];
            pos.vx = point->vx;
            pos.vy = point->vy;
            pos.vz = point->vz;
            ahead = &g_MagicTrail[(g_MagicTrailCursor + segment + 2) & (TRAIL_LENGTH - 1)];
            next.vx = ahead->vx;
            next.vy = ahead->vy;
            next.vz = ahead->vz;
            direction.vx = next.vx - pos.vx;
            direction.vy = next.vy - pos.vy;
            direction.vz = next.vz - pos.vz;
            BattleMatrixFromDirection(&direction, &world);
            scale.vx = scale.vy = scale.vz = g_MagicSegmentScales[segment];
            ScaleMatrix(&world, &scale);
            world.t[0] = pos.vx;
            world.t[1] = pos.vy;
            world.t[2] = pos.vz;
            CompMatrix(&g_BattleWorldView.m, &world, &view);
            SetRotMatrix(&view);
            SetTransMatrix(&view);
            SetFarColor(0, 0, 0);
            g_MagicSegment.color = 0x1000 - g_MagicSegmentLevel * 0x1000 / FULL_LEVEL;
            g_MagicSegment.flags =
                g_MagicSegmentLevel != FULL_LEVEL ? MODEL_DEPTH_CUE | MODEL_SEMI_TRANS : MODEL_DEPTH_CUE;
            if (segment == 0) {
                for (i = 0; i < 4; i++) {
                    g_MagicSegment.model = g_MagicHeadModels[i];
                    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicSegment, g_cDb->ot, 12, g_MagicPrimBuffer);
                }
                g_MagicSegment.model = g_MagicHeadLights[effect->frame % 3];
                g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicSegment, g_cDb->ot, 12, g_MagicPrimBuffer);
            } else {
                g_MagicSegment.model = g_MagicSegmentModels[segment];
                g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicSegment, g_cDb->ot, 12, g_MagicPrimBuffer);
            }
        }
    }
    if (!g_BattlePaused) {
        if (effect->frame < effect->step) {
            effect->pos.vx += effect->velocity.vx;
            effect->pos.vz += effect->velocity.vz;
            effect->pos.vy += (rsin(effect->frame * 400) * 120) >> 12;
        } else {
            if (effect->radius != 800) {
                effect->radius += 80;
            }
            effect->pos.vy += ((rsin(effect->frame * 0x200) * 50) >> 12) - 100;
        }
        if (effect->step + 5 < effect->frame) {
            segment = rand() % SEGMENT_COUNT + 1;
            puff = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawPuff)];
            near = &g_MagicTrail[(g_MagicTrailCursor + segment) & (TRAIL_LENGTH - 1)];
            puff->pos.vx = near->vx;
            puff->pos.vy = near->vy;
            puff->pos.vz = near->vz;
            puff->pos.vx += rand() % 1000 - 500;
            puff->pos.vy += rand() % 1000 - 500;
            puff->pos.vz += rand() % 1000 - 500;
            puff->type = 2;
        }
        g_MagicTrail[g_MagicTrailCursor].vx = effect->pos.vx + ((rsin(effect->frame << 8) * effect->radius) >> 12);
        g_MagicTrail[g_MagicTrailCursor].vz = effect->pos.vz + ((rcos(effect->frame << 8) * effect->radius) >> 12);
        g_MagicTrail[g_MagicTrailCursor].vy = effect->pos.vy;
        g_MagicTrailCursor = (g_MagicTrailCursor - 1) & (TRAIL_LENGTH - 1);
        if (effect->frame >= 24 && effect->frame < 40) {
            g_MagicSegmentLevel++;
        }
        if (effect->step + 50 < effect->frame) {
            g_MagicSegmentLevel--;
            if (g_MagicSegmentLevel == 0) {
                effect->startFrame = EFFECT_DONE;
            }
        }
        effect->frame++;
    }
}

void MagicDrawShadow(void) {
    VECTOR scale;
    MATRIX world;
    MATRIX unused;
    MATRIX view;
    MagicSerpentEffect* effect = CURRENT_EFFECT;

    RotMatrix(&g_MagicShadowAngles, &world);
    scale.vx = scale.vy = scale.vz = effect->radius * 80;
    ScaleMatrix(&world, &scale);
    world.t[0] = effect->pos.vx;
    world.t[1] = effect->pos.vy;
    world.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &world, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicShadow, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->step++;
        if (effect->frame < 16) {
            effect->radius += 8;
        }
        if (effect->frame >= 45) {
            effect->radius -= 8;
        }
        effect->frame++;
        if (effect->frame == SHADOW_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawRing(void) {
    SVECTOR pos;
    MagicSerpentEffect* effect = CURRENT_EFFECT;

    pos.vx = effect->pos.vx + ((rsin(effect->angle) * effect->radius * 8) >> 12);
    pos.vz = effect->pos.vz + ((rcos(effect->angle) * effect->radius * 8) >> 12);
    pos.vy = 0;
    BattleSetBillboardMatrix(&pos, 0x3000, 0);
    g_MagicRing.frameIndex = effect->step % 4;
    g_MagicRing.frames = g_MagicRingAnims[effect->type];
    g_MagicRing.color.r = g_MagicRing.color.g = g_MagicRing.color.b = effect->radius;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicRing, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->step++;
        if (effect->frame < 16) {
            effect->radius += 8;
        }
        if (effect->frame >= 45) {
            effect->radius -= 8;
        }
        effect->frame++;
        if (effect->frame == SHADOW_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// Clouds of dust around the target, higher and higher.
void MagicUpdatePuffs(void) {
    MagicSerpentEffect* effect = CURRENT_EFFECT;
    MagicSerpentEffect* puff;
    s16 angle;
    s16 i;
    s32 offset;
    s32 height;

    if (!g_BattlePaused) {
        for (i = 0; i < 2; i++) {
            angle = rand() % 0x1000;
            puff = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawPuff)];
            puff->pos.vx = effect->pos.vx + ((rsin(angle) * 400) >> 12);
            offset = rand();
            height = (u16)effect->pos.vy + effect->frame * 30;
            puff->pos.vy = offset % 600 + height - 800;
            puff->pos.vz = effect->pos.vz + ((rcos(angle) * 400) >> 12);
            puff->type = effect->type;
        }
        effect->frame++;
        if (effect->frame == PUFF_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicUpdateAttack(void) {
    SVECTOR offset;
    MagicSerpentEffect* effect = CURRENT_EFFECT;
    MagicSerpentEffect* child;
    SVECTOR* point;
    s16 angle;
    s16 distance;
    s16 i;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 10) {
        angle = ratan2(effect->velocity.vx - effect->pos.vx, effect->velocity.vz - effect->pos.vz);
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSerpent)];
        child->pos.vx = effect->pos.vx - ((rsin(angle) * 4800) >> 12);
        child->pos.vz = effect->pos.vz - ((rcos(angle) * 4800) >> 12);
        child->pos.vy = -1200;
        for (i = 0; i < TRAIL_LENGTH; i++) {
            point = &g_MagicTrail[i];
            point->vx = child->pos.vx;
            point->vy = child->pos.vy;
            point->vz = child->pos.vz;
        }
        offset.vx = effect->velocity.vx - child->pos.vx;
        offset.vz = effect->velocity.vz - child->pos.vz;
        distance = SquareRoot0(offset.vx * offset.vx + offset.vz * offset.vz);
        child->radius = 0;
        child->step = distance / 200;
        child->velocity.vx = (rsin(angle) * 200) >> 12;
        child->velocity.vz = (rcos(angle) * 200) >> 12;
        child->velocity.vy = 1000 / distance;
        effect->step = child->step + 10;
    }
    if (effect->frame == 34) {
        g_AkaoCmd.opcode = AKAO_PLAY_SLOT2;
        g_AkaoCmd.params[0] = BattlePositionToStereoPan(&effect->pos);
        g_AkaoCmd.params[1] = 0x69;
        AkaoExec();
    }
    if (effect->frame == effect->step) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawShadow)];
        child->pos.vx = effect->velocity.vx;
        child->pos.vy = effect->velocity.vy;
        child->pos.vz = effect->velocity.vz;
        child->radius = 0;
        for (i = 0; i < RING_COUNT; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawRing)];
            child->pos.vx = effect->velocity.vx;
            child->pos.vy = effect->velocity.vy;
            child->pos.vz = effect->velocity.vz;
            child->type = rand() % 2;
            child->step = rand() % 4;
            child->radius = 0;
            child->angle = i * 0x80;
        }
        g_BattleStageFarColor.r = g_BattleStageFarColor.g = g_BattleStageFarColor.b = 0x10;
        BattleFixedPointRampUpdateInit(0x1000, 10);
        g_AkaoCmd.opcode = AKAO_PLAY_SLOT1;
        g_AkaoCmd.params[0] = BattlePositionToStereoPan(&effect->velocity);
        g_AkaoCmd.params[1] = 0x241;
        AkaoExec();
    }
    if (effect->frame == effect->step + 20) {
        BattleQueueTargetImpact(effect->target);
    }
    if (effect->frame == effect->step + 40) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdatePuffs)];
        BattleGetPartPosition(effect->caster, g_BattleModels[effect->caster].boneIndices[0], &child->pos);
        child->type = 0;
        g_AkaoCmd.opcode = AKAO_PLAY_SLOT2;
        g_AkaoCmd.params[0] = BattlePositionToStereoPan(&effect->pos);
        g_AkaoCmd.params[1] = 0x1F;
        AkaoExec();
    }
    if (effect->frame == effect->step + 60) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdatePuffs)];
        BattleGetPartPosition(effect->caster, g_BattleModels[effect->caster].boneIndices[0], &child->pos);
        child->type = 1;
        g_AkaoCmd.opcode = AKAO_PLAY_SLOT2;
        g_AkaoCmd.params[0] = BattlePositionToStereoPan(&effect->pos);
        g_AkaoCmd.params[1] = 8;
        AkaoExec();
    }
    effect->frame++;
    if (effect->frame == effect->step + 90) {
        BattleFixedPointRampUpdateInit(0, 10);
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicAttachTarget(s32 target, s32 caster) {
    SVECTOR* pos;
    SVECTOR* first;
    MagicSerpentEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateAttack)];

    BattleGetPartPosition(caster, g_BattleModels[caster].boneIndices[0], &effect->pos);
    first = &g_BattleModels->rootTrans;
    pos = (SVECTOR*)((u8*)first + target * sizeof(BattleModel));
    effect->velocity.vx = pos->vx;
    effect->velocity.vy = pos->vy;
    effect->velocity.vz = pos->vz;
    effect->caster = caster;
    effect->target = target;
    effect->step = 300;
}
