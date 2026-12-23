//! PSYQ=3.3 CC1=2.6.3
#include "death.h"

// The reaper: skulls gather around the floor, the scythe comes down on one target or sweeps
// over a group, and the skulls leave upwards.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 angle;
    s16 spin;
    s16 size;     // of the reaper: how far from the target
    s16 distance; // from pos. Of the reaper: skulls for each frame
    s16 rise;
    s16 speed;
    s16 index; // first skull. Of the reaper: has a group to hit
    s16 pad1A[3];
} MagicDeathEffect;

extern MagicDeathEffect g_BattleEffectSlots[];
extern s16 g_BattleHitTargetMask;
extern s32 g_MagicTargets;
extern s32 g_MagicCaster;
extern SVECTOR g_MagicDeathPos;
extern s32 g_MagicSkullCursor;
extern SVECTOR g_MagicSkulls[DEATH_SKULLS]; // pad: size
extern VECTOR g_MagicDeathDirection;
extern SVECTOR g_MagicDeathCenter;
extern VECTOR g_MagicDeathForward;
extern SpriteRenderDesc g_MagicSkullOut;
extern SpriteRenderDesc g_MagicSkullRing;
extern SpriteRenderDesc g_MagicSkullIn;
extern s32* g_MagicPageTask;
extern u_long g_MagicTexture[];

s32 MagicGetRotationAxis(VECTOR* from, VECTOR* to, VECTOR* axis);
void MagicSelectPage(void);

void MagicUpdateDeathOne(void) {
    MagicDeathEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    EffectModelStartEvent* event;
    SVECTOR unused[6];
    s32 hits;
    s32 i;

    if (effect->frame == 1) {
        event = (EffectModelStartEvent*)BattleEventQueuePush(BATTLE_EVENT_EFFECT_MODEL_START);
        event->Pos = effect->pos;
        event->RotY = (effect->angle + 0x800) & 0xFFF;
        BattleAkaoCommand(0x29, BattlePositionToStereoPan(&effect->pos), 0x1A4);
    } else if (effect->frame == 55) {
        BattleEventQueuePush(BATTLE_EVENT_EFFECT_MODEL_END);
    }
    if (effect->frame >= 24 && effect->frame < 40) {
        if (effect->frame < 31) {
            MagicUpdateDeathTrail(1);
        } else {
            MagicUpdateDeathTrail(0);
        }
    } else if (effect->frame == 1) {
        g_MagicDeathBladeWrite = 0;
        g_MagicDeathBladeRead = 0;
        g_MagicDeathBladeCount = 0;
        for (i = 0; i < DEATH_BLADES; i++) {
            g_MagicDeathBlades[i].tip.pad = 0;
        }
    }
    if (effect->frame == 24) {
        BattleAkaoCommand(0x29, BattlePositionToStereoPan(&effect->pos), 0x1A3);
    }
    if (effect->frame == 40) {
        for (hits = 0, i = 0; i < 10; i++) {
            if ((1 << i) & g_MagicTargets) {
                BattleQueueTargetImpact(i);
                if ((g_BattleHitTargetMask >> i) & 1) {
                    hits++;
                }
            }
        }
        if (hits != 0) {
            BattleAkaoCommand(0x29, BattlePositionToStereoPan(&effect->pos), 0x1A8);
        }
    }
    if (effect->frame >= 65) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

void MagicUpdateDeathGroup(void) {
    MagicDeathEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    EffectModelStartEvent* event;
    SVECTOR unused[6];
    s32 i;

    if (effect->frame == 1) {
        event = (EffectModelStartEvent*)BattleEventQueuePush(BATTLE_EVENT_EFFECT_MODEL_START);
        event->Pos = effect->pos;
        event->RotY = effect->angle;
        BattleAkaoCommand(0x29, BattlePositionToStereoPan(&effect->pos), 0x1A4);
    } else if (effect->frame == 55) {
        BattleEventQueuePush(BATTLE_EVENT_EFFECT_MODEL_END);
    }
    if (effect->frame >= 25 && effect->frame < 44) {
        if (effect->frame < 31) {
            MagicUpdateDeathFan(1);
        } else {
            MagicUpdateDeathFan(0);
        }
    } else if (effect->frame == 1) {
        g_MagicDeathBladeWrite = 0;
        g_MagicDeathBladeRead = 0;
        g_MagicDeathBladeCount = 0;
        for (i = 0; i < DEATH_BLADES; i++) {
            g_MagicDeathBlades[i].tip.pad = 0;
        }
    }
    if (effect->frame == 24) {
        BattleAkaoCommand(0x29, BattlePositionToStereoPan(&effect->pos), 0x1A3);
    }
    if (effect->frame == 40) {
        for (i = 0; i < 10; i++) {
            if ((1 << i) & g_MagicTargets) {
                BattleQueueTargetImpact(i);
            }
        }
        BattleAkaoCommand(0x29, BattlePositionToStereoPan(&effect->pos), 0x1A8);
    }
    if (effect->frame >= 65) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

#define ADD_SKULL(desc)                                                                                                \
    if (matrix->t[2] > 0) {                                                                                            \
        mode = g_MagicPrimBuffer;                                                                                      \
        SetDrawMode(mode, 0, 1, 0x20, NULL);                                                                           \
        addPrim(&g_cDb->ot[matrix->t[2] >> 4], mode);                                                                  \
        mode++;                                                                                                        \
        g_MagicPrimBuffer = mode;                                                                                      \
    }                                                                                                                  \
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&desc, g_cDb->ot, 12, g_MagicPrimBuffer)

#define DRAW_SKULLS(function, desc, from, to, shift)                                                                   \
    void function(void) {                                                                                              \
        MagicDeathEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];                                         \
        VECTOR delta;                                                                                                  \
        MATRIX* matrix;                                                                                                \
        DR_MODE* mode;                                                                                                 \
        s32 speed;                                                                                                     \
        s32 skull;                                                                                                     \
        s32 i;                                                                                                         \
                                                                                                                       \
        desc.frameIndex = effect->frame;                                                                               \
        skull = effect->index;                                                                                         \
        for (i = 0; i < 4; i++) {                                                                                      \
            if (!g_BattlePaused) {                                                                                     \
                delta.vx = to.vx - from.vx;                                                                            \
                delta.vy = to.vy - from.vy;                                                                            \
                delta.vz = to.vz - from.vz;                                                                            \
                speed = SquareRoot0(VectorNormal(&delta, &delta)) >> shift;                                            \
                g_MagicSkulls[skull].vx += (speed * delta.vx) >> 12;                                                   \
                g_MagicSkulls[skull].vy += (speed * delta.vy) >> 12;                                                   \
                g_MagicSkulls[skull].vz += (speed * delta.vz) >> 12;                                                   \
            }                                                                                                          \
            matrix = BattleSetBillboardMatrix(&g_MagicSkulls[skull], g_MagicSkulls[skull].pad, 0);                     \
            ADD_SKULL(desc);                                                                                           \
            if (++skull >= DEATH_SKULLS) {                                                                             \
                skull = 0;                                                                                             \
            }                                                                                                          \
        }                                                                                                              \
        if (effect->frame >= 11) {                                                                                     \
            effect->startFrame = EFFECT_DONE;                                                                          \
        }                                                                                                              \
        if (!g_BattlePaused) {                                                                                         \
            effect->frame++;                                                                                           \
        }                                                                                                              \
    }

DRAW_SKULLS(MagicDrawSkullsOut, g_MagicSkullOut, g_MagicDeathPos, g_MagicSkulls[skull], 5)

// Circles around the place while it rises.
void MagicDrawSkullRing(void) {
    MagicDeathEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    SVECTOR rotation;
    SVECTOR pos;
    MATRIX turn;
    MATRIX* matrix;
    DR_MODE* mode;

    g_MagicSkullRing.frameIndex = effect->frame;
    g_MagicSkullRing.color.r = g_MagicSkullRing.color.g = g_MagicSkullRing.color.b = 48 - effect->frame * 4;
    rotation.vx = 0;
    rotation.vy = effect->angle;
    rotation.vz = 0;
    RotMatrix(&rotation, &turn);
    pos.vx = effect->distance;
    pos.vy = 0;
    pos.vz = 0;
    ApplyMatrixSV(&turn, &pos, &pos);
    pos.vx += effect->pos.vx;
    pos.vy += effect->pos.vy;
    pos.vz += effect->pos.vz;
    matrix = BattleSetBillboardMatrix(&pos, effect->size, 0);
    ADD_SKULL(g_MagicSkullRing);
    if (effect->frame >= 11) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->pos.vy += effect->rise;
        effect->angle -= effect->spin;
        effect->size += effect->size >> 8;
        effect->distance += effect->speed;
        effect->frame++;
    }
}

DRAW_SKULLS(MagicDrawSkullsIn, g_MagicSkullIn, g_MagicSkulls[skull], g_MagicDeathPos, 6)

void MagicUpdateDeath(void) {
    MagicDeathEffect* effect;
    MagicDeathEffect* child;
    s32 size;
    s32 scale;
    s32 angle;
    s32 skull;
    s16 level;
    s32 frame;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    if (effect->frame == 30) {
        if (effect->index) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateDeathGroup)];
        } else {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateDeathOne)];
        }
        child->pos = effect->pos;
        child->angle = effect->angle;
    }
    if (effect->frame >= 1 && effect->frame < 17) {
        skull = g_MagicSkullCursor;
        g_BattleEffectSlots[BattleEffectRegister(MagicDrawSkullsIn)].index = skull;
        scale = 0x12AA;
        for (i = 0; i < 4; i++) {
            size = rand() % 0x1000 + 0x800;
            g_MagicSkulls[skull].vx = effect->pos.vx + rand() % 1800 - 900;
            g_MagicSkulls[skull].vy = effect->pos.vy - 2650;
            g_MagicSkulls[skull].vz = effect->pos.vz + rand() % 1800 - 900;
            g_MagicSkulls[skull].pad = (scale * size) >> 12;
            if (++skull >= DEATH_SKULLS) {
                skull = 0;
            }
        }
        g_MagicSkullCursor = skull;
    }
    if (effect->frame >= 6 && effect->frame < 27) {
        scale = 0x12AA;
        for (i = 0; i < 5; i++) {
            size = rand() % 0x800 + 0x700;
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSkullRing)];
            child->pos = effect->pos;
            child->pos.vy -= 2550;
            angle = (i + g_MagicSkullCursor) & 0xFFF;
            child->angle = angle << 6;
            child->spin = rand() % 28 + 32;
            child->size = (scale * size) >> 12;
            child->distance = rand() % 30 + 28;
            child->rise = rand() % 60 + 220;
            child->speed = rand() % 15 + 20;
        }
    }
    if (effect->frame >= 21 && effect->frame < 96) {
        skull = g_MagicSkullCursor;
        g_BattleEffectSlots[BattleEffectRegister(MagicDrawSkullsOut)].index = skull;
        scale = 0x12AA;
        if (++effect->distance >= 5) {
            effect->distance = 5;
        }
        for (i = 0; i < effect->distance; i++) {
            size = rand() % 0xC00 + 0x700;
            g_MagicSkulls[skull].vx = effect->pos.vx + rand() % 1100 - 550;
            g_MagicSkulls[skull].vy = effect->pos.vy;
            g_MagicSkulls[skull].vz = effect->pos.vz + rand() % 1100 - 550;
            g_MagicSkulls[skull].pad = (scale * size) >> 12;
            if (++skull >= DEATH_SKULLS) {
                skull = 0;
            }
        }
        g_MagicSkullCursor = skull;
    }
    frame = effect->frame;
    if (frame < 10) {
        g_BattleStageFarColor.r = g_BattleStageFarColor.g = g_BattleStageFarColor.b = 0;
        level = effect->frame * 204;
    } else if (frame >= 95) {
        level = 0x800 - ((frame - 95) << 8);
        if (level < 0) {
            level = 0;
        }
    } else {
        level = 0x800;
    }
    if (effect->frame >= 103) {
        level = 0;
        effect->startFrame = EFFECT_DONE;
    }
    SET_STAGE_FADE(level);
    effect->frame++;
}

void MagicStartDeath(void) {
    MagicDeathEffect* effect;
    SVECTOR rotation;
    SVECTOR offset;
    MATRIX matrix;
    VECTOR axis;
    s32 target;
    s32 radius;
    s32 count;
    s32 i;

    for (i = 0, count = 0; i < 10; i++) {
        if ((1 << i) & g_MagicTargets) {
            if (++count == 1) {
                target = i;
            }
        }
    }
    effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    effect->startFrame = EFFECT_DONE;
    if (count == 1 && g_BattleModels[g_MagicCaster].currentActionId != 20) {
        effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateDeath)];
        BattleGetPartPosition(target, g_BattleModels[target].boneIndices[10], &effect->pos);
        radius = g_BattleModels[target].collisionRadius + 224;
        if (radius > 1900) {
            radius = 1900;
        }
        effect->angle = g_BattleModels[target].rootRot.vy;
        effect->size = radius;
        effect->distance = 0;
        effect->index = 0;
    } else {
        effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateDeath)];
        BattleGetPartPosition(g_MagicCaster, g_BattleModels[g_MagicCaster].boneIndices[10], &effect->pos);
        radius = g_BattleModels[g_MagicCaster].collisionRadius + 448;
        if (radius > 1900) {
            radius = 1900;
        }
        effect->size = radius;
        effect->distance = 0;
        effect->index = 1;
        BattleEntityGetCenter(g_MagicTargets, &g_MagicDeathCenter);
        g_MagicDeathDirection.vx = g_MagicDeathCenter.vx - effect->pos.vx;
        g_MagicDeathDirection.vy = 0;
        g_MagicDeathDirection.vz = g_MagicDeathCenter.vz - effect->pos.vz;
        VectorNormal(&g_MagicDeathDirection, &g_MagicDeathDirection);
        effect->angle = MagicGetRotationAxis(&g_MagicDeathForward, &g_MagicDeathDirection, &axis);
        if (axis.vy < 0) {
            effect->angle = -effect->angle;
        }
    }
    rotation.vx = 0;
    rotation.vy = effect->angle;
    rotation.vz = 0;
    RotMatrix(&rotation, &matrix);
    offset.vx = 0;
    offset.vy = 0;
    offset.vz = -radius;
    ApplyMatrixSV(&matrix, &offset, &offset);
    effect->pos.vx += offset.vx;
    effect->pos.vy += offset.vy + 300;
    effect->pos.vz += offset.vz;
    if (effect->pos.vy > 0) {
        effect->pos.vy = 0;
    }
    g_MagicDeathPos = effect->pos;
    BattleAkaoCommand(0x28, BattlePositionToStereoPan(&effect->pos), 0x1A5);
}

void MagicStart(s32 targets, s32 caster) {
    g_MagicPageTask = (s32*)&g_BattleEffectSlots[BattleEffectRegister(MagicSelectPage)];
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    BattleEffectRegister(MagicStartDeath);
    g_MagicTargets = targets;
    g_MagicCaster = caster;
    g_MagicSkullCursor = 0;
}
