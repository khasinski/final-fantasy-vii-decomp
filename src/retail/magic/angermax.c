//! PSYQ=3.3 CC1=2.6.3
#include "angermax.h"
#include "effect_data.h"
#include "weapon_model.h"
#include "effect_prims.h"

#define SPARK_FRAMES 5
#define SPARKS 15
#define SWING_SOUND_FRAME 8
#define NO_TARGET 0xFF // ends g_BattleTargetSlots

extern ModelRenderDesc g_MagicHit;
extern SpriteRenderDesc g_MagicFlash;
extern SpriteAnim g_MagicFlashFrames;

// Scratchpad work area of a projection
typedef struct {
    s32 otz;
    s32 p;
    s32 flag;
} MagicProjectWork;

extern MagicProjectWork* g_MagicProjectWork;

// A single frame of light on the target.
void MagicDrawHit(void) {
    MagicSlashEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, 0x800, effect->depthBias);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicHit, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicDrawFlash(void) {
    MagicSlashEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, 0x2000, effect->depthBias);
    g_MagicFlash.frameIndex = effect->frame;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicFlash, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame >= (u8)g_MagicFlashFrames.frameCount) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// One glowing pixel: it fades within five frames while it slows down and drops.
void MagicDrawSpark(void) {
    TILE* tile = g_MagicPrimBuffer;
    MagicSlashEffect* effect = CURRENT_EFFECT;

    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    g_MagicProjectWork->otz =
        RotTransPers(&effect->pos, (u_long*)&tile->x0, &g_MagicProjectWork->p, &g_MagicProjectWork->flag);
    if (!(g_MagicProjectWork->flag & GTE_CLIP_FLAGS)) {
        tile->tag = PRIM_LENGTH(3);
        SetFarColor(0, 0, 0);
        DpqColor(&effect->color, (effect->frame << 12) / SPARK_FRAMES, (CVECTOR*)&tile->r0);
        *(u32*)&tile->w = 0x20002; // two by two pixels
        AddPrim(&g_cDb->ot[g_MagicProjectWork->otz >> 2], tile);
        g_MagicPrimBuffer = tile + 1;
    }
    if (!g_BattlePaused) {
        if (++effect->frame >= SPARK_FRAMES) {
            effect->startFrame = EFFECT_DONE;
            return;
        }
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        effect->velocity.vx = effect->velocity.vx * 7 >> 3;
        effect->velocity.vy = (effect->velocity.vy * 7 >> 3) + 10;
        effect->velocity.vz = effect->velocity.vz * 7 >> 3;
    }
}

// A flash somewhere on the target, and sparks that fly the way the caster is facing.
void MagicSpawnHit(s32 target) {
    MagicSlashEffect* effect;
    s32 radius;
    s32 half;
    s32 offset;
    s32 i;

    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &g_MagicHitWork->pos);
    radius = g_BattleModels[target].collisionRadius;
    offset = rand();
    half = radius / 2;
    g_MagicHitWork->pos.vx += offset % (half * 2) - half;
    g_MagicHitWork->pos.vy += rand() % (half * 2) - half;
    g_MagicHitWork->pos.vz += rand() % (half * 2) - half;
    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawHit)];
    effect->pos = g_MagicHitWork->pos;
    effect->depthBias = -radius;
    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawFlash)];
    effect->pos = g_MagicHitWork->pos;
    effect->depthBias = -radius;
    for (i = 0; i < SPARKS; i++) {
        effect = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSpark)];
        effect->pos = g_MagicHitWork->pos;
        effect->color.r = 255;
        effect->color.g = rand();
        effect->color.b = 0;
        effect->color.cd = PRIM_TILE | PRIM_TRANS;
        g_MagicHitWork->vector.vx = rand() & 0xFFF;
        g_MagicHitWork->vector.vy = g_BattleModels[g_MagicCaster].rootRot.vy - 0x400;
        g_MagicHitWork->vector.vz = rand() % 256 + 0x300;
        RotMatrixYXZ(&g_MagicHitWork->vector, &g_MagicHitWork->matrix);
        g_MagicHitWork->vector.vx = rand() % 200 + 300;
        g_MagicHitWork->vector.vy = 0;
        g_MagicHitWork->vector.vz = 0;
        ApplyMatrixSV(&g_MagicHitWork->matrix, &g_MagicHitWork->vector, &effect->velocity);
    }
}

// Scratchpad work area
typedef struct {
    SVECTOR pos;
    MATRIX matrix;
} MagicFloorWork;

extern SVECTOR g_MagicFloorCorner0;
extern SVECTOR g_MagicFloorCorner1;
extern SVECTOR g_MagicFloorCorner2;
extern SVECTOR g_MagicFloorCorner3;
extern MATRIX g_MagicFloorMatrix;
extern SVECTOR g_MagicFloorRotation;
extern SVECTOR g_MagicTipOffset;
extern MagicFloorWork* g_MagicFloorWork;
extern MATRIX g_MagicBladeMatrix;
extern MATRIX g_MagicBladeEndMatrix;
extern ModelRenderDesc g_MagicBlade;
extern ModelRenderDesc g_MagicBladeEnd;
extern MATRIX* g_MagicBladeWork;

// Nothing starts this. The light on the ground under the tip of the weapon, flickering;
// startFrame tells whether it is dim.
void MagicDrawGroundLight(void) {
    MagicSlashEffect* effect = CURRENT_EFFECT;
    MATRIX view;
    s32 p;
    s32 flag;
    POLY_FT4* prim;
    s32 otz;

    BattleComputeRelativeMatrix(&g_BattleWorldView.m, &g_BattleWeaponModels[g_MagicCaster].bones[0].m,
                                &g_MagicFloorWork->matrix);
    ApplyMatrixSV(&g_MagicFloorWork->matrix, &g_MagicTipOffset, &g_MagicFloorWork->pos);
    g_MagicFloorRotation.vy = rand() & 0x3FF;
    RotMatrixYXZ(&g_MagicFloorRotation, &g_MagicFloorMatrix);
    g_MagicFloorMatrix.t[0] = g_MagicFloorWork->pos.vx + g_MagicFloorWork->matrix.t[0];
    g_MagicFloorMatrix.t[2] = g_MagicFloorWork->pos.vz + g_MagicFloorWork->matrix.t[2];
    CompMatrix(&g_BattleWorldView.m, &g_MagicFloorMatrix, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    prim = g_BattlePrim;
    otz = RotAverage4(&g_MagicFloorCorner0, &g_MagicFloorCorner1, &g_MagicFloorCorner2,
        &g_MagicFloorCorner3, (s32*)&prim->x0, (s32*)&prim->x1, (s32*)&prim->x2, (s32*)&prim->x3, &p, &flag);
    if (otz > 0) {
        prim->tag = PRIM_LENGTH(9);
        if (effect->startFrame == 0) {
            *(u32*)&prim->r0 = FT4_GREY_TRANS;
        } else {
            *(u32*)&prim->r0 = FT4_CODE_TRANS | 0x202020;
        }
        prim->clut = getClut(112, 483);
        prim->tpage = TPAGE(0, 1, 640, 256);
        *(s16*)&prim->u0 = 0xC000; // (0, 192)
        *(s16*)&prim->u1 = 0xC03F;
        *(s16*)&prim->u2 = 0xFF00;
        *(s16*)&prim->u3 = 0xFF3F;
        AddPrim(&g_cDb->ot[otz >> 2], prim);
        g_BattlePrim = prim + 1;
    }
    effect->startFrame = EFFECT_DONE;
}

// The glow of the weapon and of its tip, for the frame of a hit.
void MagicDrawBlade(void) {
    MagicSlashEffect* effect = CURRENT_EFFECT;

    CompMatrix(&g_BattleWeaponModels[g_MagicCaster].bones[0].m, &g_MagicBladeMatrix, g_MagicBladeWork);
    SetRotMatrix(g_MagicBladeWork);
    SetTransMatrix(g_MagicBladeWork);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicBlade, g_cDb->ot, 12, g_MagicPrimBuffer);
    CompMatrix(&g_BattleWeaponModels[g_MagicCaster].bones[0].m, &g_MagicBladeEndMatrix, g_MagicBladeWork);
    SetRotMatrix(g_MagicBladeWork);
    SetTransMatrix(g_MagicBladeWork);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicBladeEnd, g_cDb->ot, 12, g_MagicPrimBuffer);
    effect->startFrame = EFFECT_DONE;
}

extern s32 g_MagicTarget;
extern s16 g_MagicHitFrames[];
extern u8 g_BattleTargetSlots[];

// Walks through the frames of the hits until there is no target left.
void MagicUpdateHits(void) {
    MagicSlashEffect* effect = CURRENT_EFFECT;
    BattleEvent* event;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == SWING_SOUND_FRAME) {
        BattleAkaoCommand(AKAO_PLAY_SLOT2, BattlePositionToStereoPan(&g_BattleModels[g_MagicCaster].rootTrans), 0x111);
    }
    if (effect->frame == g_MagicHitFrames[effect->startFrame]) {
        g_MagicTarget = g_BattleTargetSlots[effect->startFrame];
        if (g_MagicTarget != NO_TARGET) {
            BattleEffectRegister(MagicDrawBlade);
            MagicSpawnHit(g_MagicTarget);
            event = BattleEventQueuePush(BATTLE_EVENT_TARGET_SEQUENCE);
            event->target = g_MagicTarget;
            event->u.hit = effect->startFrame++;
            BattleAkaoCommand(AKAO_PLAY_SLOT1, BattlePositionToStereoPan(&g_BattleModels[g_MagicTarget].rootTrans),
                              0xF);
        } else {
            BattleAkaoCommand(AKAO_PLAY_SLOT2, AKAO_PAN_CENTER, 0);
            effect->startFrame = EFFECT_DONE;
        }
    }
    effect->frame++;
}
