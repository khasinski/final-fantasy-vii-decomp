//! PSYQ=3.3 CC1=2.6.3
#include "death.h"

// The reaper: skulls gather in front of the target, the scythe comes down on it or sweeps over a group (the trail of
// the blade is in death_trail.c), and the skulls fly apart.
#define REAPER_FRAME 30
#define SKULLS_END 96
#define DEATH_FRAMES 103
#define BRIGHTEN_FRAME 95
#define DARK_FRAMES 10
#define DARK_LEVEL 0x800
#define SKULL_FRAMES 11 // of the animations
#define SKULL_SCALE 0x12AA
#define MAX_RADIUS 1900

// Frames of the reaper himself.
#define SWING_FRAME 24
#define SWING_END 31
#define HIT_FRAME 40
#define LEAVE_FRAME 55
#define REAPER_FRAMES 65

#define SOUND_SWING 0x1A3
#define SOUND_REAPER 0x1A4
#define SOUND_SKULLS 0x1A5
#define SOUND_HIT 0x1A8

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

void MagicSelectPage(void);

// The reaper stands before a single target.
void MagicUpdateDeathOne(void) {
    MagicDeathEffect* effect = CURRENT_EFFECT;
    EffectModelStartEvent* event;
    SVECTOR unused[6]; // the original reserves this space
    s32 hits;
    s32 i;

    if (effect->frame == 1) {
        event = (EffectModelStartEvent*)BattleEventQueuePush(BATTLE_EVENT_EFFECT_MODEL_START);
        event->Pos = effect->pos;
        event->RotY = (effect->angle + 0x800) & 0xFFF;
        BattleAkaoCommand(AKAO_PLAY_SLOT1, BattlePositionToStereoPan(&effect->pos), SOUND_REAPER);
    } else if (effect->frame == LEAVE_FRAME) {
        BattleEventQueuePush(BATTLE_EVENT_EFFECT_MODEL_END);
    }
    if (effect->frame >= SWING_FRAME && effect->frame < HIT_FRAME) {
        if (effect->frame < SWING_END) {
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
    if (effect->frame == SWING_FRAME) {
        BattleAkaoCommand(AKAO_PLAY_SLOT1, BattlePositionToStereoPan(&effect->pos), SOUND_SWING);
    }
    if (effect->frame == HIT_FRAME) {
        for (hits = 0, i = 0; i < 10; i++) {
            if ((1 << i) & g_MagicTargets) {
                BattleQueueTargetImpact(i);
                if ((g_BattleHitTargetMask >> i) & 1) {
                    hits++;
                }
            }
        }
        if (hits != 0) {
            BattleAkaoCommand(AKAO_PLAY_SLOT1, BattlePositionToStereoPan(&effect->pos), SOUND_HIT);
        }
    }
    if (effect->frame >= REAPER_FRAMES) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

// He stands before the caster and faces the group.
void MagicUpdateDeathGroup(void) {
    MagicDeathEffect* effect = CURRENT_EFFECT;
    EffectModelStartEvent* event;
    SVECTOR unused[6]; // the original reserves this space
    s32 i;

    if (effect->frame == 1) {
        event = (EffectModelStartEvent*)BattleEventQueuePush(BATTLE_EVENT_EFFECT_MODEL_START);
        event->Pos = effect->pos;
        event->RotY = effect->angle;
        BattleAkaoCommand(AKAO_PLAY_SLOT1, BattlePositionToStereoPan(&effect->pos), SOUND_REAPER);
    } else if (effect->frame == LEAVE_FRAME) {
        BattleEventQueuePush(BATTLE_EVENT_EFFECT_MODEL_END);
    }
    if (effect->frame >= SWING_FRAME + 1 && effect->frame < HIT_FRAME + 4) {
        if (effect->frame < SWING_END) {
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
    if (effect->frame == SWING_FRAME) {
        BattleAkaoCommand(AKAO_PLAY_SLOT1, BattlePositionToStereoPan(&effect->pos), SOUND_SWING);
    }
    if (effect->frame == HIT_FRAME) {
        for (i = 0; i < 10; i++) {
            if ((1 << i) & g_MagicTargets) {
                BattleQueueTargetImpact(i);
            }
        }
        BattleAkaoCommand(AKAO_PLAY_SLOT1, BattlePositionToStereoPan(&effect->pos), SOUND_HIT);
    }
    if (effect->frame >= REAPER_FRAMES) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

#define ADD_SKULL(desc)                                                                                                \
    if (matrix->t[2] > 0) {                                                                                            \
        mode = g_MagicPrimBuffer;                                                                                      \
        SetDrawMode(mode, 0, 1, BLEND_ADD, NULL);                                                                      \
        addPrim(&g_cDb->ot[matrix->t[2] >> 4], mode);                                                                  \
        mode++;                                                                                                        \
        g_MagicPrimBuffer = mode;                                                                                      \
    }                                                                                                                  \
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&desc, g_cDb->ot, 12, g_MagicPrimBuffer)

// Four skulls of one frame, which fly from or to a point, slower the closer they are.
#define DRAW_SKULLS(function, desc, from, to, shift)                                                                   \
    void function(void) {                                                                                              \
        MagicDeathEffect* effect = CURRENT_EFFECT;                                                                     \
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
        if (effect->frame >= SKULL_FRAMES) {                                                                           \
            effect->startFrame = EFFECT_DONE;                                                                          \
        }                                                                                                              \
        if (!g_BattlePaused) {                                                                                         \
            effect->frame++;                                                                                           \
        }                                                                                                              \
    }

DRAW_SKULLS(MagicDrawSkullsOut, g_MagicSkullOut, g_MagicDeathPos, g_MagicSkulls[skull], 5)

// Circles around the place while it rises.
void MagicDrawSkullRing(void) {
    MagicDeathEffect* effect = CURRENT_EFFECT;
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
    if (effect->frame >= SKULL_FRAMES) {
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
    effect = CURRENT_EFFECT;
    if (effect->frame == REAPER_FRAME) {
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
        scale = SKULL_SCALE;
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
        scale = SKULL_SCALE;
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
    if (effect->frame >= 21 && effect->frame < SKULLS_END) {
        skull = g_MagicSkullCursor;
        g_BattleEffectSlots[BattleEffectRegister(MagicDrawSkullsOut)].index = skull;
        scale = SKULL_SCALE;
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
    if (frame < DARK_FRAMES) {
        g_BattleStageFarColor.r = g_BattleStageFarColor.g = g_BattleStageFarColor.b = 0;
        level = effect->frame * (DARK_LEVEL / DARK_FRAMES);
    } else if (frame >= BRIGHTEN_FRAME) {
        level = DARK_LEVEL - ((frame - BRIGHTEN_FRAME) << 8);
        if (level < 0) {
            level = 0;
        }
    } else {
        level = DARK_LEVEL;
    }
    if (effect->frame >= DEATH_FRAMES) {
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
    effect = CURRENT_EFFECT;
    effect->startFrame = EFFECT_DONE;
    if (count == 1 && g_BattleModels[g_MagicCaster].currentActionId != 20) {
        effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateDeath)];
        BattleGetPartPosition(target, g_BattleModels[target].boneIndices[10], &effect->pos);
        radius = g_BattleModels[target].collisionRadius + 224;
        if (radius > MAX_RADIUS) {
            radius = MAX_RADIUS;
        }
        effect->angle = g_BattleModels[target].rootRot.vy;
        effect->size = radius;
        effect->distance = 0;
        effect->index = 0;
    } else {
        effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateDeath)];
        BattleGetPartPosition(g_MagicCaster, g_BattleModels[g_MagicCaster].boneIndices[10], &effect->pos);
        radius = g_BattleModels[g_MagicCaster].collisionRadius + 448;
        if (radius > MAX_RADIUS) {
            radius = MAX_RADIUS;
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
    BattleAkaoCommand(AKAO_PLAY_SLOT2, BattlePositionToStereoPan(&effect->pos), SOUND_SKULLS);
}

void MagicStart(s32 targets, s32 caster) {
    g_MagicPageTask = (s32*)&g_BattleEffectSlots[BattleEffectRegister(MagicSelectPage)];
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    BattleEffectRegister(MagicStartDeath);
    g_MagicTargets = targets;
    g_MagicCaster = caster;
    g_MagicSkullCursor = 0;
}
