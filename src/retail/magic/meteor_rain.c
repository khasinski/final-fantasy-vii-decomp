//! PSYQ=3.3 CC1=2.6.3
#include "meteor_rain.h"
#include "wrap_cylinder.h"
#include "attack_target.h"

#define BLAST_COUNT 64
#define RAIN_COUNT 8

// Of the attack
#define PILLAR_FRAME 1
#define GLINT_FRAME 25
#define GATHER_FRAME 28
#define RAIN_FRAME 40
#define FIRST_HIT_FRAME 50 // from here one target is hit in every frame that three divides
#define LIGHTEN_FRAME 67
#define ATTACK_FRAMES 75

#define WRAP ((WrapWork*)0x1F800000)

extern s32 g_MagicRingModel[];
extern s32 g_MagicBackRingModel[];
extern s32 g_MagicShockModel[];
extern s32 g_MagicGatherModel[];
extern s32 g_MagicPillarModel[];
extern SpriteRenderDesc g_MagicBlastSprite;
extern BattleSpriteDesc g_MagicGlint;
extern s32 g_MagicTargets;
extern SVECTOR g_MagicSource; // pad: size of the caster
extern MagicSprayParticle g_MagicBlasts[][BLAST_COUNT];

// Smaller explosions all over the place a meteor fell on.
void MagicUpdateBlasts(void) {
    MagicMeteorEffect* effect = CURRENT_EFFECT;
    MagicSprayParticle* blasts = g_MagicBlasts[effect->index];
    s32 size;
    s32 n;
    s32 i;

    for (i = 0; i < BLAST_COUNT; i++) {
        if (blasts[i].active) {
            g_MagicBlastSprite.frameIndex = blasts[i].frame;
            BattleSetBillboardMatrix(&blasts[i].pos, blasts[i].size, -(blasts[i].size >> 3));
            g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicBlastSprite, g_cDb->ot, 12, g_MagicPrimBuffer);
            if (!g_BattlePaused) {
                if (blasts[i].frame >= 7) {
                    blasts[i].active = 0;
                }
                blasts[i].frame++;
            }
        }
    }
    if (!g_BattlePaused) {
        if (effect->frame >= 16) {
            effect->startFrame = EFFECT_DONE;
        }
        if (effect->frame < 6) {
            size = effect->size;
            for (i = 0; i < 2; i++) {
                for (n = 0; n < BLAST_COUNT; n++) {
                    if (!blasts[n].active) {
                        break;
                    }
                }
                if (n >= BLAST_COUNT) {
                    break;
                }
                blasts[n].active = 1;
                blasts[n].frame = 0;
                blasts[n].pos.vx = effect->pos.vx + (rand() % (size * 2) - size);
                blasts[n].pos.vy = effect->pos.vy - rand() % size;
                blasts[n].pos.vz = effect->pos.vz + (rand() % (size * 2) - size);
                blasts[n].size = rand() % 2048 + 0x2000;
            }
        }
        effect->frame++;
    }
}

// A ring that turns and grows, both slower and slower, then fades.
#define DRAW_RING(function, ringModel)                                                                                 \
    void function(void) {                                                                                              \
        MagicMeteorRing* effect = (MagicMeteorRing*)CURRENT_EFFECT;                                                    \
        SVECTOR rotation;                                                                                              \
        MATRIX matrix;                                                                                                 \
        VECTOR scale;                                                                                                  \
                                                                                                                       \
        rotation.vx = 0;                                                                                               \
        rotation.vy = effect->yaw;                                                                                     \
        rotation.vz = 0;                                                                                               \
        RotMatrix(&rotation, &matrix);                                                                                 \
        matrix.t[0] = effect->pos.vx;                                                                                  \
        matrix.t[1] = effect->pos.vy;                                                                                  \
        matrix.t[2] = effect->pos.vz;                                                                                  \
        scale.vx = scale.vy = scale.vz = effect->size;                                                                 \
        ScaleMatrix(&matrix, &scale);                                                                                  \
        CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);                                                            \
        SetRotMatrix(&matrix);                                                                                         \
        SetTransMatrix(&matrix);                                                                                       \
        SCRATCH_MODEL->model = ringModel;                                                                              \
        SCRATCH_MODEL->flags = MODEL_SEMI_TRANS;                                                                       \
        SCRATCH_MODEL->color = 128;                                                                                    \
        SCRATCH_MODEL->uvOffset = 0;                                                                                   \
        SCRATCH_MODEL->tpage = BLEND_ADD;                                                                              \
        SCRATCH_MODEL->clut = 0;                                                                                       \
        if (effect->frame >= 8) {                                                                                      \
            SCRATCH_MODEL->color = 128 - (effect->frame - 8) * 16;                                                     \
        }                                                                                                              \
        g_MagicPrimBuffer = BattleModelAddPrims(SCRATCH_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);                      \
        if (effect->frame >= 16) {                                                                                     \
            effect->startFrame = EFFECT_DONE;                                                                          \
        }                                                                                                              \
        if (!g_BattlePaused) {                                                                                         \
            effect->yaw += effect->spin;                                                                               \
            effect->spin -= effect->spin / 5;                                                                          \
            effect->size += effect->growth;                                                                            \
            effect->growth -= effect->growth >> 2;                                                                     \
            effect->frame++;                                                                                           \
        }                                                                                                              \
    }

DRAW_RING(MagicDrawRing, g_MagicRingModel)
DRAW_RING(MagicDrawBackRing, g_MagicBackRingModel)

void MagicDrawShock(void) {
    MagicMeteorRing* effect = (MagicMeteorRing*)CURRENT_EFFECT;
    SVECTOR rotation;
    MATRIX matrix;
    VECTOR scale;

    rotation.vx = 0;
    rotation.vy = 0;
    rotation.vz = 0;
    RotMatrix(&rotation, &matrix);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    scale.vx = scale.vy = scale.vz = effect->size;
    ScaleMatrix(&matrix, &scale);
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    SCRATCH_MODEL->model = g_MagicShockModel;
    SCRATCH_MODEL->flags = MODEL_DEPTH_CUE | MODEL_SEMI_TRANS;
    SCRATCH_MODEL->uvOffset = 0;
    SCRATCH_MODEL->color = 0;
    SCRATCH_MODEL->tpage = 0;
    SCRATCH_MODEL->clut = 0;
    if (effect->frame >= 4) {
        SCRATCH_MODEL->color = (effect->frame - 4) * 512;
    }
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(SCRATCH_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 12) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->size += effect->growth;
        effect->frame++;
    }
}

// Light drawn into the caster.
void MagicDrawGather(void) {
    MagicMeteorEffect* effect = CURRENT_EFFECT;
    SVECTOR unused[7]; // the original reserves this space
    ModelRenderDesc* model = SCRATCH_MODEL;

    BattleSetBillboardMatrix(&effect->pos, effect->size, -576);
    model->model = g_MagicGatherModel;
    SCRATCH_MODEL->flags = MODEL_DEPTH_CUE | MODEL_SEMI_TRANS;
    SCRATCH_MODEL->uvOffset = 0;
    SCRATCH_MODEL->color = 0;
    SCRATCH_MODEL->tpage = 0;
    SCRATCH_MODEL->clut = 0;
    if (effect->frame < 6) {
        SCRATCH_MODEL->color = 0x1000 - effect->frame * 682;
    } else if (effect->frame >= 17) {
        SCRATCH_MODEL->color = (effect->frame - 17) * 409;
    } else {
        SCRATCH_MODEL->color = 0;
    }
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(model, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 27) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        if (effect->frame < 8) {
            effect->size -= effect->growth;
        }
        effect->frame++;
    }
}

void MagicDrawPillar(void) {
    MagicMeteorRing* effect = (MagicMeteorRing*)CURRENT_EFFECT;
    SVECTOR rotation;
    MATRIX matrix;
    VECTOR scale;
    u16 level;

    rotation.vx = 0;
    rotation.vy = effect->yaw;
    rotation.vz = 0;
    RotMatrix(&rotation, &matrix);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    scale.vx = scale.vz = effect->width;
    scale.vy = effect->height;
    ScaleMatrix(&matrix, &scale);
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    SCRATCH_MODEL->model = g_MagicPillarModel;
    SCRATCH_MODEL->flags = MODEL_NO_CULL | MODEL_SEMI_TRANS;
    SCRATCH_MODEL->uvOffset = 0;
    level = 128;
    SCRATCH_MODEL->color = level;
    SCRATCH_MODEL->tpage = BLEND_ADD;
    SCRATCH_MODEL->clut = 0;
    if (effect->frame >= 12) {
        SCRATCH_MODEL->color = level - (effect->frame - 12) * 16;
    }
    g_MagicPrimBuffer = BattleModelAddPrims(SCRATCH_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 20) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->yaw += effect->spin;
        effect->spin -= effect->spin >> 6;
        effect->width += effect->widthGrowth;
        if (effect->frame < 9) {
            effect->height += effect->heightGrowth;
        }
        effect->frame++;
    }
}

void MagicDrawGlint(void) {
    MagicMeteorEffect* effect = CURRENT_EFFECT;

    g_MagicGlint.u = effect->frame * 32;
    BattleSetBillboardMatrix(&effect->pos, effect->size, -(effect->size >> 3));
    g_MagicPrimBuffer = BattleEffectSpriteAdd(&g_MagicGlint, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 7) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->pos.vy += effect->growth;
        effect->growth -= effect->growth >> 4;
        effect->frame++;
    }
}

// One meteor, from the caster's light down to its own spot.
void MagicUpdateMeteor(void) {
    MagicMeteorEffect* effect;
    MagicMeteorEffect* meteor;
    MagicMeteorRing* ring;
    s32 radius;

    if (g_BattlePaused) {
        return;
    }
    effect = CURRENT_EFFECT;
    if (effect->index < effect->pos.pad) {
        effect->index++;
        return;
    }
    if (effect->frame == 0) {
        meteor = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawMeteor)];
        meteor->pos = g_MagicSource;
        meteor->velocity.vx = (effect->pos.vx - meteor->pos.vx) / FLIGHT_FRAMES;
        meteor->velocity.vy = (effect->pos.vy - meteor->pos.vy) / FLIGHT_FRAMES;
        meteor->velocity.vz = (effect->pos.vz - meteor->pos.vz) / FLIGHT_FRAMES;
        meteor->index = effect->size;
    }
    if (effect->frame == FLIGHT_FRAMES - 1) {
        radius = effect->size * 700 / METEOR_SIZE;
        radius += radius >> 1;
        ring = (MagicMeteorRing*)&g_BattleEffectSlots[BattleEffectRegister(MagicDrawRing)];
        ring->pos = effect->pos;
        ring->yaw = rand() % 4096;
        ring->spin = rand() % 240 + 300;
        ring->size = 0;
        ring->growth = (radius << 12) / 1200;
        ring = (MagicMeteorRing*)&g_BattleEffectSlots[BattleEffectRegister(MagicDrawBackRing)];
        ring->pos = effect->pos;
        ring->yaw = rand() % 4096;
        ring->spin = -(rand() % 240 + 300);
        ring->size = 0;
        ring->growth = (radius << 12) / 1200;
        ring = (MagicMeteorRing*)&g_BattleEffectSlots[BattleEffectRegister(MagicDrawShock)];
        ring->pos = effect->pos;
        ring->size = ring->growth = (radius << 12) / 2100;
        BattleAkaoCommand(AKAO_PLAY_SOUND, BattlePositionToStereoPan(&effect->pos), SFX_RAGE_BOMBER);
    }
    if (effect->frame == 7) {
        ring = (MagicMeteorRing*)&g_BattleEffectSlots[BattleEffectRegister(MagicUpdateBlasts)];
        ring->pos = effect->pos;
        ring->size = effect->size / 2;
        ((MagicMeteorEffect*)ring)->index = effect->velocity.vx;
    }
    if (effect->frame >= effect->velocity.vx * 3 + 20) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

void MagicUpdateMeteorRain(void) {
    MagicMeteorEffect* effect;
    MagicMeteorRing* child;
    BattleEvent* event;
    s32 target;
    s32 radius;
    s32 i; // or the size of the caster, or the target hit now
    s32 fade;

    if (g_BattlePaused) {
        return;
    }
    effect = CURRENT_EFFECT;
    if (effect->frame == PILLAR_FRAME) {
        i = g_MagicSource.pad + 288;
        child = (MagicMeteorRing*)&g_BattleEffectSlots[BattleEffectRegister(MagicDrawPillar)];
        child->pos = g_MagicSource;
        child->pos.vy = 0;
        child->yaw = 0;
        child->spin = -288;
        child->width = (i << 12) / 750;
        child->widthGrowth = (s16)((i << 12) / 750) / 9;
        child->height = 0;
        child->heightGrowth = (s16)(child->width / 9) * 2;
        BattleAkaoCommand(AKAO_PLAY_SOUND, BattlePositionToStereoPan(&effect->pos), 0x21B);
    }
    if (effect->frame == GLINT_FRAME) {
        BattleGetPartPosition(g_MagicCaster, FIRST_BONE(g_MagicCaster), &g_MagicSource);
        for (i = 0; i < 8; i++) {
            child = (MagicMeteorRing*)&g_BattleEffectSlots[BattleEffectRegister(MagicDrawGlint)];
            child->pos = g_MagicSource;
            child->pos.vx += rand() % 400 - 200;
            child->pos.vz += rand() % 400 - 200;
            g_MagicSource.vy += rand() % 60 + 150 + i * 4;
            child->size = 0x2000 - (i << 9);
            child->growth = rand() % 30 + (s16)(i + 80);
        }
        BattleAkaoCommand(AKAO_PLAY_SLOT1, BattlePositionToStereoPan(&effect->pos), 0x30);
    }
    if (effect->frame == GATHER_FRAME) {
        i = g_MagicSource.pad + 576;
        child = (MagicMeteorRing*)&g_BattleEffectSlots[BattleEffectRegister(MagicDrawGather)];
        BattleGetPartPosition(g_MagicCaster, FIRST_BONE(g_MagicCaster), &child->pos);
        target = i * 8;
        child->size = (target << 12) / 1000;
        child->growth = ((target - i) << 12) / 8000;
        BattleAkaoCommand(AKAO_PLAY_SOUND, BattlePositionToStereoPan(&effect->pos), 0x188);
    }
    if (effect->frame == RAIN_FRAME) {
        BattleGetPartPosition(g_MagicCaster, FIRST_BONE(g_MagicCaster), &g_MagicSource);
        for (i = 0; i < RAIN_COUNT; i++) {
            target = g_BattleTargetSlots[i];
            if (target == TARGET_LIST_END) {
                break;
            }
            child = (MagicMeteorRing*)&g_BattleEffectSlots[BattleEffectRegister(MagicUpdateMeteor)];
            BattleGetPartPosition(target, FIRST_BONE(target), &child->pos);
            radius = g_BattleModels[target].collisionRadius + 288;
            if (radius > MAX_UNIT_RADIUS) {
                radius = MAX_UNIT_RADIUS;
            }
            child->pos.vx += rand() % (radius * 2) - radius;
            child->pos.vy = 0;
            child->pos.vz += rand() % (radius * 2) - radius;
            child->pos.pad = rand() % 9 + (i >> 1) + 1;
            child->yaw = i;       // MagicUpdateMeteor reads as velocity.vx (blast slot index)
            child->spin = target; // MagicUpdateMeteor does not read velocity.vy
            child->size = rand() % 768 + 1280;
            child->wait = 0;      // MagicUpdateMeteor reads as index (unused)
        }
    }
    if (effect->frame < 16) {
        g_BattleStageTint.color.r = 0x54;
        g_BattleStageTint.color.g = 0x1C;
        g_BattleStageTint.color.b = 4;
        fade = effect->frame * 144;
    } else if (effect->frame < LIGHTEN_FRAME) {
        fade = 0x900;
    } else {
        fade = 0x900 - (effect->frame - LIGHTEN_FRAME) * 288;
    }
    if (effect->frame >= FIRST_HIT_FRAME && (s16)(effect->frame % 3) == 0) {
        i = g_BattleTargetSlots[effect->index];
        if (i != TARGET_LIST_END) {
            event = BattleEventQueuePush(BATTLE_EVENT_TARGET_SEQUENCE);
            event->target = i;
            event->u.hit = effect->index;
            effect->index++;
        }
    }
    if (effect->frame >= ATTACK_FRAMES) {
        fade = 0;
        effect->startFrame = EFFECT_DONE;
    }
    g_BattleStageTint.level = fade;
    effect->frame++;
}

void MagicBeginAnimation(void) {
    SVECTOR unused; // the original reserves this space

    CURRENT_EFFECT->startFrame = EFFECT_DONE;
    BattleGetPartPosition(g_MagicCaster, FIRST_BONE(g_MagicCaster), &g_MagicSource);
    g_MagicSource.pad = g_BattleModels[g_MagicCaster].collisionRadius;
    g_BattleEffectSlots[BattleEffectRegister(MagicUpdateMeteorRain)].index = 0;
    WRAP->model = g_MagicPillarModel;
    MagicWrapPillar(WRAP);
}

void MagicStart(s32 targets, s32 caster) {
    START_PAGE_TASK();
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    BattleEffectRegister(MagicBeginAnimation);
    g_MagicTargets = targets;
    g_MagicCaster = caster;
}
