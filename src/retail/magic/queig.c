//! PSYQ=3.3 CC1=2.6.3
#include "queig.h"
#include "effect_data.h"
#include "effect_prims.h"

extern s32* g_MagicRingModels[4];
extern s16 g_MagicRingFramesAll[12];
extern s16 g_MagicRingAnglesAll[12];
extern s16 g_MagicRingSizesAll[12];
extern s16 g_MagicFlashFrames[7];
extern s16 g_MagicFlashX[7];
extern s16 g_MagicFlashZ[7];
extern s16 g_MagicRingFrames[8];
extern s16 g_MagicRingAngles[8];
extern s16 g_MagicRingSizes[8];
extern MagicBreakEffect* g_MagicPageTask;
extern u_long g_MagicTexture[];

void MagicSelectPage(void);

// A flash on the ground.
void MagicDrawFlash(void) {
    SVECTOR rotation;
    MATRIX matrix;
    VECTOR unused; // the original reserves this space
    SVECTOR corners[4];
    s32 p;
    s32 flag;
    MagicBreakEffect* effect = CURRENT_EFFECT;
    POLY_FT4* poly;
    s32 otz;

    rotation.vx = 0;
    rotation.vy = 0;
    rotation.vz = 0;
    RotMatrix(&rotation, &matrix);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    corners[0].vx = -0xA00;
    corners[0].vy = 0;
    corners[0].vz = 0xA00;
    corners[1].vx = 0xA00;
    corners[1].vy = 0;
    corners[1].vz = 0xA00;
    corners[2].vx = -0xA00;
    corners[2].vy = 0;
    corners[2].vz = -0xA00;
    corners[3].vx = 0xA00;
    corners[3].vy = 0;
    corners[3].vz = -0xA00;
    poly = g_MagicPrimBuffer;
    otz = RotAverage4(&corners[0], &corners[1], &corners[2], &corners[3], (s32*)&poly->x0, (s32*)&poly->x1,
                      (s32*)&poly->x2, (s32*)&poly->x3, &p, &flag);
    setPolyFT4(poly);
    PRIM_WORD(poly->r0) = FT4_GREY_TRANS;
    poly->tpage = TPAGE(0, 1, 832, 0);
    poly->clut = getClut(128, 490);
    PRIM_HALF(poly->u0) = 0x8000;
    PRIM_HALF(poly->u1) = 0x8080;
    PRIM_HALF(poly->u2) = 0xFF00;
    PRIM_HALF(poly->u3) = 0xFF80;
    addPrim(&g_cDb->ot[otz >> 2], poly);
    g_MagicPrimBuffer = ++poly;
    effect->startFrame = EFFECT_DONE;
}

// A ring on the ground; it opens, turns and closes again.
void MagicDrawRing(void) {
    SVECTOR rotation;
    SVECTOR unused; // the original reserves this space
    MATRIX matrix;
    VECTOR scale;
    MagicBreakEffect* effect = CURRENT_EFFECT;
    s32 width;

    rotation.vx = 0;
    rotation.vy = effect->angle + effect->turn;
    rotation.vz = 0;
    RotMatrix(&rotation, &matrix);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    if (effect->frame < 7) {
        width = effect->radius - effect->rise * (7 - effect->frame);
    } else if (effect->frame < 9) {
        width = effect->radius;
    } else {
        width = effect->radius - effect->rise * (effect->frame - 9);
    }
    scale.vx = width;
    scale.vy = 0x1000;
    scale.vz = effect->radius;
    ScaleMatrix(&matrix, &scale);
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    SCRATCH_MODEL->model = g_MagicRingModels[effect->growth];
    SCRATCH_MODEL->flags = MODEL_SEMI_TRANS;
    SCRATCH_MODEL->uvOffset = 0;
    SCRATCH_MODEL->color = 0x80;
    SCRATCH_MODEL->tpage = 0x20;
    SCRATCH_MODEL->clut = 0;
    g_MagicPrimBuffer = BattleModelAddPrims(SCRATCH_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 16) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->angle -= 0x40;
        effect->frame++;
    }
}

void MagicUpdateBreakAll(void) {
    MagicBreakEffect* effect;
    MagicBreakEffect* child;
    MagicBreakEffect* wave;

    if (!g_BattlePaused) {
        effect = CURRENT_EFFECT;
        switch (effect->step) {
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
        case 8:
        case 9:
        case 10:
        case 11:
            if (effect->frame >= g_MagicRingFramesAll[effect->step]) {
                child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawRing)];
                child->step = 0;
                child->pos = effect->pos;
                child->angle = 0;
                child->turn = g_MagicRingAnglesAll[effect->step];
                child->radius = (((effect->radius * g_MagicRingSizesAll[effect->step]) >> 12) << 12) / 2500;
                child->growth = effect->step & 3;
                child->rise = child->radius / 7;
                effect->step++;
            }
            break;
        default:
            effect->startFrame = EFFECT_DONE;
            break;
        }
        switch (effect->flash) {
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
            if (effect->frame >= g_MagicFlashFrames[effect->flash]) {
                child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawFlash)];
                child->pos.vx = effect->pos.vx + g_MagicFlashX[effect->flash];
                child->pos.vy = 0;
                child->pos.vz = effect->pos.vz + g_MagicFlashZ[effect->flash];
                effect->flash++;
            }
            break;
        }
        if (effect->frame == 12) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawRockAll)];
            child->pos = effect->pos;
            child->radius = 0;
            child->growth = effect->radius / 12;
            child->height = 0;
            child->rise = 0x400;
            MagicSetRockChange(g_MagicRockStart, g_MagicRockEnd, g_MagicRockChange);
            wave = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawWave)];
            wave->pos = effect->pos;
            wave->radius = child->growth;
            wave->growth = child->growth + (child->growth >> 1);
        }
        effect->frame++;
    }
}

void MagicUpdateBreak(void) {
    MagicBreakEffect* effect;
    MagicBreakEffect* child;

    if (!g_BattlePaused) {
        effect = CURRENT_EFFECT;
        switch (effect->step) {
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
            if (effect->frame >= g_MagicRingFrames[effect->step]) {
                child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawRing)];
                child->step = 0;
                child->pos = effect->pos;
                child->angle = 0;
                child->turn = g_MagicRingAngles[effect->step];
                child->radius = (((effect->radius * g_MagicRingSizes[effect->step]) >> 12) << 12) / 2500;
                child->growth = effect->step & 3;
                child->rise = child->radius / 7;
                effect->step++;
            }
            break;
        default:
            effect->startFrame = EFFECT_DONE;
            break;
        }
        if (effect->frame == 8) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawRock)];
            child->pos = effect->pos;
            child->radius = 0;
            child->growth = effect->radius / 12;
            child->height = 0;
            child->rise = 0x400;
            MagicSetRockChange(g_MagicRockStart, g_MagicRockEnd, g_MagicRockChange);
        }
        effect->frame++;
    }
}

void MagicStartBreak(void) {
    MagicBreakEffect* effect;
    RockWork* work;
    s32 count;
    s32 target;
    s32 i;

    for (count = i = 0; i < NUM_BATTLE_ACTOR; i++) {
        if ((1 << i) & g_MagicTargets) {
            count++;
            if (count == 1) {
                target = i;
            }
        }
    }
    effect = CURRENT_EFFECT;
    effect->startFrame = EFFECT_DONE;
    work = ROCK_WORK;
    work->model = g_MagicRockModel;
    ROCK_WORK->ot = (u_long*)g_MagicRockEnd;
    if (count == 1) {
        effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateBreak)];
        effect->step = 0;
        BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &effect->pos);
        effect->pos.vy = 0;
        effect->radius = g_BattleModels[target].collisionRadius + 0x200;
        if (effect->radius > 1900) {
            effect->radius = 1900;
        }
        ROCK_WORK->opz = 11;
        ROCK_WORK->speed = 8;
        BattleAkaoCommand(AKAO_PLAY_SOUND, BattleEntityGetStereoPan(g_MagicTargets), 0x58);
    } else {
        effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateBreakAll)];
        effect->step = effect->flash = 0;
        BattleEntityGetCenter(g_MagicTargets, &effect->pos);
        effect->radius = 0x800;
        ROCK_WORK->opz = 11;
        ROCK_WORK->speed = 16;
        BattleAkaoCommand(AKAO_PLAY_TWO_SOUNDS, BattleEntityGetStereoPan(g_MagicTargets), 0x58, 0x59);
    }
    MagicBreakRock(work);
    MagicSetRockShape(g_MagicRockStart);
}

void MagicStart(s32 targetMask) {
    g_MagicPageTask = &g_BattleEffectSlots[BattleEffectRegister(MagicSelectPage)];
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    BattleEffectRegister(MagicStartBreak);
    g_MagicTargets = targetMask;
}
