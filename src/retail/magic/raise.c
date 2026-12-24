//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

// Death, Raise, Arise, Angel Whisper and the enemy version of Raise. The spell brings a model along: the reaper of
// Death or the angel of the others.

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 size;
    s16 pad16;
    s16 gravity;
    s16 pad1A[3];
} MagicSmokeEffect;

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 angle;
    s16 size; // of the smoke: how far it spreads
    s16 growth; // of the smoke: twice as much; of the light: how many extra feathers there are
    s16 speed; // of a ring: its height
    s16 rise; // of a ring: how fast it gets flat
    s16 pad16[5];
} MagicRaiseEffect;

typedef struct {
    s16 blendAlpha;
    s16 pulsePhase;
    u8 colorR;
    u8 colorG;
    u8 colorB;
    u8 pad;
} MagicSavedLook;

// The raising, in frames. The battle grows dark, the target comes into sight, and the others come back at the end.
#define RAISE_FRAMES 75
#define FADE_OUT_FRAMES 10
#define TARGET_FADE_START 38
#define TARGET_FADE_END 57
#define FADE_IN_START 67

#define VARIANT_CLUT 0x7947
#define RAISE_SOUND 0x1A7

extern MagicRaiseEffect g_BattleEffectSlots[];
extern u8 g_MagicEntryData[];
extern u_long g_MagicTexture[];
extern s32 g_MagicRingModel[];
extern BattleSpriteDesc g_MagicSmoke;
extern BattleSpriteDesc g_MagicVapour;
extern SpriteRenderDesc g_MagicFeather;
extern s16* g_MagicPageTask;
extern s32 g_MagicTargets;
extern s32 g_MagicTarget;
extern s32 g_MagicCaster;
extern s32 g_MagicVariant; // 1: the smoke has another colour and the angel comes from above
extern MagicSavedLook g_MagicSavedLooks[10];

void MagicSelectPage(void);
void MagicStartDeath(s32 targets, s32 caster);
void MagicStartRaise(s32 targets, s32 caster);

void* MagicDeath(s32 targets, s32 caster) {
    g_MagicVariant = 0;
    MagicStartDeath(targets, caster);
    return g_MagicEntryData;
}

void* MagicArise(s32 targets, s32 caster) {
    g_MagicVariant = 0;
    MagicStartRaise(targets, caster);
    return g_MagicEntryData;
}

void* MagicAngelWhisper(s32 targets, s32 caster) {
    g_MagicVariant = 1;
    MagicStartRaise(targets, caster);
    return g_MagicEntryData;
}

void* MagicEnemyRaise(s32 targets, s32 caster) {
    g_MagicVariant = 1;
    MagicStartDeath(targets, caster);
    return g_MagicEntryData;
}

void MagicDrawSmoke(void) {
    MagicSmokeEffect* effect;

    if (g_MagicVariant) {
        g_MagicSmoke.clut = VARIANT_CLUT;
    }
    effect = (MagicSmokeEffect*)&g_BattleEffectSlots[g_BattleEffectCursor];
    g_MagicSmoke.u = (effect->frame >> 1) * 32;
    BattleSetBillboardMatrix(&effect->pos, effect->size, -(effect->size >> 4));
    g_MagicPrimBuffer = BattleEffectSpriteAdd(&g_MagicSmoke, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 14) {
        effect->startFrame = EFFECT_DONE;
    }
    if (effect->pos.vy > 0) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        effect->velocity.vy += effect->gravity;
        effect->gravity -= effect->gravity >> 4;
        effect->frame++;
    }
}

void MagicDrawVapour(void) {
    MagicRaiseEffect* effect;

    if (g_MagicVariant) {
        g_MagicVapour.clut = VARIANT_CLUT;
    }
    effect = CURRENT_EFFECT;
    g_MagicVapour.u = (effect->frame & 7) * 32;
    BattleSetBillboardMatrix(&effect->pos, effect->size, -(effect->size >> 4));
    g_MagicPrimBuffer = BattleEffectSpriteAdd(&g_MagicVapour, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 10) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->pos.vy += effect->speed;
        effect->speed -= effect->speed >> 3;
        effect->frame++;
    }
}

void MagicUpdateReaper(void) {
    MagicRaiseEffect* effect = CURRENT_EFFECT;
    BattleEvent* event;
    s32 i;

    if (effect->frame == 1) {
        event = BattleEventQueuePush(BATTLE_EVENT_EFFECT_MODEL_START);
        event->pos = effect->pos;
        event->u.rotY = effect->angle;
    } else if (effect->frame == 32) {
        BattleEventQueuePush(BATTLE_EVENT_EFFECT_MODEL_END);
    }
    if (effect->frame >= 2 && effect->frame < 17) {
        g_BattleModels[EFFECT_MODEL_SLOT].rootTrans.vy += effect->rise;
    }
    if (effect->frame >= 33 && effect->frame < 48) {
        g_BattleModels[EFFECT_MODEL_SLOT].rootTrans.vy -= effect->rise;
    }
    if (effect->frame == 40) {
        for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
            if ((1 << i) & g_MagicTargets) {
                BattleQueueTargetImpact(i);
            }
        }
    }
    if (effect->frame >= 45) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

// Smoke in a ring for a whole group.
void MagicSpawnSmoke(void) {
    MagicRaiseEffect* effect = CURRENT_EFFECT;
    MagicSmokeEffect* smoke;
    VECTOR direction;
    s32 radius;
    s32 scale;
    s32 i;

    if (effect->frame >= 18 && effect->frame < 22) {
        scale = 0x22AA;
        for (i = 0; i < 16; i++) {
            smoke = (MagicSmokeEffect*)&g_BattleEffectSlots[BattleEffectRegister(MagicDrawSmoke)];
            smoke->pos = effect->pos;
            direction.vx = rand() % 0x1000 - 0x800;
            direction.vy = 0;
            direction.vz = rand() % 0x1000 - 0x800;
            VectorNormal(&direction, &direction);
            radius = effect->size + rand() % 448;
            smoke->velocity.vx = smoke->pos.vx + ((radius * direction.vx) >> 12);
            smoke->velocity.vy = 0;
            smoke->velocity.vz = smoke->pos.vz + ((radius * direction.vz) >> 12);
            smoke->velocity.vx = (smoke->velocity.vx - smoke->pos.vx) / 16;
            smoke->velocity.vy = -(rand() % 60 + 250);
            smoke->velocity.vz = (smoke->velocity.vz - smoke->pos.vz) / 16;
            radius = rand() % 0xC00 + 0xA00;
            smoke->size = (scale * radius) >> 12;
            smoke->gravity = -smoke->pos.vy / 24;
        }
    }
    if (effect->frame >= 45) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

void MagicSpawnVapour(void) {
    MagicRaiseEffect* effect = CURRENT_EFFECT;
    MagicRaiseEffect* child;
    s32 scale;
    s32 factor;
    s32 i;

    if (effect->frame >= 18 && effect->frame < 29) {
        scale = 0x22AA;
        for (i = 0; i < 2; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawVapour)];
            factor = rand() % 0xC00 + 0xA00;
            child->pos.vx = effect->pos.vx + rand() % effect->growth - effect->size;
            child->pos.vy = effect->pos.vy + rand() % 100 - 300;
            child->pos.vz = effect->pos.vz + rand() % effect->growth - effect->size;
            child->size = (scale * factor) >> 12;
            child->speed = effect->size / 6 + rand() % 100;
        }
    }
    if (effect->frame >= 45) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

void MagicBeginDeath(void) {
    MagicRaiseEffect* effect;
    MagicRaiseEffect* child;
    SVECTOR head;
    s32 count;
    s32 target;
    s32 radius;
    s32 i;

    for (i = 0, count = 0; i < NUM_BATTLE_ACTOR; i++) {
        if ((1 << i) & g_MagicTargets) {
            count++;
            if (count == 1) {
                target = i;
            }
        }
    }
    effect = CURRENT_EFFECT;
    effect->startFrame = EFFECT_DONE;
    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateReaper)];
    if (count == 1) {
        BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &effect->pos);
        BattleGetPartPosition(target, g_BattleModels[target].boneIndices[10], &head);
        effect->pos.vy = head.vy - 0x1C0;
        radius = g_BattleModels[target].collisionRadius + 0xE0;
        if (radius > 0x3B6) {
            radius = 0x3B6;
        }
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicSpawnVapour)];
        child->pos = effect->pos;
        child->size = radius;
        child->growth = radius * 2;
    } else {
        BattleEntityGetCenter(g_MagicTargets, &effect->pos);
        radius = 0xA80;
        effect->pos.vy = -0x620;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicSpawnSmoke)];
        child->pos = effect->pos;
        child->size = radius;
    }
    effect->pos.vy -= 0x2A0;
    effect->angle = (g_BattleModels[g_MagicCaster].rootRot.vy + 0x800) & 0xFFF;
    effect->rise = 42;
}

void MagicStartDeath(s32 targets, s32 caster) {
    g_MagicPageTask = &g_BattleEffectSlots[BattleEffectRegister(MagicSelectPage)].startFrame;
    BattleEffectRegister(MagicBeginDeath);
    g_MagicTargets = targets;
    g_MagicCaster = caster;
    BattleAkaoCommand(AKAO_PLAY_SOUND, BattleEntityGetStereoPan(targets), 0x17E);
}

void MagicUpdateAngel(void) {
    MagicRaiseEffect* effect;
    BattleEvent* event;

    if (g_BattlePaused) {
        return;
    }
    effect = CURRENT_EFFECT;
    if (effect->frame == 1) {
        event = BattleEventQueuePush(BATTLE_EVENT_EFFECT_MODEL_START);
        event->pos = effect->pos;
        event->u.rotY = effect->angle;
    } else if (effect->frame == 26) {
        BattleEventQueuePush(BATTLE_EVENT_EFFECT_MODEL_END);
    }
    if (effect->frame >= 2 && effect->frame < 16) {
        g_BattleModels[EFFECT_MODEL_SLOT].rootTrans.vy += effect->rise >> 1;
    } else if (effect->frame >= 16) {
        g_BattleModels[EFFECT_MODEL_SLOT].rootTrans.vy += effect->rise;
    }
    if (effect->frame >= 42) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

void MagicDrawFeather(void) {
    MagicRaiseEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, effect->size, -(effect->size >> 3));
    g_MagicFeather.color.r = g_MagicFeather.color.g = g_MagicFeather.color.b = 128 - effect->frame * 6;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicFeather, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 16) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->pos.vy += effect->speed;
        if (effect->size < 0) {
            effect->size = 0;
        }
        effect->speed -= effect->speed >> 4;
        effect->frame++;
    }
}

// A ring of light that widens, gets flat and fades.
void MagicDrawRing(void) {
    MagicRaiseEffect* effect = CURRENT_EFFECT;
    SVECTOR rotation;
    MATRIX matrix;
    VECTOR scale;
    ModelRenderDesc* model;

    rotation.vx = effect->angle;
    rotation.vy = 0;
    rotation.vz = 0;
    RotMatrix(&rotation, &matrix);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    scale.vx = scale.vz = effect->size;
    scale.vy = effect->speed;
    ScaleMatrix(&matrix, &scale);
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    model = SCRATCH_MODEL;
    model->model = g_MagicRingModel;
    SCRATCH_MODEL->flags = MODEL_SEMI_TRANS;
    SCRATCH_MODEL->uvOffset = 0;
    SCRATCH_MODEL->tpage = 0x20;
    SCRATCH_MODEL->clut = 0;
    if (effect->frame >= 2) {
        SCRATCH_MODEL->color = 128 - (effect->frame - 2) * 16;
    } else {
        SCRATCH_MODEL->color = 128;
    }
    g_MagicPrimBuffer = BattleModelAddPrims(model, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 10) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->size += effect->growth;
        effect->speed -= effect->rise;
        if (effect->speed < 0) {
            effect->speed = 0;
        }
        effect->rise -= effect->rise >> 4;
        effect->frame++;
    }
}

// The stage and all models grow dark. The targets come into sight while the angel is there, the rest at the end.
void MagicFadeOthers(void) {
    MagicRaiseEffect* effect;
    s32 level;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    effect = CURRENT_EFFECT;
    if (effect->frame == 0) {
        for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
            g_MagicSavedLooks[i].blendAlpha = g_BattleModels[i].blendAlpha;
            g_MagicSavedLooks[i].pulsePhase = g_BattleModels[i].pulsePhase;
            g_MagicSavedLooks[i].colorR = g_BattleModels[i].colorR;
            g_MagicSavedLooks[i].colorG = g_BattleModels[i].colorG;
            g_MagicSavedLooks[i].colorB = g_BattleModels[i].colorB;
            g_BattleModels[i].specialFlags |= BATTLE_MODEL_NO_CURSOR;
            g_BattleModels[i].blendAlpha = 0;
            g_BattleModels[i].colorR = g_BattleModels[i].colorG = g_BattleModels[i].colorB = 0;
        }
    }
    if (effect->frame < FADE_OUT_FRAMES) {
        level = effect->frame * 409;
        for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
            g_BattleModels[i].blendAlpha = level;
        }
    } else if (effect->frame >= FADE_IN_START) {
        level = 0x1000 - (effect->frame - FADE_IN_START) * 512;
        for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
            if (!((1 << i) & g_MagicTargets)) {
                g_BattleModels[i].blendAlpha = level;
            }
        }
    }
    if (effect->frame >= TARGET_FADE_START && effect->frame < TARGET_FADE_END) {
        level = 0x1000 - (effect->frame - TARGET_FADE_START) * 227;
        for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
            if ((1 << i) & g_MagicTargets) {
                g_BattleModels[i].blendAlpha = level;
            }
        }
    }
    if (effect->frame < FADE_OUT_FRAMES) {
        g_BattleStageFarColor.r = g_BattleStageFarColor.g = g_BattleStageFarColor.b = 0;
        level = effect->frame * 409;
    } else if (effect->frame >= FADE_IN_START) {
        level = 0x1000 - (effect->frame - FADE_IN_START) * 512;
    } else {
        level = 0x1000;
    }
    SET_STAGE_FADE(level);
    if (effect->frame >= RAISE_FRAMES) {
        for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
            g_BattleModels[i].specialFlags &= ~BATTLE_MODEL_NO_CURSOR;
            g_BattleModels[i].blendAlpha = g_MagicSavedLooks[i].blendAlpha;
            g_BattleModels[i].pulsePhase = g_MagicSavedLooks[i].pulsePhase;
            g_BattleModels[i].colorR = g_MagicSavedLooks[i].colorR;
            g_BattleModels[i].colorG = g_MagicSavedLooks[i].colorG;
            g_BattleModels[i].colorB = g_MagicSavedLooks[i].colorB;
        }
        g_BattleStageFade = 0;
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

#define SPAWN_RING(startAngle)                                                                                         \
    scale = (effect->size << 12) / 700;                                                                                \
    child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawRing)];                                                 \
    child->pos = effect->pos;                                                                                          \
    child->angle = startAngle;                                                                                         \
    child->size = scale >> 1;                                                                                          \
    child->growth = scale / 8;                                                                                         \
    child->speed = scale / 3 * 2;                                                                                      \
    child->rise = child->speed / 8

void MagicUpdateRaise(void) {
    MagicRaiseEffect* effect;
    MagicRaiseEffect* child;
    s32 scale;
    s32 count;
    s32 size;
    s32 spread;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    effect = CURRENT_EFFECT;
    if (effect->frame >= 10 && effect->frame < 33 && effect->frame % 3 == 0) {
        SPAWN_RING(0x800);
    }
    if (effect->frame >= 24 && effect->frame < 39) {
        size = effect->size;
        spread = size * 2;
        count = effect->growth + 4;
        for (i = 0; i < count; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawFeather)];
            child->pos = effect->pos;
            child->pos.vx += rand() % spread - size;
            child->pos.vy -= rand() % 233;
            child->pos.vz += rand() % spread - size;
            child->size = 0x555;
            child->size = (child->size * (rand() % 0xC00 + 0x800)) >> 12;
            child->growth = child->size >> 4;
            child->speed = -(rand() % 120 + 100);
        }
    }
    if (effect->frame == 28) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateAngel)];
        child->pos = effect->pos;
        child->angle = effect->angle;
        child->rise = -80;
    }
    if (effect->frame == 60) {
        for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
            if ((1 << i) & g_MagicTargets) {
                BattleQueueTargetImpact(i);
            }
        }
    }
    if (effect->frame >= RAISE_FRAMES) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

// The angel comes down from above here.
void MagicUpdateRaiseOther(void) {
    MagicRaiseEffect* effect;
    MagicRaiseEffect* child;
    s32 scale;
    s32 count;
    s32 size;
    s32 spread;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    effect = CURRENT_EFFECT;
    if (effect->frame >= 10 && effect->frame < 33 && effect->frame % 3 == 0) {
        SPAWN_RING(0);
    }
    if (effect->frame >= 24 && effect->frame < 39) {
        size = effect->size;
        spread = size * 2;
        count = effect->growth + 4;
        for (i = 0; i < count; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawFeather)];
            child->pos = effect->pos;
            child->pos.vx += rand() % spread - size;
            child->pos.vy += rand() % 233 + 100;
            child->pos.vz += rand() % spread - size;
            child->size = 0x555;
            child->size = (child->size * (rand() % 0xC00 + 0x800)) >> 12;
            child->growth = child->size >> 4;
            child->speed = rand() % 100 + 90;
        }
    }
    if (effect->frame == 28) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateAngel)];
        child->pos = effect->pos;
        child->pos.vy += 0x200;
        child->angle = effect->angle;
        child->rise = 60;
    }
    if (effect->frame == 60) {
        for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
            if ((1 << i) & g_MagicTargets) {
                BattleQueueTargetImpact(i);
            }
        }
    }
    if (effect->frame >= RAISE_FRAMES) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

void MagicBeginRaise(void) {
    MagicRaiseEffect* effect;
    s32 count;
    s32 i;

    for (i = 0, count = 0; i < NUM_BATTLE_ACTOR; i++) {
        if ((1 << i) & g_MagicTargets) {
            count++;
            if (count == 1) {
                g_MagicTarget = i;
            }
        }
    }
    effect = CURRENT_EFFECT;
    effect->startFrame = EFFECT_DONE;
    if (count == 1) {
        if (g_MagicVariant) {
            effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateRaiseOther)];
            BattleGetPartPosition(g_MagicTarget, g_BattleModels[g_MagicTarget].boneIndices[0], &effect->pos);
            effect->pos.vy = g_BattleModels[g_MagicTarget].rootTrans.vy - 0xA00;
            BattleAkaoCommand(AKAO_PLAY_SOUND, BattleEntityGetStereoPan(g_MagicTargets), RAISE_SOUND);
        } else {
            effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateRaise)];
            BattleGetPartPosition(g_MagicTarget, g_BattleModels[g_MagicTarget].boneIndices[0], &effect->pos);
            effect->pos.vy = g_BattleModels[g_MagicTarget].rootTrans.vy;
            BattleAkaoCommand(AKAO_PLAY_SOUND, BattleEntityGetStereoPan(g_MagicTargets), RAISE_SOUND);
        }
        effect->angle = g_BattleModels[g_MagicTarget].rootRot.vy;
        effect->size = 700;
        effect->growth = 0;
    } else {
        effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateRaise)];
        BattleEntityGetCenter(g_MagicTargets, &effect->pos);
        effect->pos.vy = g_BattleModels[g_MagicCaster].rootTrans.vy;
        effect->angle = g_BattleModels[g_MagicCaster].rootRot.vy;
        effect->size = 1400;
        effect->growth = 1;
        BattleAkaoCommand(AKAO_PLAY_SOUND, BattleEntityGetStereoPan(g_MagicTargets), RAISE_SOUND);
    }
    BattleEffectRegister(MagicFadeOthers);
}

void MagicStartRaise(s32 targets, s32 caster) {
    g_MagicPageTask = &g_BattleEffectSlots[BattleEffectRegister(MagicSelectPage)].startFrame;
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    BattleEffectRegister(MagicBeginRaise);
    g_MagicTargets = targets;
    g_MagicCaster = caster;
}
