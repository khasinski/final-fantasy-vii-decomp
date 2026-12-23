//! PSYQ=3.3 CC1=2.6.3
#include "graviga1.h"
#include "model_prims.h"

#define CIRCLE_SPARKS 16

extern SpriteRenderDesc g_MagicFlare;
extern BattleSpriteDesc g_MagicGlow;
extern BattleSpriteDesc g_MagicSpark;
extern SpriteRenderDesc g_MagicHalo;

void MagicDrawFlare(void) {
    MagicGravityEffect* effect = CURRENT_EFFECT;
    s32 depth = BattleSetBillboardMatrix(&effect->pos, 0x1200, 0)->t[2];

    if (depth > 0) {
        BattleAddDrawModePrim(&g_cDb->ot[depth >> 4], BLEND_ADD);
        g_MagicFlare.frameIndex = effect->frame;
        g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicFlare, g_cDb->ot, 12, g_MagicPrimBuffer);
    }
    if (!g_BattlePaused) {
        if (++effect->frame >= 5) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// Flies to the target, leaving flares behind.
void MagicUpdateShot(void) {
    MagicGravityEffect* effect = CURRENT_EFFECT;
    MagicGravityEffect* flare;

    if (g_BattlePaused) {
        return;
    }
    effect->pos.vx += effect->velocity.vx;
    effect->pos.vy += effect->velocity.vy;
    effect->pos.vz += effect->velocity.vz;
    flare = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawFlare)];
    flare->pos = effect->pos;
    if (++effect->frame >= 8) {
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicDrawGlow(void) {
    MagicGravityEffect* effect = CURRENT_EFFECT;
    s32 frame;
    s32 size;
    s32 depth;

    frame = effect->frame;
    if (frame < 15) {
        g_MagicGlow.r = g_MagicGlow.g = g_MagicGlow.b = 0x80;
        size = frame * 0x2400 / 15 + 0x100;
    } else if ((frame -= 15) < 20) {
        g_MagicGlow.r = g_MagicGlow.g = g_MagicGlow.b = 0x80;
        size = 0x2500;
    } else if ((frame -= 20) < 15) {
        g_MagicGlow.r = g_MagicGlow.g = g_MagicGlow.b = -(frame << 7) / 15 + 0x80;
        size = frame * 0x1B00 / 15 + 0x2500;
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    depth = BattleSetBillboardMatrix(&effect->pos, (s16)size, effect->depth)->t[2];
    if (depth > 0) {
        BattleAddDrawModePrim(&g_cDb->ot[depth >> 4], BLEND_ADD);
        g_MagicPrimBuffer = BattleEffectSpriteAdd(&g_MagicGlow, g_cDb->ot, 12, g_MagicPrimBuffer);
    }
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

// Sparks on a figure of eight that turns around the target.
void MagicDrawCircle(void) {
    SVECTOR point;
    SVECTOR unused; // the original reserves this space
    MATRIX matrix;
    MagicGravityEffect* effect = CURRENT_EFFECT;
    s32 frame;
    s32 radius;
    s32 angle;
    s32 i;

    frame = effect->frame;
    if (frame < 5) {
        g_MagicSpark.r = g_MagicSpark.g = g_MagicSpark.b = (frame << 7) / 5;
    } else if ((frame -= 5) < 30) {
        g_MagicSpark.r = g_MagicSpark.g = g_MagicSpark.b = 0x80;
    } else if ((frame -= 30) < 5) {
        g_MagicSpark.r = g_MagicSpark.g = g_MagicSpark.b = -(frame << 7) / 5 + 0x80;
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    radius = (effect->depth * (((rsin(((effect->startFrame + effect->frame) << 12) / 30) << 10) >> 12) + 0xC00)) >> 12;
    for (i = 0; i < CIRCLE_SPARKS; i++) {
        angle = (effect->frame << 6) + (i << 8);
        point.vx = (((rsin(angle) * rcos(angle)) >> 12) * radius) >> 12;
        point.vy = (rcos(angle) * radius) >> 12;
        point.vz = 0;
        RotMatrixYXZ(&effect->velocity, &matrix);
        ApplyMatrixSV(&matrix, &point, &point);
        point.vx += effect->pos.vx;
        point.vy += effect->pos.vy;
        point.vz += effect->pos.vz;
        BattleSetBillboardMatrix(&point, 0x900, 0);
        g_MagicPrimBuffer = BattleEffectSpriteAdd(&g_MagicSpark, g_cDb->ot, 12, g_MagicPrimBuffer);
    }
    if (!g_BattlePaused) {
        effect->velocity.vx += 0x50;
        effect->velocity.vy += 0x40;
        effect->velocity.vz += 0x50;
        effect->frame++;
    }
}

void MagicDrawHalo(void) {
    MagicGravityEffect* effect = CURRENT_EFFECT;
    MATRIX* matrix;
    s32 frame;

    frame = effect->frame;
    if (frame < 5) {
        g_MagicHalo.color.r = g_MagicHalo.color.g = g_MagicHalo.color.b = (frame << 7) / 5;
    } else if ((frame -= 5) < 40) {
        g_MagicHalo.color.r = g_MagicHalo.color.g = g_MagicHalo.color.b = 0x80;
    } else if ((frame -= 40) < 5) {
        g_MagicHalo.color.r = g_MagicHalo.color.g = g_MagicHalo.color.b = -(frame << 7) / 5 + 0x80;
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    g_MagicHalo.frameIndex = (effect->frame + effect->startFrame) % 12;
    matrix = BattleSetBillboardMatrix(&effect->pos, effect->size, effect->depth);
    matrix->t[0] += effect->velocity.vx;
    matrix->t[1] += effect->velocity.vy;
    SetTransMatrix(matrix);
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicHalo, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

// A streak grows from its start in two frames, then its start catches up.
void MagicDrawStreak(MagicStreak* streak) {
    SVECTOR* points = (SVECTOR*)0x1F800000;
    SVECTOR* end = points + 1;
    SVECTOR* side = points + 2;
    POLY_G4* prim;
    s32 frame;
    s32 otz;
    s32 p;
    s32 flag;

    end->vx = streak->end.vx;
    points[0].vx = streak->start.vx;
    side->vx = end->vx - points[0].vx;
    end->vy = streak->end.vy;
    points[0].vy = streak->start.vy;
    side->vy = end->vy - points[0].vy;
    side->vz = end->vz = points[0].vz = 0;
    frame = streak->frame;
    if (frame < 2) {
        end->vx = points[0].vx + side->vx * frame / 2;
        end->vy = points[0].vy + side->vy * frame / 2;
    } else if ((frame -= 2) < 2) {
        points[0].vx = points[0].vx + side->vx * frame / 2;
        points[0].vy = points[0].vy + side->vy * frame / 2;
    } else {
        streak->startFrame = EFFECT_DONE;
        return;
    }
    prim = g_MagicPrimBuffer;
    otz = RotTransPers3(&points[0], &points[1], &points[1], (s32*)&prim->x1, (s32*)&prim->x2, (s32*)&prim->x2, &p,
                        &flag);
    if (!(flag & MODEL_CLIP_FLAGS)) {
        prim->tag = 8 << 24;
        PRIM_WORD(prim->r0) = PRIM_WORD(prim->r1) = PRIM_WORD(prim->r3) = 0x3A000000;
        PRIM_WORD(prim->r2) = 0x3A606060;
        prim->x0 = prim->x2 + streak->startSide.vx;
        prim->y0 = prim->y2 + streak->startSide.vy;
        prim->x3 = prim->x2 + streak->endSide.vx;
        prim->y3 = prim->y2 + streak->endSide.vy;
        AddPrim(&g_cDb->ot[otz >> 2], prim);
        g_MagicPrimBuffer = prim + 1;
    }
    if (!g_BattlePaused) {
        streak->frame++;
    }
}

// Returns how many are left.
s32 MagicDrawStreaks(void) {
    s32 count = 0;
    s32 i;

    for (i = 0; i < STREAK_COUNT; i++) {
        if (g_MagicStreaks[i].startFrame != EFFECT_DONE) {
            MagicDrawStreak(&g_MagicStreaks[i]);
            count++;
        }
    }
    return count;
}

void MagicUpdateStreaks(void) {
    MagicGravityEffect* effect = CURRENT_EFFECT;
    VECTOR* direction = (VECTOR*)0x1F800000;
    SVECTOR* normal = (SVECTOR*)0x1F800010;
    MATRIX* matrix;
    s32 near;
    s32 far;
    s32 angle;
    s32 sine;
    s32 cosine;
    s32 i;
    s32 j;

    if (!g_BattlePaused) {
        if (effect->frame < 40) {
            for (i = 0; i < 5; i++) {
                for (j = 0; j < STREAK_COUNT; j++) {
                    if (g_MagicStreaks[j].startFrame == EFFECT_DONE) {
                        g_MagicStreaks[j].frame = 0;
                        g_MagicStreaks[j].startFrame = 0;
                        near = rand() % 1500 + 500;
                        far = (near + 1000) + rand() % 1000;
                        angle = rand() & 0xFFF;
                        sine = rsin(angle);
                        cosine = rcos(angle);
                        g_MagicStreaks[j].start.vx = (far * sine) >> 12;
                        g_MagicStreaks[j].start.vy = (far * cosine) >> 12;
                        g_MagicStreaks[j].end.vx = (near * sine) >> 12;
                        g_MagicStreaks[j].end.vy = (near * cosine) >> 12;
                        direction->vx = g_MagicStreaks[j].end.vy - g_MagicStreaks[j].start.vy;
                        direction->vy = g_MagicStreaks[j].start.vx - g_MagicStreaks[j].end.vx;
                        direction->vz = 0;
                        VectorNormalS(direction, normal);
                        g_MagicStreaks[j].startSide.vx = (normal->vx + normal->vy) >> 12;
                        g_MagicStreaks[j].startSide.vy = (normal->vy - normal->vx) >> 12;
                        g_MagicStreaks[j].endSide.vx = (normal->vy - normal->vx) >> 12;
                        g_MagicStreaks[j].endSide.vy = (-normal->vy - normal->vx) >> 12;
                        break;
                    }
                }
            }
        }
        effect->frame++;
    }
    matrix = BattleSetBillboardMatrix(&effect->pos, 0x1000, 0);
    BattleAddDrawModePrim(&g_cDb->ot[matrix->t[2] >> 4], BLEND_ADD);
    if (MagicDrawStreaks() == 0) {
        effect->startFrame = EFFECT_DONE;
    }
    BattleAddDrawModePrim(&g_cDb->ot[matrix->t[2] >> 4], BLEND_SUBTRACT);
}

void MagicUpdateAttack(void) {
    SVECTOR center;
    SVECTOR unused;
    MagicGravityEffect* effect = CURRENT_EFFECT;
    MagicGravityEffect* child;
    s32 frame;

    if (g_BattlePaused) {
        return;
    }
    frame = effect->frame;
    if (frame == 0) {
        BattleFixedPointRampUpdateInit(0x400, 4);
        g_BattleStageFarColor.b = g_BattleStageFarColor.g = g_BattleStageFarColor.r = 0xFF;
    }
    frame -= 4;
    if (frame == 0) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateShot)];
        BattleGetPartPosition(effect->caster, g_BattleModels[effect->caster].boneIndices[0], &child->pos);
        center = effect->pos;
        child->velocity.vx = (center.vx - child->pos.vx) / 8;
        child->velocity.vy = (center.vy - child->pos.vy) / 8;
        child->velocity.vz = (center.vz - child->pos.vz) / 8;
        BattleAkaoCommand(AKAO_PLAY_SOUND, BattlePositionToStereoPan(&child->pos), 0x50);
    }
    if (frame == 12) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawCircle)];
        child->startFrame = 0;
        child->pos = effect->pos;
        child->depth = 1000;
        child->velocity.vx = child->velocity.vy = child->velocity.vz = 0;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawCircle)];
        child->startFrame = 15;
        child->pos = effect->pos;
        child->depth = 1000;
        child->velocity.vx = 0;
        child->velocity.vy = 0x400;
        child->velocity.vz = 0;
    }
    if (frame == 8) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawHalo)];
        child->startFrame = 0;
        child->pos = effect->pos;
        child->velocity.vx = 0;
        child->velocity.vy = -500;
        child->depth = -g_BattleModels[effect->target].collisionRadius;
        child->size = 0x2000;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawHalo)];
        child->startFrame = 2;
        child->pos = effect->pos;
        child->velocity.vx = -300;
        child->velocity.vy = 0;
        child->depth = -g_BattleModels[effect->target].collisionRadius;
        child->size = 0x2000;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawHalo)];
        child->startFrame = 4;
        child->pos = effect->pos;
        child->velocity.vx = 300;
        child->velocity.vy = 200;
        child->depth = -g_BattleModels[effect->target].collisionRadius;
        child->size = 0x2000;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawGlow)];
        child->pos = effect->pos;
        child->depth = -g_BattleModels[effect->target].collisionRadius;
        BattleAkaoCommand(AKAO_PLAY_SOUND, BattlePositionToStereoPan(&child->pos), 0x4A);
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateStreaks)];
        child->pos = effect->pos;
    }
    if (frame == 15) {
        BattleQueueTargetImpact(effect->target);
    }
    if (frame >= 15) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}
