//! PSYQ=3.3 CC1=2.6.3

#include "common.h"
#include "magic/magic.h"
#include "magic/magic_private.h"
#include "battle/battle.h"

// Healing Wind (癒しの風 / Iyashi): ribbons swirl in to the feet of the caster,
// whose hands glow, and sparkles circle every target.

// Frames of IyashiAnimationUpdate
#define RIBBON_START 26 // the glow starts too
#define RIBBON_SPAWN_FRAMES 80
#define SPARKLE_START 67

#define GLOW_FADE_FRAMES 10
#define GLOW_HOLD_FRAMES 30
#define GLOW_SCALE 0x800

#define SPARKLE_SPAWN_FRAMES 30
#define SHINE_LIFETIME 4

#define TRAIL_LENGTH 8
#define RIBBON_COUNT 100
#define RIBBON_LIFETIME 20
#define RIBBON_WIDTH_STEP 30

// The two bones the glow stays between.
#define HAND_BONE1 12
#define HAND_BONE2 17

typedef struct {
    s16 StartFrame;
    s16 AnimationFrame;
    s16 TargetIndex;
    char pad0[2];
    SVECTOR Pos;
    u16 Angle;
    u16 AngleStep;
    SpriteAnim* Frames;
    s16 Scale;
    char pad1[6];
} IyashiData;

typedef struct {
    s16 used;
    s16 head; // next entry of trail to write
    u16 angle;
    u16 angleStep;
    s16 frame;
    char pad0[2];
    SVECTOR offset; // from the caster, before turning
    char pad1[8];
    SVECTOR trail[TRAIL_LENGTH];
} IyashiRibbon;

extern IyashiData g_BattleEffectSlots[];

u_long iyashi_texture[] = {
#include "magic_iyashi/iyashi_texture.inc"
};
u_long iyashi_sparkle1_frames[44] = {
    8227, 7, 0x10000, 256, 0xFFE0FFE0, 0, 0x7808002C, 0x400040, 0x10000, 256, 0xFFE0FFE0, 64, 0x7808002C, 0x400040,
    0x10000, 256, 0xFFE0FFE0, 0x400000, 0x7808002C, 0x400040, 0x10000, 256, 0xFFE0FFE0, 0x400040, 0x7808002C,
    0x400040, 0x10000, 256, 0xFFE0FFE0, 128, 0x7808002C, 0x400040, 0x10000, 256, 0xFFE0FFE0, 192, 0x7808002C,
    0x40003F, 0x10000, 256, 0xFFE0FFE0, 0x400080, 0x7808002C, 0x400040,
};
u_long iyashi_sparkle2_frames[55] = {
    8227, 8, 0x10000, 256, 0xFFF0FFF0, 0, 0x7808002D, 0x200020, 0x10000, 256, 0xFFF0FFF0, 32, 0x7808002D, 0x200020,
    0x20000, 256, 0xFFF0FFF0, 0x200000, 0x7808002D, 0x200020, 256, 0xFFF0FFF0, 64, 0x7808002D, 0x200020, 0x10000,
    256, 0xFFF0FFF0, 96, 0x7808002D, 0x200020, 0x10000, 256, 0xFFF0FFF0, 0x200000, 0x7808002D, 0x200020, 0x10000,
    256, 0xFFF0FFF0, 0x200020, 0x7808002D, 0x200020, 0x10000, 256, 0xFFF0FFF0, 0x200040, 0x7808002D, 0x200020,
    0x10000, 256, 0xFFF0FFF0, 0x200060, 0x7808002D, 0x200020,
};
s32 iyashi_glow_model[] = {
#include "magic_iyashi/iyashi_glow_model.inc"
};
SpriteRenderDesc iyashi_sparkle_desc = {iyashi_sparkle1_frames, {128, 128, 128, 46}, 0, 0};
SVECTOR iyashi_sparkle_rot = {0, 0, 0, 0};
BattleSpriteDesc iyashi_shine_desc = {-16, -32, 0, 160, 31, 31, 128, 128, 128, 46, 58, getClut(112, 488)};
SVECTOR iyashi_ribbon_rot;
s32 iyashi_caster;
BattleModel* iyashi_caster_model; // set, but nothing reads it
SVECTOR* iyashi_caster_pos;
s32 iyashi_target_mask;
IyashiRibbon iyashi_ribbons[RIBBON_COUNT];

static void IyashiRenderGlow(void) {
    MATRIX matrix;
    SVECTOR offset = {0, 0, -150, 0};
    VECTOR hand1;
    VECTOR hand2;
    s32 flag;
    IyashiData* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 frame;
    s32 scale;

    BattleComputeRelativeMatrix(&g_BattleWorldView.m, &g_BattleModels[iyashi_caster].boneTransforms[HAND_BONE1].m,
                                &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    RotTrans(&offset, &hand1, &flag);
    BattleComputeRelativeMatrix(&g_BattleWorldView.m, &g_BattleModels[iyashi_caster].boneTransforms[HAND_BONE2].m,
                                &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    RotTrans(&offset, &hand2, &flag);
    effect->Pos.vx = (hand1.vx + hand2.vx) / 2;
    effect->Pos.vy = (hand1.vy + hand2.vy) / 2;
    effect->Pos.vz = (hand1.vz + hand2.vz) / 2;
    frame = effect->AnimationFrame;
    if (frame < GLOW_FADE_FRAMES) {
        scale = frame * GLOW_SCALE / GLOW_FADE_FRAMES;
    } else {
        frame -= GLOW_FADE_FRAMES;
        if (frame < GLOW_HOLD_FRAMES) {
            scale = GLOW_SCALE;
        } else {
            frame -= GLOW_HOLD_FRAMES;
            if (frame < GLOW_FADE_FRAMES) {
                scale = -(frame * GLOW_SCALE) / GLOW_FADE_FRAMES + GLOW_SCALE;
            } else {
                effect->StartFrame = EFFECT_DONE;
                return;
            }
        }
    }
    BattleSetBillboardMatrix(&effect->Pos, (s16)scale, 0);
    g_BattlePrim =
        BattleModelAddPrims(iyashi_glow_model, g_cDb->ot, 12, g_BattlePrim, MODEL_SEMI_TRANS, 0, 0, NULL, NULL);
    if (g_BattlePaused == 0) {
        effect->AnimationFrame++;
    }
}

// The last frame of iyashi_sparkle2_frames is never shown: the count is that of the
// shorter animation.
static void IyashiRenderSparkle(void) {
    IyashiData* effect = &g_BattleEffectSlots[g_BattleEffectCursor];

    iyashi_sparkle_desc.frames = effect->Frames;
    iyashi_sparkle_desc.frameIndex = effect->AnimationFrame;
    BattleSetBillboardMatrix(&effect->Pos, effect->Scale, 0);
    g_BattlePrim = BattleSpriteAnimAdd(&iyashi_sparkle_desc, g_cDb->ot, 12, g_BattlePrim);
    if (g_BattlePaused == 0) {
        if (++effect->AnimationFrame >= FRAME_COUNT(iyashi_sparkle1_frames)) {
            effect->StartFrame = EFFECT_DONE;
        }
    }
}

// Circles a target from above its head to the ground, leaving a sparkle every
// frame.
static void IyashiSpawnSparkles(void) {
    MATRIX matrix;
    SVECTOR pos;
    IyashiData* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    IyashiData* child;

    if (g_BattlePaused != 0) {
        return;
    }
    iyashi_sparkle_rot.vy = effect->Angle;
    RotMatrixYXZ(&iyashi_sparkle_rot, &matrix);
    ApplyMatrixSV(&matrix, &effect->Pos, &pos);
    pos.vx += g_BattleModels[effect->TargetIndex].rootTrans.vx;
    pos.vy += g_BattleModels[effect->TargetIndex].rootTrans.vy;
    pos.vz += g_BattleModels[effect->TargetIndex].rootTrans.vz;
    child = &g_BattleEffectSlots[BattleEffectRegister(IyashiRenderSparkle)];
    child->Pos = pos;
    if (effect->AnimationFrame & 1) {
        child->Frames = (SpriteAnim*)iyashi_sparkle1_frames;
    } else {
        child->Frames = (SpriteAnim*)iyashi_sparkle2_frames;
    }
    child->Scale = 0x1000;
    effect->Angle = (effect->Angle + effect->AngleStep) & 0xFFF;
    effect->Pos.vy += 33;
    if (++effect->AnimationFrame >= SPARKLE_SPAWN_FRAMES) {
        *BattleEventQueuePush(BATTLE_EVENT_TARGET_IMPACT) = effect->TargetIndex;
        effect->StartFrame = EFFECT_DONE;
    }
}

// Not used by the effect.
void IyashiRenderShine(void) {
    IyashiData* effect = &g_BattleEffectSlots[g_BattleEffectCursor];

    iyashi_shine_desc.u = effect->AnimationFrame * 32 + 128;
    BattleSetBillboardMatrix(&effect->Pos, 0x1000, -128);
    g_BattlePrim = BattleEffectSpriteAdd(&iyashi_shine_desc, g_cDb->ot, 12, g_BattlePrim);
    if (g_BattlePaused == 0) {
        if (++effect->AnimationFrame >= SHINE_LIFETIME) {
            effect->StartFrame = EFFECT_DONE;
        }
    }
}

// Quads through the last positions of the ribbon, narrower and brighter
// towards its head. It grows for 8 frames and shrinks for the last 8.
static void IyashiRenderRibbon(IyashiRibbon* ribbon) {
    SVECTOR v0, v1, v2, v3;
    long p;
    long flag;
    POLY_G4* prim;
    s32 width;
    s32 color;
    s32 pos;
    s32 length;
    s32 i;
    s32 otz;

    color = 0x3A000000; // POLY_G4, semi-transparent
    if (ribbon->frame <= TRAIL_LENGTH) {
        length = ribbon->frame;
    } else if (ribbon->frame <= RIBBON_LIFETIME - TRAIL_LENGTH) {
        length = TRAIL_LENGTH;
    } else if (ribbon->frame <= RIBBON_LIFETIME) {
        length = RIBBON_LIFETIME - ribbon->frame;
    } else {
        return;
    }
    if (length < 2) {
        return;
    }
    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    width = length * RIBBON_WIDTH_STEP;
    pos = (ribbon->head - length) & (TRAIL_LENGTH - 1);
    for (i = 1; i < length; i++) {
        v0.vx = v1.vx = ribbon->trail[pos].vx;
        v0.vy = ribbon->trail[pos].vy - width;
        v1.vy = ribbon->trail[pos].vy + width;
        v0.vz = v1.vz = ribbon->trail[pos].vz;
        pos = (pos + 1) & (TRAIL_LENGTH - 1);
        v2.vx = v3.vx = ribbon->trail[pos].vx;
        width -= RIBBON_WIDTH_STEP;
        v2.vy = ribbon->trail[pos].vy - width;
        v3.vy = ribbon->trail[pos].vy + width;
        v2.vz = v3.vz = ribbon->trail[pos].vz;
        prim = g_BattlePrim;
        otz = RotAverage4(&v0, &v1, &v2, &v3, (long*)&prim->x0, (long*)&prim->x1, (long*)&prim->x2, (long*)&prim->x3,
                          &p, &flag);
        if (otz > 0) {
            *(s32*)&prim->r0 = *(s32*)&prim->r1 = color;
            color += 0x101010;
            prim->tag = 0x08000000;
            *(s32*)&prim->r2 = *(s32*)&prim->r3 = color;
            AddPrim(&g_cDb->ot[otz >> 2], prim);
            g_BattlePrim = prim + 1;
        }
    }
}

static void IyashiUpdateRibbon(IyashiRibbon* ribbon) {
    MATRIX matrix;
    s32 unused[2];

    if (g_BattlePaused == 0) {
        iyashi_ribbon_rot.vy = ribbon->angle;
        RotMatrixYXZ(&iyashi_ribbon_rot, &matrix);
        ApplyMatrixSV(&matrix, &ribbon->offset, &ribbon->trail[ribbon->head]);
        ribbon->trail[ribbon->head].vx += iyashi_caster_pos->vx;
        ribbon->trail[ribbon->head].vy += iyashi_caster_pos->vy;
        ribbon->trail[ribbon->head].vz += iyashi_caster_pos->vz;
        ribbon->head = (ribbon->head + 1) & (TRAIL_LENGTH - 1);
        ribbon->angle = (ribbon->angle + ribbon->angleStep) & 0xFFF;
        ribbon->offset.vx -= ribbon->offset.vx >> 2;
        ribbon->offset.vy -= ribbon->offset.vy >> 3;
        if (++ribbon->frame >= RIBBON_LIFETIME) {
            ribbon->used = 0;
            return;
        }
    }
    IyashiRenderRibbon(ribbon);
}

static void IyashiUpdateRibbons(void) {
    s32 count = 0;
    s32 i;
    IyashiData* effect = &g_BattleEffectSlots[g_BattleEffectCursor];

    for (i = 0; i < RIBBON_COUNT; i++) {
        if (iyashi_ribbons[i].used) {
            IyashiUpdateRibbon(&iyashi_ribbons[i]);
            count++;
        }
    }
    if (count == 0) {
        effect->StartFrame = EFFECT_DONE;
    }
}

static IyashiRibbon* IyashiAllocRibbon(void) {
    s32 i;

    for (i = 0; i < RIBBON_COUNT; i++) {
        if (iyashi_ribbons[i].used == 0) {
            iyashi_ribbons[i].used = 1;
            return &iyashi_ribbons[i];
        }
    }
    return NULL;
}

static void IyashiAnimationUpdate(void) {
    s32 unused1[8];
    SVECTOR unusedOffset = {0, 0, -200, 0};
    s32 unused2[8];
    IyashiData* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    IyashiData* child;
    IyashiRibbon* ribbon;
    s32 frame;
    s32 i;
    s32 radius;
    s32 height;

    if (g_BattlePaused == 0) {
        frame = effect->AnimationFrame;
        if (frame == 15) {
            BattlePlaySoundCentered(SFX_022);
        }
        if (frame == RIBBON_START) {
            BattleEffectRegister(IyashiRenderGlow);
            BattleEffectRegister(IyashiUpdateRibbons);
        }
        if (frame == SPARKLE_START) {
            for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
                if ((iyashi_target_mask >> i) & 1) {
                    child = &g_BattleEffectSlots[BattleEffectRegister(IyashiSpawnSparkles)];
                    child->TargetIndex = i;
                    child->Pos.vx = g_BattleModels[i].collisionRadius;
                    child->Pos.vy = -1000;
                    child->Pos.vz = 0;
                    child->Angle = rand() & 0xFFF;
                    child->AngleStep = 0x200;
                }
            }
        }
        if (frame >= RIBBON_START) {
            frame -= RIBBON_START;
            if (frame < RIBBON_SPAWN_FRAMES && (frame & 3) == 0) {
                ribbon = IyashiAllocRibbon();
                if (ribbon != NULL) {
                    radius = frame * 25 + 1000;
                    height = frame * 6 + 500;
                    ribbon->offset.vx = rand() % radius + radius;
                    ribbon->offset.vy = -(rand() % height) - height;
                    ribbon->offset.vz = 0;
                    ribbon->angle = rand() & 0xFFF;
                    ribbon->angleStep = (rand() & 0x3F) + 0x80;
                    ribbon->head = 0;
                    ribbon->frame = 0;
                }
            }
        }
        if (effect->AnimationFrame == RIBBON_START + RIBBON_SPAWN_FRAMES) {
            effect->StartFrame = EFFECT_DONE;
        }
        effect->AnimationFrame++;
    }
}

void MAGIC_Iyashi(s32 targetMask, s32 caster) {
    s32 i;

    BattleSetLoadTimToVram(iyashi_texture, 0, 0, 0);
    BattleEffectRegister(IyashiAnimationUpdate);
    iyashi_target_mask = targetMask;
    iyashi_caster = caster;
    iyashi_caster_model = &g_BattleModels[caster];
    // stageMatrix, rootRot and rootTrans have the layout of a BattleModelSub (cc1 needs the cast for codegen)
    iyashi_caster_pos = &((BattleModelSub*)&g_BattleModels[caster].stageMatrix)->trans;
    for (i = 0; i < RIBBON_COUNT; i++) {
        iyashi_ribbons[i].used = 0;
    }
}
