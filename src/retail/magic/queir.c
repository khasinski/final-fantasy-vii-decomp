//! PSYQ=3.3 CC1=2.6.3
#include "queir.h"
#include "effect_data.h"
#include "effect_prims.h"

// Quake: rays rise from the ground, which cracks and breaks up under the targets.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 step; // of a ray: when it starts to fade
    s16 angle;
    s16 turn;
    s16 radius; // of a puff of dust: where its picture is
    s16 growth; // of a ray: which model it uses, always the first; of a puff: its size
    s16 height; // of a puff: how fast it rises
    s16 rise;
    s16 kind; // of a ray: set, but nothing reads it
    s32 pad1C;
} MagicQuakeEffect;

#define BREAK_FRAME 32
#define CLAMP_SCALE(value) ((value) >= 0 ? (value) > 0x1000 ? 0x1000 : (value) : 0)

extern MagicQuakeEffect g_BattleEffectSlots[];
extern s32 g_MagicRayModel1[];
extern s32 g_MagicRayModel2[];
extern s32 g_MagicGroundModel[];
extern BattleSpriteDesc g_MagicDust;
extern MATRIX g_MagicDustMatrix;
extern s32 g_MagicTargets;
extern MagicQuakeEffect* g_MagicPageTask;
extern u_long g_MagicTexture[];

void MagicSelectPage(void);

void MagicDrawDust(void) {
    MagicQuakeEffect* effect = CURRENT_EFFECT;

    g_MagicDust.u = effect->radius;
    g_MagicDustMatrix.m[0][0] = effect->growth;
    g_MagicDustMatrix.m[1][1] = effect->growth;
    BattleSetMatrixPosition(&effect->pos, -(effect->growth >> 4), &g_MagicDustMatrix);
    SetRotMatrix(&g_MagicDustMatrix);
    SetTransMatrix(&g_MagicDustMatrix);
    if (effect->frame >= 4) {
        *(s32*)&g_MagicDust.r = FT4_GREY_TRANS - (effect->frame - 4) * 0x202020;
    }
    g_MagicPrimBuffer = BattleEffectSpriteAdd(&g_MagicDust, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->pos.vy += effect->height;
        effect->height += effect->rise;
        if (++effect->frame >= 8) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// The cracked ground; it spreads, and at BREAK_FRAME it falls to pieces.
void MagicDrawBreakingGround(void) {
    SVECTOR rotation;
    MATRIX matrix;
    VECTOR scale;
    MagicQuakeEffect* effect = CURRENT_EFFECT;
    MagicQuakeEffect* child;
    s32 picture;
    s32 i; // also the size
    s32 j;

    if (effect->frame < BREAK_FRAME) {
        rotation.vx = rotation.vy = rotation.vz = 0;
        RotMatrix(&rotation, &matrix);
        matrix.t[0] = effect->pos.vx;
        matrix.t[1] = effect->pos.vy;
        matrix.t[2] = effect->pos.vz;
        i = (effect->radius << 12) / GROUND_RADIUS;
        i = CLAMP_SCALE(i);
        if (effect->frame < 24 && !g_BattlePaused) {
            effect->radius += effect->growth;
        }
        scale.vx = scale.vy = scale.vz = i;
        ScaleMatrix(&matrix, &scale);
        CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
        SetRotMatrix(&matrix);
        SetTransMatrix(&matrix);
        SCRATCH_MODEL->model = g_MagicGroundModel;
        SCRATCH_MODEL->flags = 0;
        SCRATCH_MODEL->uvOffset = 0;
        SCRATCH_MODEL->color = 0x80;
        SCRATCH_MODEL->tpage = 0;
        SCRATCH_MODEL->clut = 0;
        g_MagicPrimBuffer = BattleModelAddPrims(SCRATCH_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);
    } else {
        GROUND_WORK->model = g_MagicGroundModel;
        GROUND_WORK->otLen = 12;
        GROUND_WORK->ot = g_cDb->ot;
        GROUND_WORK->prim = g_MagicPrimBuffer;
        GROUND_WORK->view = g_BattleWorldView.m;
        GROUND_WORK->pos = effect->pos;
        g_MagicPrimBuffer = MagicAddGround(GROUND_WORK, effect->frame - 28);
    }
    if (effect->frame >= 74) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        if (effect->frame == BREAK_FRAME) {
            for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
                if ((1 << i) & g_MagicTargets) {
                    BattleQueueTargetImpact(i);
                }
            }
        }
        if (++effect->frame < 24) {
            picture = rand() % 4;
            for (j = 0; j < 4; j++) {
                child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawDust)];
                i = effect->radius;
                child->pos.vx = effect->pos.vx + rand() % (i * 2) - i;
                child->pos.vy = effect->pos.vy - rand() % (effect->radius >> 3);
                child->pos.vz = effect->pos.vz + rand() % (i * 2) - i;
                child->radius = ((picture + j) & 3) << 5;
                child->growth = (rand() % 4) * 0x555 + 0x800;
                child->height = child->radius - 0x180 + (effect->frame << 1);
                child->rise = rand() % 12 + 12 + effect->frame;
                child->radius += 0x80;
            }
        }
    }
}

// The cracks under a single target; they close again.
void MagicDrawGround(void) {
    SVECTOR rotation;
    MATRIX matrix;
    VECTOR scale;
    MagicQuakeEffect* effect = CURRENT_EFFECT;
    s32 i; // first the size

    rotation.vx = rotation.vy = rotation.vz = 0;
    RotMatrix(&rotation, &matrix);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    i = (effect->radius << 12) / GROUND_RADIUS;
    i = CLAMP_SCALE(i);
    scale.vx = scale.vy = scale.vz = i;
    ScaleMatrix(&matrix, &scale);
    if (!g_BattlePaused) {
        if (effect->frame < 6) {
            effect->radius += effect->growth;
        } else if (effect->frame >= 18) {
            effect->radius -= effect->growth;
        }
    }
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    SCRATCH_MODEL->model = g_MagicGroundModel;
    SCRATCH_MODEL->flags = 0;
    SCRATCH_MODEL->uvOffset = 0;
    SCRATCH_MODEL->color = 0x80;
    SCRATCH_MODEL->tpage = 0;
    SCRATCH_MODEL->clut = 0;
    g_MagicPrimBuffer = BattleModelAddPrims(SCRATCH_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 24) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        if (effect->frame == 18) {
            for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
                if ((1 << i) & g_MagicTargets) {
                    BattleQueueTargetImpact(i);
                }
            }
        }
        effect->frame++;
    }
}

// A flash on the ground.
void MagicDrawFlash(void) {
    SVECTOR rotation;
    MATRIX matrix;
    VECTOR scale;
    SVECTOR corners[4];
    s32 p;
    s32 flag;
    MagicQuakeEffect* effect = CURRENT_EFFECT;
    POLY_FT4* poly;
    s32 level;
    s32 otz;

    rotation.vx = 0;
    rotation.vy = 0;
    rotation.vz = 0;
    RotMatrix(&rotation, &matrix);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    level = effect->frame > 0 ? 0x1000 - ((effect->frame - 1) << 11) : 0x1000;
    scale.vx = level;
    scale.vy = level;
    scale.vz = level;
    ScaleMatrix(&matrix, &scale);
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
    poly->clut = getClut(128, 482);
    PRIM_HALF(poly->u0) = 0x8000;
    PRIM_HALF(poly->u1) = 0x8080;
    PRIM_HALF(poly->u2) = 0xFF00;
    PRIM_HALF(poly->u3) = 0xFF80;
    addPrim(&g_cDb->ot[otz >> 2], poly);
    g_MagicPrimBuffer = poly + 1;
    if (effect->frame >= 3) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

// A ring of rays that shoots up from the ground and turns.
void MagicDrawRays(void) {
    SVECTOR rotation;
    MATRIX matrix;
    VECTOR scale;
    MagicQuakeEffect* effect = CURRENT_EFFECT;
    s32 level;
    s32 bright;
    s32* model;
    ModelRenderDesc* desc;

    rotation.vx = 0;
    rotation.vy = effect->angle + effect->turn;
    rotation.vz = 0;
    RotMatrix(&rotation, &matrix);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    level = (effect->radius << 12) / 2500;
    scale.vx = level;
    scale.vy = effect->height;
    scale.vz = level;
    ScaleMatrix(&matrix, &scale);
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    desc = SCRATCH_MODEL;
    model = g_MagicRayModel1;
    if (effect->growth != 0) {
        model = g_MagicRayModel2;
    }
    desc->model = model;
    desc->flags = MODEL_SEMI_TRANS;
    desc->uvOffset = 0;
    desc->color = bright = 0x80;
    desc->tpage = 0x20;
    desc->clut = 0;
    if (effect->frame > effect->step) {
        level = (effect->frame - effect->step) * 16;
        if (level > 0x80) {
            level = 0x80;
        }
        desc->color = bright - level;
    }
    g_MagicPrimBuffer = BattleModelAddPrims(desc, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= effect->step + 8) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->angle -= 0x20;
        if ((effect->height += effect->rise) > 0x1000) {
            effect->height = 0x1000;
        }
        effect->frame++;
    }
}

#define START_RAYS(life, side, speed, ray, size)                                                                       \
    effect->step++;                                                                                                    \
    child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawRays)];                                                 \
    child->step = life;                                                                                                \
    child->pos = effect->pos;                                                                                          \
    child->angle = 0;                                                                                                  \
    child->turn = side;                                                                                                \
    child->radius = size;                                                                                              \
    child->growth = 0;                                                                                                 \
    child->height = 0;                                                                                                 \
    child->rise = speed;                                                                                               \
    child->kind = ray

void MagicUpdateQuakeAll(void) {
    MagicQuakeEffect* effect;
    MagicQuakeEffect* child;

    if (!g_BattlePaused) {
        effect = CURRENT_EFFECT;
        switch (effect->step) {
        case 0:
            if (effect->frame > 0) {
                START_RAYS(23, 0x100, 186, 1, effect->radius * 2);
            }
            break;
        case 1:
            if (effect->frame >= 5) {
                START_RAYS(25, 0x900, 195, 1, effect->radius * 2);
            }
            break;
        case 2:
            if (effect->frame >= 10) {
                START_RAYS(26, 0x100, 273, 1, effect->radius);
            }
            break;
        case 3:
            if (effect->frame >= 14) {
                START_RAYS(27, 0x900, 315, 1, effect->radius);
            }
            break;
        case 4:
            if (effect->frame >= 20) {
                effect->step++;
                child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawFlash)];
                child->pos.vx = effect->pos.vx + effect->radius;
                child->pos.vy = 0;
                child->pos.vz = effect->pos.vz + effect->radius - (effect->radius >> 2);
            }
            break;
        case 5:
            if (effect->frame >= 26) {
                effect->step++;
                child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawFlash)];
                child->pos.vx = effect->pos.vx - effect->radius - (effect->radius >> 2);
                child->pos.vy = 0;
                child->pos.vz = effect->pos.vz + effect->radius - (effect->radius >> 3);
            }
            break;
        case 6:
            if (effect->frame >= 30) {
                effect->step++;
                child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawFlash)];
                child->pos.vx = effect->pos.vx + (effect->radius >> 1);
                child->pos.vy = 0;
                child->pos.vz = effect->pos.vz - effect->radius - (effect->radius >> 3);
            }
            break;
        case 7:
            effect->step++;
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBreakingGround)];
            child->pos = effect->pos;
            child->radius = 0;
            child->growth = (effect->radius + 0x380) / 24;
        default:
            effect->startFrame = EFFECT_DONE;
            break;
        }
        effect->frame++;
    }
}

void MagicUpdateQuake(void) {
    MagicQuakeEffect* effect;
    MagicQuakeEffect* child;

    if (!g_BattlePaused) {
        effect = CURRENT_EFFECT;
        switch (effect->step) {
        case 0:
            if (effect->frame > 0) {
                START_RAYS(23, 0x100, 186, 0, effect->radius);
            }
            break;
        case 1:
            if (effect->frame >= 5) {
                START_RAYS(26, 0x900, 195, 0, effect->radius);
            }
            break;
        case 2:
            if (effect->frame >= 18) {
                effect->step++;
                child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawGround)];
                child->pos = effect->pos;
                child->radius = 0;
                child->growth = effect->radius / 6;
            }
            break;
        default:
            effect->startFrame = EFFECT_DONE;
            break;
        }
        effect->frame++;
    }
}

void MagicStartQuake(void) {
    MagicQuakeEffect* effect;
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
    if (count == 1) {
        effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateQuake)];
        effect->step = 0;
        BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &effect->pos);
        effect->pos.vy = 0;
        effect->radius = g_BattleModels[target].collisionRadius + 0xE0;
        if (effect->radius > GROUND_RADIUS) {
            effect->radius = GROUND_RADIUS;
        }
        BattleAkaoCommand(AKAO_PLAY_SOUND, BattleEntityGetStereoPan(g_MagicTargets), 0x40);
    } else {
        effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateQuakeAll)];
        effect->step = 0;
        BattleEntityGetCenter(g_MagicTargets, &effect->pos);
        effect->radius = 0x460;
        GROUND_WORK->model = g_MagicGroundModel;
        MagicBreakGround(GROUND_WORK);
        BattleAkaoCommand(AKAO_PLAY_SOUND, BattleEntityGetStereoPan(g_MagicTargets), 0xD4);
    }
}

void MagicStart(s32 targetMask) {
    g_MagicPageTask = &g_BattleEffectSlots[BattleEffectRegister(MagicSelectPage)];
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    BattleEffectRegister(MagicStartQuake);
    g_MagicTargets = targetMask;
}
