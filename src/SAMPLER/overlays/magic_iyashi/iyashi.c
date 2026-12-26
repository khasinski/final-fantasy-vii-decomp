//! PSYQ=3.3 CC1=2.6.3

#include "common.h"
#include "magic/magic.h"
#include "magic/magic_private.h"
#include "battle/battle.h"

// Healing Wind (癒しの風 / Iyashi): ribbons swirl in to the feet of the caster,
// whose hands glow, and sparkles circle every target.

// Frames of MagicUpdateHeal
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
    s16 startFrame;
    s16 frame;
    s16 target;
    char pad0[2];
    SVECTOR pos;
    u16 angle;
    u16 angleStep;
    SpriteAnim* frames;
    s16 scale;
    char pad1[6];
} MagicHealEffect;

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
} MagicRibbon;

extern MagicHealEffect g_BattleEffectSlots[];

u_long g_MagicTexture[] = {
#include "magic_iyashi/g_MagicTexture.inc"
};
u_long g_MagicSparkleFrames1[44] = {
    8227, 7, 0x10000, 256, 0xFFE0FFE0, 0, 0x7808002C, 0x400040, 0x10000, 256, 0xFFE0FFE0, 64, 0x7808002C, 0x400040,
    0x10000, 256, 0xFFE0FFE0, 0x400000, 0x7808002C, 0x400040, 0x10000, 256, 0xFFE0FFE0, 0x400040, 0x7808002C,
    0x400040, 0x10000, 256, 0xFFE0FFE0, 128, 0x7808002C, 0x400040, 0x10000, 256, 0xFFE0FFE0, 192, 0x7808002C,
    0x40003F, 0x10000, 256, 0xFFE0FFE0, 0x400080, 0x7808002C, 0x400040,
};
u_long g_MagicSparkleFrames2[55] = {
    8227, 8, 0x10000, 256, 0xFFF0FFF0, 0, 0x7808002D, 0x200020, 0x10000, 256, 0xFFF0FFF0, 32, 0x7808002D, 0x200020,
    0x20000, 256, 0xFFF0FFF0, 0x200000, 0x7808002D, 0x200020, 256, 0xFFF0FFF0, 64, 0x7808002D, 0x200020, 0x10000,
    256, 0xFFF0FFF0, 96, 0x7808002D, 0x200020, 0x10000, 256, 0xFFF0FFF0, 0x200000, 0x7808002D, 0x200020, 0x10000,
    256, 0xFFF0FFF0, 0x200020, 0x7808002D, 0x200020, 0x10000, 256, 0xFFF0FFF0, 0x200040, 0x7808002D, 0x200020,
    0x10000, 256, 0xFFF0FFF0, 0x200060, 0x7808002D, 0x200020,
};
s32 g_IyashiGlowModel[] = {
#include "magic_iyashi/g_IyashiGlowModel.inc"
};
SpriteRenderDesc g_MagicSparkle = {g_MagicSparkleFrames1, {128, 128, 128, 46}, 0, 0};
SVECTOR g_MagicSparkleRotation = {0, 0, 0, 0};
BattleSpriteDesc g_MagicShine = {-16, -32, 0, 160, 31, 31, 128, 128, 128, 46, 58, getClut(112, 488)};
SVECTOR g_MagicRibbonRotation;
s32 g_MagicCaster;
BattleModel* g_MagicCasterModel; // set, but nothing reads it
SVECTOR* g_MagicCasterPos;
s32 g_MagicTargets;
MagicRibbon g_MagicRibbons[RIBBON_COUNT];

static void MagicDrawGlow(void) {
    MATRIX matrix;
    SVECTOR offset = {0, 0, -150, 0};
    VECTOR hand1;
    VECTOR hand2;
    s32 flag;
    MagicHealEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 frame;
    s32 scale;

    BattleComputeRelativeMatrix(&g_BattleWorldView.m, &g_BattleModels[g_MagicCaster].bones[HAND_BONE1].m,
                                &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    RotTrans(&offset, &hand1, &flag);
    BattleComputeRelativeMatrix(&g_BattleWorldView.m, &g_BattleModels[g_MagicCaster].bones[HAND_BONE2].m,
                                &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    RotTrans(&offset, &hand2, &flag);
    effect->pos.vx = (hand1.vx + hand2.vx) / 2;
    effect->pos.vy = (hand1.vy + hand2.vy) / 2;
    effect->pos.vz = (hand1.vz + hand2.vz) / 2;
    frame = effect->frame;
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
                effect->startFrame = EFFECT_DONE;
                return;
            }
        }
    }
    BattleSetBillboardMatrix(&effect->pos, (s16)scale, 0);
    g_BattlePrim =
        BattleSceneModelAddPrims(g_IyashiGlowModel, g_CurrentDb->ot, 12, g_BattlePrim, MODEL_SEMI_TRANS, 0, 0, NULL, NULL);
    if (g_BattlePaused == 0) {
        effect->frame++;
    }
}

// The last frame of g_MagicSparkleFrames2 is never shown: the count is that of the
// shorter animation.
static void MagicDrawSparkle(void) {
    MagicHealEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];

    g_MagicSparkle.frames = effect->frames;
    g_MagicSparkle.frameIndex = effect->frame;
    BattleSetBillboardMatrix(&effect->pos, effect->scale, 0);
    g_BattlePrim = BattleSpriteAnimAdd(&g_MagicSparkle, g_CurrentDb->ot, 12, g_BattlePrim);
    if (g_BattlePaused == 0) {
        if (++effect->frame >= FRAME_COUNT(g_MagicSparkleFrames1)) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// Circles a target from above its head to the ground, leaving a sparkle every
// frame.
static void MagicSpawnSparkles(void) {
    MATRIX matrix;
    SVECTOR pos;
    MagicHealEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    MagicHealEffect* child;

    if (g_BattlePaused != 0) {
        return;
    }
    g_MagicSparkleRotation.vy = effect->angle;
    RotMatrixYXZ(&g_MagicSparkleRotation, &matrix);
    ApplyMatrixSV(&matrix, &effect->pos, &pos);
    pos.vx += g_BattleModels[effect->target].rootTrans.vx;
    pos.vy += g_BattleModels[effect->target].rootTrans.vy;
    pos.vz += g_BattleModels[effect->target].rootTrans.vz;
    child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSparkle)];
    child->pos = pos;
    if (effect->frame & 1) {
        child->frames = (SpriteAnim*)g_MagicSparkleFrames1;
    } else {
        child->frames = (SpriteAnim*)g_MagicSparkleFrames2;
    }
    child->scale = 0x1000;
    effect->angle = (effect->angle + effect->angleStep) & 0xFFF;
    effect->pos.vy += 33;
    if (++effect->frame >= SPARKLE_SPAWN_FRAMES) {
        *BattleEventQueuePush(BATTLE_EVENT_TARGET_IMPACT) = effect->target;
        effect->startFrame = EFFECT_DONE;
    }
}

// Not used by the effect.
void MagicDrawShine(void) {
    MagicHealEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];

    g_MagicShine.u = effect->frame * 32 + 128;
    BattleSetBillboardMatrix(&effect->pos, 0x1000, -128);
    g_BattlePrim = BattleEffectSpriteAdd(&g_MagicShine, g_CurrentDb->ot, 12, g_BattlePrim);
    if (g_BattlePaused == 0) {
        if (++effect->frame >= SHINE_LIFETIME) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// Quads through the last positions of the ribbon, narrower and brighter
// towards its head. It grows for 8 frames and shrinks for the last 8.
static void MagicDrawRibbon(MagicRibbon* ribbon) {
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
            AddPrim(&g_CurrentDb->ot[otz >> 2], prim);
            g_BattlePrim = prim + 1;
        }
    }
}

static void MagicUpdateRibbon(MagicRibbon* ribbon) {
    MATRIX matrix;
    s32 unused[2];

    if (g_BattlePaused == 0) {
        g_MagicRibbonRotation.vy = ribbon->angle;
        RotMatrixYXZ(&g_MagicRibbonRotation, &matrix);
        ApplyMatrixSV(&matrix, &ribbon->offset, &ribbon->trail[ribbon->head]);
        ribbon->trail[ribbon->head].vx += g_MagicCasterPos->vx;
        ribbon->trail[ribbon->head].vy += g_MagicCasterPos->vy;
        ribbon->trail[ribbon->head].vz += g_MagicCasterPos->vz;
        ribbon->head = (ribbon->head + 1) & (TRAIL_LENGTH - 1);
        ribbon->angle = (ribbon->angle + ribbon->angleStep) & 0xFFF;
        ribbon->offset.vx -= ribbon->offset.vx >> 2;
        ribbon->offset.vy -= ribbon->offset.vy >> 3;
        if (++ribbon->frame >= RIBBON_LIFETIME) {
            ribbon->used = 0;
            return;
        }
    }
    MagicDrawRibbon(ribbon);
}

static void MagicUpdateRibbons(void) {
    s32 count = 0;
    s32 i;
    MagicHealEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];

    for (i = 0; i < RIBBON_COUNT; i++) {
        if (g_MagicRibbons[i].used) {
            MagicUpdateRibbon(&g_MagicRibbons[i]);
            count++;
        }
    }
    if (count == 0) {
        effect->startFrame = EFFECT_DONE;
    }
}

static MagicRibbon* MagicAddRibbon(void) {
    s32 i;

    for (i = 0; i < RIBBON_COUNT; i++) {
        if (g_MagicRibbons[i].used == 0) {
            g_MagicRibbons[i].used = 1;
            return &g_MagicRibbons[i];
        }
    }
    return NULL;
}

static void MagicUpdateHeal(void) {
    s32 unused1[8];
    SVECTOR unusedOffset = {0, 0, -200, 0};
    s32 unused2[8];
    MagicHealEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    MagicHealEffect* child;
    MagicRibbon* ribbon;
    s32 frame;
    s32 i;
    s32 radius;
    s32 height;

    if (g_BattlePaused == 0) {
        frame = effect->frame;
        if (frame == 15) {
            BattlePlaySoundCentered(SFX_022);
        }
        if (frame == RIBBON_START) {
            BattleEffectRegister(MagicDrawGlow);
            BattleEffectRegister(MagicUpdateRibbons);
        }
        if (frame == SPARKLE_START) {
            for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
                if ((g_MagicTargets >> i) & 1) {
                    child = &g_BattleEffectSlots[BattleEffectRegister(MagicSpawnSparkles)];
                    child->target = i;
                    child->pos.vx = g_BattleModels[i].collisionRadius;
                    child->pos.vy = -1000;
                    child->pos.vz = 0;
                    child->angle = rand() & 0xFFF;
                    child->angleStep = 0x200;
                }
            }
        }
        if (frame >= RIBBON_START) {
            frame -= RIBBON_START;
            if (frame < RIBBON_SPAWN_FRAMES && (frame & 3) == 0) {
                ribbon = MagicAddRibbon();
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
        if (effect->frame == RIBBON_START + RIBBON_SPAWN_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
        effect->frame++;
    }
}

void MAGIC_Iyashi(s32 targetMask, s32 caster) {
    s32 i;

    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    BattleEffectRegister(MagicUpdateHeal);
    g_MagicTargets = targetMask;
    g_MagicCaster = caster;
    g_MagicCasterModel = &g_BattleModels[caster];
    // rootMatrix, rootRot and rootTrans have the layout of a BattleModelSub (cc1 needs the cast for codegen)
    g_MagicCasterPos = &((BattleModelSub*)&g_BattleModels[caster].rootMatrix)->trans;
    for (i = 0; i < RIBBON_COUNT; i++) {
        g_MagicRibbons[i].used = 0;
    }
}
