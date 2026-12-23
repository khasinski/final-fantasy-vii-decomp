//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

// A toy falls on the targets: a hammer that swings from the caster's side, or one of three that
// drop from above: a weight, a figure and a house. Stars or dust fly off where it lands.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 angle; // of the dust: the outer radius of the ring it starts in, of the stars: the middle one
    s16 spin;  // of the dust: the inner radius, of the stars: half the width of the ring
    s16 yaw;
    s16 size;
    s16 growth; // of a burst: its speed
    s16 offset;
    s16 fall;
    s16 pad1A[3];
} MagicToyEffect;

extern MagicToyEffect g_BattleEffectSlots[];
extern s32 g_MagicHammerModel[];
extern s32 g_MagicToyModel1[];
extern s32 g_MagicToyModel2[];
extern s32 g_MagicToyModel3[];
extern VECTOR g_MagicForward;
extern BattleSpriteDesc g_MagicStar;
extern SpriteRenderDesc g_MagicDust;
extern s32 g_MagicTargets;
extern s32 g_MagicCaster;
extern SVECTOR g_MagicCasterPos;
extern s32* g_MagicToyModel;
extern s32* g_MagicPageTask;
extern u_long g_MagicTexture[];

void MagicSelectPage(void);
s32 MagicGetRotationAxis(VECTOR* from, VECTOR* to, VECTOR* axis);

#define HIT_FRAME 16
#define TOY_FRAMES 26

#define HIT_TARGETS()                                                                                                  \
    for (i = 0; i < NUM_BATTLE_ACTOR; i++) {                                                                           \
        if ((1 << i) & g_MagicTargets) {                                                                               \
            BattleQueueTargetImpact(i);                                                                                \
        }                                                                                                              \
    }

void MagicDrawHammer(void) {
    MagicToyEffect* effect = CURRENT_EFFECT;
    SVECTOR swing;
    SVECTOR turn;
    SVECTOR offset;
    MATRIX matrix;
    MATRIX yaw;
    VECTOR scale;
    s32 i;

    swing.vx = 0;
    swing.vy = 0;
    swing.vz = effect->angle;
    RotMatrix(&swing, &matrix);
    offset.vx = effect->offset;
    offset.vy = 0;
    offset.vz = 0;
    turn.vx = 0;
    turn.vy = effect->yaw + 0x400;
    turn.vz = 0;
    RotMatrix(&turn, &yaw);
    MulMatrix0(&yaw, &matrix, &matrix);
    ApplyMatrix(&yaw, &offset, (VECTOR*)matrix.t);
    matrix.t[0] += effect->pos.vx;
    matrix.t[1] += effect->pos.vy - effect->fall;
    matrix.t[2] += effect->pos.vz;
    scale.vx = scale.vy = scale.vz = effect->size;
    ScaleMatrix(&matrix, &scale);
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    SCRATCH_MODEL->model = g_MagicHammerModel;
    SCRATCH_MODEL->flags = MODEL_DEPTH_CUE;
    SCRATCH_MODEL->uvOffset = 0;
    SCRATCH_MODEL->color = 0;
    SCRATCH_MODEL->tpage = 0;
    SCRATCH_MODEL->clut = 0;
    g_MagicPrimBuffer = BattleModelAddPrims(SCRATCH_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= TOY_FRAMES) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        if (effect->frame == HIT_FRAME) {
            HIT_TARGETS();
        }
        if (effect->frame >= 10 && effect->frame < 14) {
            effect->angle += effect->spin;
        }
        if (effect->frame < 8) {
            effect->size += effect->growth;
        }
        effect->frame++;
    }
}

void MagicDrawToy(void) {
    MagicToyEffect* effect = CURRENT_EFFECT;
    SVECTOR rotation;
    MATRIX matrix;
    VECTOR scale;
    s32 i;

    rotation.vx = 0;
    rotation.vy = effect->angle;
    rotation.vz = 0;
    RotMatrix(&rotation, &matrix);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy + effect->offset;
    matrix.t[2] = effect->pos.vz;
    scale.vx = scale.vy = scale.vz = effect->size;
    ScaleMatrix(&matrix, &scale);
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    SCRATCH_MODEL->model = g_MagicToyModel;
    SCRATCH_MODEL->flags = MODEL_DEPTH_CUE | MODEL_PRIM_PACKET_BITS;
    SCRATCH_MODEL->uvOffset = 0;
    SCRATCH_MODEL->color = 0;
    SCRATCH_MODEL->tpage = 0;
    SCRATCH_MODEL->clut = 0;
    g_MagicPrimBuffer = BattleModelAddPrims(SCRATCH_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= TOY_FRAMES) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        if (effect->frame == HIT_FRAME) {
            HIT_TARGETS();
        }
        if (effect->frame < 6) {
            effect->offset += effect->fall;
        }
        if (effect->frame == 6) {
            BattleAkaoCommand(AKAO_PLAY_SOUND, BattlePositionToStereoPan(&effect->pos), 0xA6);
        }
        effect->frame++;
    }
}

// Both fly level, by offset and fall for each frame.
void MagicDrawStar(void) {
    MagicToyEffect* effect = CURRENT_EFFECT;

    g_MagicStar.u = effect->frame * 32;
    BattleSetBillboardMatrix(&effect->pos, effect->size, 0);
    g_MagicPrimBuffer = BattleEffectSpriteAdd(&g_MagicStar, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 7) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->pos.vx += effect->offset;
        effect->pos.vz += effect->fall;
        effect->frame++;
    }
}

void MagicDrawDust(void) {
    MagicToyEffect* effect = CURRENT_EFFECT;

    g_MagicDust.frameIndex = effect->frame;
    BattleSetBillboardMatrix(&effect->pos, effect->size, 0);
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicDust, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 11) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->pos.vx += effect->offset;
        effect->pos.vz += effect->fall;
        effect->frame++;
    }
}

#define BURST(function, draw, firstFrame, radius)                                                                      \
    void function(void) {                                                                                              \
        MagicToyEffect* effect = CURRENT_EFFECT;                                                                       \
        MagicToyEffect* child;                                                                                         \
        VECTOR direction;                                                                                              \
        s32 distance;                                                                                                  \
        s32 speed;                                                                                                     \
        s32 i;                                                                                                         \
                                                                                                                       \
        if (g_BattlePaused) {                                                                                          \
            return;                                                                                                    \
        }                                                                                                              \
        if (effect->frame >= firstFrame && effect->frame < firstFrame + 4) {                                           \
            for (i = 0; i < 12; i++) {                                                                                 \
                child = &g_BattleEffectSlots[BattleEffectRegister(draw)];                                              \
                direction.vx = rand() % 0x1000 - 0x800;                                                                \
                direction.vy = 0;                                                                                      \
                direction.vz = rand() % 0x1000 - 0x800;                                                                \
                VectorNormal(&direction, &direction);                                                                  \
                distance = radius;                                                                                     \
                child->pos.vx = effect->pos.vx + ((distance * direction.vx) >> 12);                                    \
                child->pos.vy = effect->pos.vy;                                                                        \
                child->pos.vz = effect->pos.vz + ((distance * direction.vz) >> 12);                                    \
                child->size = effect->size;                                                                            \
                speed = effect->growth + rand() % 32;                                                                  \
                child->offset = (speed * direction.vx) >> 12;                                                          \
                child->fall = (speed * direction.vz) >> 12;                                                            \
            }                                                                                                          \
        }                                                                                                              \
        if (effect->frame >= TOY_FRAMES) {                                                                             \
            effect->startFrame = EFFECT_DONE;                                                                          \
        }                                                                                                              \
        effect->frame++;                                                                                               \
    }

BURST(MagicUpdateStars, MagicDrawStar, 14, effect->angle - effect->spin + rand() % (effect->spin * 2))

BURST(MagicUpdateDust, MagicDrawDust, 6, effect->spin + rand() % (effect->angle - effect->spin + 100))

void MagicStartHammer(void) {
    MagicToyEffect* slots;
    MagicToyEffect* effect;
    SVECTOR center;
    VECTOR direction;
    VECTOR axis;
    s32 angle;

    g_BattleEffectSlots[g_BattleEffectCursor].startFrame = EFFECT_DONE;
    BattleEntityGetCenter(g_MagicTargets, &center);
    center.vy = 0;
    BattleGetPartPosition(g_MagicCaster, g_BattleModels[g_MagicCaster].boneIndices[0], &g_MagicCasterPos);
    direction.vx = g_MagicCasterPos.vx - center.vx;
    direction.vy = 0;
    direction.vz = g_MagicCasterPos.vz - center.vz;
    VectorNormal(&direction, &direction);
    angle = MagicGetRotationAxis(&g_MagicForward, &direction, &axis);
    slots = g_BattleEffectSlots;
    if (axis.vy < 0) {
        angle = -angle;
    }
    effect = &slots[BattleEffectRegister(MagicDrawHammer)];
    effect->pos = center;
    effect->angle = 0;
    effect->spin = -0x100;
    effect->yaw = angle;
    effect->size = 0;
    effect->growth = 0x49B;
    effect->offset = 0x7C9;
    effect->fall = 0x5A0;
    effect = &slots[BattleEffectRegister(MagicUpdateStars)];
    effect->pos = center;
    effect->angle = 0x279;
    effect->spin = 0x13C;
    effect->size = 0x39DF;
    effect->growth = 0x74;
    BattleAkaoCommand(AKAO_PLAY_SOUND, BattleEntityGetStereoPan(g_MagicTargets), 0xA4);
}

#define START_TOY(function, toy, toySize, outer, inner, dustSize, speed)                                               \
    void function(void) {                                                                                              \
        MagicToyEffect* slots;                                                                                         \
        MagicToyEffect* effect;                                                                                        \
        SVECTOR center;                                                                                                \
                                                                                                                       \
        g_BattleEffectSlots[g_BattleEffectCursor].startFrame = EFFECT_DONE;                                            \
        BattleEntityGetCenter(g_MagicTargets, &center);                                                                \
        center.vy = 0;                                                                                                 \
        slots = g_BattleEffectSlots;                                                                                   \
        effect = &slots[BattleEffectRegister(MagicDrawToy)];                                                           \
        effect->pos = center;                                                                                          \
        effect->angle = rand() % 0x1000;                                                                               \
        effect->size = toySize;                                                                                        \
        effect->offset = -3500;                                                                                        \
        effect->fall = 583;                                                                                            \
        g_MagicToyModel = toy;                                                                                         \
        effect = &slots[BattleEffectRegister(MagicUpdateDust)];                                                        \
        effect->pos = center;                                                                                          \
        effect->angle = outer;                                                                                         \
        effect->spin = inner;                                                                                          \
        effect->size = dustSize;                                                                                       \
        effect->growth = speed;                                                                                        \
        BattleAkaoCommand(AKAO_PLAY_SOUND, BattleEntityGetStereoPan(g_MagicTargets), 0x85);                            \
    }

START_TOY(MagicStartToy1, g_MagicToyModel1, 0x19E7, 2600, 1700, 0x39DF, 211)

START_TOY(MagicStartToy2, g_MagicToyModel2, 0x1124, 2300, 1400, 0x39DF, 211)

START_TOY(MagicStartToy3, g_MagicToyModel3, 0x1200, 1400, 900, 0x2924, 150)

void MagicStartVariant(s32 targets, s32 caster, s32 variant) {
    g_MagicPageTask = (s32*)&g_BattleEffectSlots[BattleEffectRegister(MagicSelectPage)];
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    g_MagicTargets = targets;
    g_MagicCaster = caster;
    switch (variant) {
    case 0:
        BattleEffectRegister(MagicStartHammer);
        break;
    case 1:
        BattleEffectRegister(MagicStartToy1);
        break;
    case 2:
        BattleEffectRegister(MagicStartToy2);
        break;
    case 3:
        BattleEffectRegister(MagicStartToy3);
        break;
    }
}
