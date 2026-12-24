//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"
#include "effect_prims.h"
#include "model_prims.h"
#include "spad_stack.h"
#include <psxsdk/inline_c.h>

// Four rings leave the caster, hang swaying around the targets, then grow and fade away.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos; // pad: where a ring is in its sway
    s16 velocityX;
    s16 velocityY;
    s16 velocityZ;
    s16 delay;
    s16 angle;
    s16 spin;
    s16 size;   // of the attack: how far from the middle the rings hang
    s16 growth; // of the attack: their spread in height
    s16 waited;
    s16 index;
} MagicRingEffect;

// The renderer's variables, in the scratchpad.
typedef struct {
    s32* model;
    u_long* ot;
    s32 otLen;
    POLY_FT3* prim;
    u32 tpage; // in the upper half
    s32 opz;
    s32 pad18;
    s32 otz;
    s32 flag;
    u8 pad24[0x40];
    SVECTOR vertices[3];
    u8 pad7C[0x50];
    s32 tint; // how far the colour has moved to the far colour
    s32 dark; // and from there to black
    CVECTOR tinted;
    u8 padD8[4];
    CVECTOR color;
    CVECTOR farColor;
} RingWork;

#define RING_WORK ((RingWork*)0x1F800000)
#define CASTER_BONE 10

// Of a ring: it flies to its place, sways there, then turns red, grows and gets dark.
#define RING_FLIGHT_FRAMES 6
#define RING_GROW_FRAME 20
#define RING_DARK_FRAME 26
#define RING_FRAMES 42

// Of the attack
#define STAGE_DARKEN_FRAME 8
#define RINGS_FRAME 25
#define RINGS 4
#define HIT_FRAME 62
#define STAGE_BRIGHTEN_FRAME 66
#define STAGE_FADE_FRAMES 8
#define STAGE_LEVEL_STEP 0x180

extern MagicRingEffect g_BattleEffectSlots[];
extern s32 g_MagicSparkModel[];
extern s32 g_MagicSparkSizes[];
extern s32 g_MagicRingModel[];
extern VECTOR g_MagicForward;
extern s32 g_MagicTargets;
extern s32 g_MagicCaster;
extern SVECTOR g_MagicCasterPos;
extern s32 g_MagicRingCount;
extern SVECTOR g_MagicRingTilts[16];
extern s32 g_MagicSoundPlayed;
extern s32* g_MagicPageTask;
extern u_long g_MagicTexture[];

void MagicSelectPage(void);

static ModelFaceFT3* AddRingFaces(RingWork* work, u8* pool, u16* list) {
    ModelFaceFT3* face = (ModelFaceFT3*)(list + 2);
    POLY_FT3* prim = work->prim;
    s32 count = *list;
    s32 shift = 14 - work->otLen;
    s32 i;

    for (i = 0; i < count; i++, face++) {
        work->vertices[0] = *MODEL_VERTEX(pool, (u16)face->v0);
        work->vertices[1] = *MODEL_VERTEX(pool, (u16)face->v1);
        work->vertices[2] = *MODEL_VERTEX(pool, (u16)face->v2);
        gte_ldv3(&work->vertices[0], &work->vertices[1], &work->vertices[2]);
        gte_rtpt();
        setlen(prim, 7);
        PRIM_WORD(prim->u1) = face->uv1 | work->tpage;
        PRIM_WORD(prim->u0) = face->uv0;
        gte_stflg(&work->flag);
        if (!(work->flag & GTE_CLIP_FLAGS)) {
            gte_nclip();
            PRIM_HALF(prim->u2) = face->uv2;
            gte_stopz(&work->opz);
            if (work->opz > 0) {
                gte_stsxy3(&prim->x0, &prim->x1, &prim->x2);
                gte_avsz3();
                gte_stotz(&work->otz);
                SetFarColor(work->farColor.r, work->farColor.g, work->farColor.b);
                gte_ldrgb(&work->color);
                gte_lddp(work->tint);
                gte_dpcs();
                gte_strgb(&work->tinted);
                if (work->dark != 0) {
                    SetFarColor(0, 0, 0);
                    gte_ldrgb(&work->tinted);
                    gte_lddp(work->dark);
                    gte_dpcs();
                    gte_strgb(&prim->r0);
                    setcode(prim, MODEL_FT3_CODE | PRIM_TRANS);
                } else {
                    PRIM_WORD(prim->r0) = PRIM_WORD(work->tinted);
                    setcode(prim, MODEL_FT3_CODE | PRIM_TRANS);
                }
                addPrim(&work->ot[work->otz >> shift], prim);
                prim++;
            }
        }
    }
    work->prim = prim;
    return face;
}

static void* AddRingModel(RingWork* work) {
    u8* pool = MODEL_POOL(work->model);
    u16* list = (u16*)(pool + *work->model);

    work->tpage = *(u32*)list & 0xFFFF0000;
    SetSpadStack(0x1F8003FC);
    AddRingFaces(work, pool, list);
    ResetSpadStack();
    return work->prim;
}

void MagicDrawSpark(void) {
    MagicRingEffect* effect = CURRENT_EFFECT;
    s32 size;

    if (effect->waited < effect->delay) {
        if (!g_BattlePaused) {
            effect->waited++;
        }
        return;
    }
    size = effect->size * g_MagicSparkSizes[effect->frame];
    BattleSetBillboardMatrix(&effect->pos, (s16)(size >> 12), -(size >> 14));
    SCRATCH_MODEL->model = g_MagicSparkModel;
    SCRATCH_MODEL->flags = MODEL_DEPTH_CUE | MODEL_SEMI_TRANS;
    SCRATCH_MODEL->uvOffset = 0;
    SCRATCH_MODEL->color = 0;
    SCRATCH_MODEL->tpage = 0;
    SCRATCH_MODEL->clut = 0;
    g_MagicPrimBuffer = BattleModelAddPrims(SCRATCH_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 4) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

// Each ring is drawn twice, the second time smaller and turning the other way.
void MagicDrawRing(void) {
    MagicRingEffect* effect = CURRENT_EFFECT;
    RingWork* work;
    s32 sway;
    SVECTOR rotation;
    MATRIX outer;
    MATRIX tilt;
    MATRIX inner;
    VECTOR scale;

    if (effect->waited < effect->delay) {
        if (!g_BattlePaused) {
            effect->waited++;
        }
        return;
    }
    rotation.vx = 0;
    rotation.vy = effect->angle;
    rotation.vz = 0;
    RotMatrix(&rotation, &outer);
    outer.t[0] = effect->pos.vx;
    outer.t[1] = effect->pos.vy;
    outer.t[2] = effect->pos.vz;
    rotation.vx = 0;
    rotation.vy = -(effect->angle >> 1) - 0x400;
    rotation.vz = 0;
    RotMatrix(&rotation, &inner);
    inner.t[0] = effect->pos.vx;
    inner.t[1] = effect->pos.vy;
    inner.t[2] = effect->pos.vz;
    rotation.vx = g_MagicRingTilts[effect->index].vx;
    rotation.vy = 0;
    rotation.vz = g_MagicRingTilts[effect->index].vz;
    RotMatrix(&rotation, &tilt);
    MulMatrix2(&tilt, &outer);
    MulMatrix2(&tilt, &inner);
    scale.vx = scale.vy = scale.vz = effect->size;
    ScaleMatrix(&outer, &scale);
    scale.vx = scale.vy = scale.vz = (s16)(effect->size / 3) * 2;
    ScaleMatrix(&inner, &scale);
    CompMatrix(&g_BattleWorldView.m, &outer, &outer);
    SetRotMatrix(&outer);
    SetTransMatrix(&outer);
    work = RING_WORK;
    work->model = g_MagicRingModel;
    RING_WORK->otLen = 12;
    RING_WORK->ot = g_cDb->ot;
    RING_WORK->prim = g_MagicPrimBuffer;
    if (effect->frame >= RING_GROW_FRAME) {
        RING_WORK->color.r = RING_WORK->color.g = RING_WORK->color.b = 0x80;
        RING_WORK->farColor.r = 0xC0;
        RING_WORK->farColor.g = RING_WORK->farColor.b = 0x40;
        RING_WORK->tint = (effect->frame - RING_GROW_FRAME) * 186;
        if (effect->frame >= RING_DARK_FRAME) {
            RING_WORK->dark = (effect->frame - RING_DARK_FRAME) << 8;
        } else {
            RING_WORK->dark = 0;
        }
    } else {
        RING_WORK->color.r = RING_WORK->color.g = RING_WORK->color.b = 0x80;
        RING_WORK->tint = RING_WORK->dark = 0;
    }
    g_MagicPrimBuffer = AddRingModel(work);
    CompMatrix(&g_BattleWorldView.m, &inner, &inner);
    SetRotMatrix(&inner);
    SetTransMatrix(&inner);
    if (effect->frame >= RING_GROW_FRAME) {
        work->color.r = work->color.g = work->color.b = 0x60;
        work->farColor.r = 0x50;
        work->farColor.g = work->farColor.b = 0x28;
    }
    g_MagicPrimBuffer = AddRingModel(work);
    if (effect->frame >= RING_FRAMES) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->angle += effect->spin;
        if (effect->frame < RING_FLIGHT_FRAMES) {
            effect->pos.vx += effect->velocityX;
            effect->pos.vy += effect->velocityY;
            effect->pos.vz += effect->velocityZ;
            effect->velocityX -= effect->velocityX >> 2;
            effect->velocityZ -= effect->velocityZ >> 2;
        } else if (effect->frame < RING_GROW_FRAME) {
            sway = rsin(effect->pos.pad);
            effect->pos.pad += rand() % 44 + 150;
            effect->pos.vy += (sway * 80) >> 12;
        } else {
            effect->spin -= effect->spin >> 3;
            effect->size += effect->growth;
            effect->growth -= effect->growth / 5;
            if (effect->growth < 0) {
                effect->growth = 0;
            }
        }
        if (effect->frame == RING_GROW_FRAME && !g_MagicSoundPlayed) {
            BattleAkaoCommand(AKAO_PLAY_SOUND, BattleEntityGetStereoPan(g_MagicTargets), 0x175);
            g_MagicSoundPlayed = true;
        }
        effect->frame++;
    }
}

// Sparks around a place. Nothing starts this.
void MagicUpdateSparks(void) {
    MagicRingEffect* effect;
    MagicRingEffect* child;
    s32 count;
    s32 radius;
    s32 spread;
    s32 size;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    effect = CURRENT_EFFECT;
    if (effect->frame == 0) {
        count = rand() % 2 + 5;
        radius = effect->size + 0xE0;
        if (radius > 0x4F2) {
            radius = 0x4F2;
        }
        spread = radius * 2;
        size = (effect->size << 12) / 1300;
        for (i = 0; i < count; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSpark)];
            child->pos = effect->pos;
            child->pos.vx += rand() % spread - radius;
            child->pos.vy += rand() % spread - radius;
            child->pos.vz += rand() % spread - radius;
            child->delay = rand() % 4 + i * 2;
            child->size = (size * (rand() % 3072 + 0xE00)) >> 12;
            child->waited = 0;
        }
    }
    if (effect->frame >= 16) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

void MagicUpdateAttack(void) {
    MagicRingEffect* effect;
    MagicRingEffect* child;
    SVECTOR rotation;
    SVECTOR goal;
    MATRIX matrix;
    VECTOR direction;
    s32 scale;
    s32 level;
    s32 angle;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    effect = CURRENT_EFFECT;
    if (effect->frame == RINGS_FRAME) {
        BattleGetPartPosition(
            g_MagicCaster, g_BattleModels[g_MagicCaster].boneIndices[CASTER_BONE], &g_MagicCasterPos);
        angle = rand() % 0x1000;
        rotation.vx = rotation.vz = 0;
        for (i = 0; i < RINGS; i++) {
            angle += rand() % 0x200 + 0x200;
            rotation.vy = angle;
            RotMatrix(&rotation, &matrix);
            ApplyMatrixLV(&matrix, &g_MagicForward, &direction);
            scale = effect->size + rand() % (effect->size >> 1);
            goal.vx = effect->pos.vx + ((scale * direction.vx) >> 12);
            goal.vy = effect->pos.vy + rand() % effect->growth - (effect->growth >> 1);
            goal.vz = effect->pos.vz + ((scale * direction.vz) >> 12);
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawRing)];
            child->pos = g_MagicCasterPos;
            child->pos.pad = (rand() % 2) << 11;
            child->velocityX = (goal.vx - g_MagicCasterPos.vx) / RING_FLIGHT_FRAMES * 2;
            child->velocityY = (goal.vy - g_MagicCasterPos.vy) / RING_FLIGHT_FRAMES;
            child->velocityZ = (goal.vz - g_MagicCasterPos.vz) / RING_FLIGHT_FRAMES * 2;
            child->delay = rand() % 7 + i;
            child->angle = rand() % 0x1000;
            child->spin = rand() % 320 + 0x100;
            child->size = 0x1A00;
            scale = rand() % 1280 + 0xD00;
            child->size = ((child->size * scale) >> 12) / 20;
            child->growth = child->size * 6;
            child->waited = 0;
            child->index = g_MagicRingCount;
            g_MagicRingTilts[g_MagicRingCount].vx = rand() % 0x1000;
            g_MagicRingTilts[g_MagicRingCount].vz = rand() % 0x1000;
            g_MagicRingCount++;
        }
        BattleAkaoCommand(AKAO_PLAY_SOUND, BattlePositionToStereoPan(&g_MagicCasterPos), 0x14D);
    }
    level = 0;
    if (effect->frame < STAGE_DARKEN_FRAME) {
        g_BattleStageFarColor.r = g_BattleStageFarColor.g = g_BattleStageFarColor.b = 0;
    } else if (effect->frame < STAGE_DARKEN_FRAME + STAGE_FADE_FRAMES) {
        level = (effect->frame - STAGE_DARKEN_FRAME) * STAGE_LEVEL_STEP;
    } else if (effect->frame < STAGE_BRIGHTEN_FRAME) {
        level = STAGE_LEVEL_STEP * STAGE_FADE_FRAMES;
    } else {
        level = STAGE_LEVEL_STEP * STAGE_FADE_FRAMES - (effect->frame - STAGE_BRIGHTEN_FRAME) * STAGE_LEVEL_STEP;
    }
    if (effect->frame == HIT_FRAME) {
        for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
            if ((1 << i) & g_MagicTargets) {
                BattleQueueTargetImpact(i);
            }
        }
    }
    if (effect->frame >= STAGE_BRIGHTEN_FRAME + STAGE_FADE_FRAMES) {
        level = 0;
        effect->startFrame = EFFECT_DONE;
    }
    SET_STAGE_FADE(level);
    effect->frame++;
}

void MagicBeginAttack(void) {
    MagicRingEffect* slots;
    MagicRingEffect* effect;

    g_BattleEffectSlots[g_BattleEffectCursor].startFrame = EFFECT_DONE;
    BattleGetPartPosition(g_MagicCaster, g_BattleModels[g_MagicCaster].boneIndices[0], &g_MagicCasterPos);
    slots = g_BattleEffectSlots;
    effect = &slots[BattleEffectRegister(MagicUpdateAttack)];
    BattleEntityGetCenter(g_MagicTargets, &effect->pos);
    effect->pos.vy = -0x380;
    effect->size = 0x700;
    effect->growth = 0x1C0;
}

void MagicStart(s32 targets, s32 caster) {
    g_MagicPageTask = (s32*)&g_BattleEffectSlots[BattleEffectRegister(MagicSelectPage)];
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    BattleEffectRegister(MagicBeginAttack);
    g_MagicTargets = targets;
    g_MagicCaster = caster;
    g_MagicRingCount = 0;
    g_MagicSoundPlayed = false;
}
