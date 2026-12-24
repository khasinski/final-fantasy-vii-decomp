//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

// Moonlight gathers around every target: two rings and a fountain of swirls.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of what stands still: .vx is the size
    s16 target;       // of a mote: its size
    s16 pad16[5];
} MagicMoonEffect;

typedef struct {
    s16 used;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 pad14;
    s16 size;
} MagicSwirl;

#define SWIRL_COUNT 100
#define SWIRL_FRAMES 15
#define FOUNTAIN_FRAMES 19 // new swirls come up to here
#define RING_FADE_FRAME 22
#define RING_FRAMES 30
#define HIT_FRAME 35
#define ATTACK_FRAMES 40

extern MagicMoonEffect g_BattleEffectSlots[];
extern s32 g_MagicInnerRing[];
extern s32 g_MagicOuterRing[];
extern SpriteRenderDesc g_MagicSwirlSprite;
extern SpriteRenderDesc g_MagicMote;
extern s32 g_MagicTargetMask;
extern MagicSwirl g_MagicSwirls[10][SWIRL_COUNT];

void MagicUpdateSwirls(void) {
    MagicMoonEffect* effect = CURRENT_EFFECT;
    MagicSwirl* swirls = g_MagicSwirls[effect->target];
    s32 angle;
    s32 distance;
    s32 size;
    s32 i;
    s32 j;

    for (i = 0; i < SWIRL_COUNT; i++) {
        if (swirls[i].used) {
            g_MagicSwirlSprite.frameIndex = swirls[i].frame;
            BattleSetBillboardMatrix(&swirls[i].pos, swirls[i].size, -(swirls[i].size >> 3));
            g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicSwirlSprite, g_cDb->ot, 12, g_MagicPrimBuffer);
            if (!g_BattlePaused) {
                swirls[i].pos.vx += swirls[i].velocity.vx;
                swirls[i].pos.vy += swirls[i].velocity.vy;
                swirls[i].pos.vz += swirls[i].velocity.vz;
                swirls[i].velocity.vx -= swirls[i].velocity.vx >> 3;
                swirls[i].velocity.vz -= swirls[i].velocity.vz >> 3;
                if (swirls[i].frame >= SWIRL_FRAMES) {
                    swirls[i].used = 0;
                }
                swirls[i].frame++;
            }
        }
    }
    if (g_BattlePaused) {
        return;
    }
    if (effect->frame >= 35) {
        effect->startFrame = EFFECT_DONE;
    }
    if (effect->frame < FOUNTAIN_FRAMES) {
        size = 0xDC0;
        for (i = 0; i < 5; i++) {
            for (j = 0; j < SWIRL_COUNT; j++) {
                if (!swirls[j].used) {
                    break;
                }
            }
            if (j >= SWIRL_COUNT) {
                break;
            }
            swirls[j].used = 1;
            swirls[j].frame = 0;
            angle = rand() % 4096;
            distance = effect->velocity.vx / 3 * 2 + rand() % 100;
            swirls[j].pos.vx = effect->pos.vx + ((rcos(angle) * distance) >> 12);
            swirls[j].pos.vy = effect->pos.vy;
            swirls[j].pos.vz = effect->pos.vz + ((rsin(angle) * distance) >> 12);
            distance = rand() % 90 + 90;
            swirls[j].velocity.vx = (rcos(angle) * distance) >> 12;
            swirls[j].velocity.vy = -(rand() % 10 + 20);
            swirls[j].velocity.vz = (rsin(angle) * distance) >> 12;
            angle = rand() % 2816 + 0xE00;
            swirls[j].size = (size * angle) >> 12;
        }
    }
    effect->frame++;
}

// Nothing in this effect registers it.
void MagicDrawMote(void) {
    MagicMoonEffect* effect = CURRENT_EFFECT;
    u8 grey;

    g_MagicMote.frameIndex = effect->frame;
    if (effect->frame >= 7) {
        grey = 0x60 - (effect->frame - 7) * 12;
    } else {
        grey = 0x60;
    }
    g_MagicMote.color.r = g_MagicMote.color.g = g_MagicMote.color.b = grey;
    BattleSetBillboardMatrix(&effect->pos, effect->target, -(effect->target >> 3));
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicMote, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 15) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        effect->velocity.vx -= effect->velocity.vx >> 3;
        effect->velocity.vz -= effect->velocity.vz >> 3;
        effect->frame++;
    }
}

void MagicDrawInnerRing(void) {
    MagicMoonEffect* effect = CURRENT_EFFECT;
    SVECTOR rotation;
    MATRIX matrix;
    VECTOR scale;
    s16 picture;
    ModelRenderDesc* model;

    rotation.vx = 0;
    rotation.vy = 0;
    rotation.vz = 0;
    RotMatrix(&rotation, &matrix);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    scale.vx = scale.vy = scale.vz = effect->velocity.vx;
    ScaleMatrix(&matrix, &scale);
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    model = SCRATCH_MODEL;
    picture = effect->frame;
    model->model = g_MagicInnerRing;
    SCRATCH_MODEL->flags = MODEL_NO_CULL | MODEL_SEMI_TRANS;
    SCRATCH_MODEL->color = 0x80;
    SCRATCH_MODEL->clut = 0;
    picture &= 3;
    SCRATCH_MODEL->uvOffset = (picture & 1) << 7;
    SCRATCH_MODEL->tpage = (picture >> 1) | BLEND_ADD;
    if (effect->frame < 8) {
        SCRATCH_MODEL->color = effect->frame * 16;
    } else if (effect->frame >= RING_FADE_FRAME) {
        SCRATCH_MODEL->color = 0x80 - (effect->frame - RING_FADE_FRAME) * 16;
    }
    g_MagicPrimBuffer = BattleModelAddPrims(model, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= RING_FRAMES) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

void MagicDrawOuterRing(void) {
    MagicMoonEffect* effect = CURRENT_EFFECT;
    SVECTOR rotation;
    MATRIX matrix;
    VECTOR scale;
    s32 picture;
    ModelRenderDesc* model;

    rotation.vx = 0;
    rotation.vy = 0;
    rotation.vz = 0;
    RotMatrix(&rotation, &matrix);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    scale.vx = scale.vy = scale.vz = effect->velocity.vx;
    ScaleMatrix(&matrix, &scale);
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    model = SCRATCH_MODEL;
    picture = effect->frame;
    model->model = g_MagicOuterRing;
    SCRATCH_MODEL->flags = MODEL_NO_CULL | MODEL_SEMI_TRANS;
    SCRATCH_MODEL->color = 0x80;
    SCRATCH_MODEL->clut = 0;
    picture += 2;
    SCRATCH_MODEL->uvOffset = (picture & 1) << 7;
    SCRATCH_MODEL->tpage = ((picture & 2) >> 1) | BLEND_ADD;
    if (effect->frame < 8) {
        SCRATCH_MODEL->color = effect->frame * 16;
    } else if (effect->frame >= RING_FADE_FRAME) {
        SCRATCH_MODEL->color = 0x80 - (effect->frame - RING_FADE_FRAME) * 16;
    }
    g_MagicPrimBuffer = BattleModelAddPrims(model, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= RING_FRAMES) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

void MagicUpdateMoonlight(void) {
    MagicMoonEffect* effect;
    MagicMoonEffect* child;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    effect = CURRENT_EFFECT;
    if (effect->frame == 1) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawInnerRing)];
        child->pos = effect->pos;
        child->velocity.vx = (effect->velocity.vx << 13) / 750;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawOuterRing)];
        child->pos = effect->pos;
        child->velocity.vx = (effect->velocity.vx << 13) / 350;
    }
    if (effect->frame == 1) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateSwirls)];
        child->pos = effect->pos;
        child->velocity.vx = effect->velocity.vx;
        child->target = effect->target;
        for (i = 0; i < SWIRL_COUNT; i++) {
            g_MagicSwirls[effect->target][i].used = 0;
        }
    }
    if (effect->frame >= ATTACK_FRAMES) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

void MagicBeginAnimation(void) {
    MagicMoonEffect* effect;
    MagicMoonEffect* child;
    s32 fade;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    effect = CURRENT_EFFECT;
    if (effect->frame == 0) {
        for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
            if ((1 << i) & g_MagicTargetMask) {
                child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateMoonlight)];
                BattleGetPartPosition(i, g_BattleModels[i].boneIndices[0], &child->pos);
                child->pos.vy = 0;
                child->velocity.vx = g_BattleModels[i].collisionRadius + 300;
                child->target = i;
            }
        }
        BattleAkaoCommand(AKAO_PLAY_SOUND, BattleEntityGetStereoPan(g_MagicTargetMask), 0x182);
    }
    if (effect->frame < 8) {
        g_BattleStageTint.color.r = 0x48;
        g_BattleStageTint.color.g = 0x40;
        g_BattleStageTint.color.b = 0;
        fade = effect->frame << 8;
    } else if (effect->frame < 32) {
        fade = 0x800;
    } else {
        fade = 0x800 - ((effect->frame - 32) << 8);
    }
    if (effect->frame == HIT_FRAME) {
        for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
            if ((1 << i) & g_MagicTargetMask) {
                BattleQueueTargetImpact(i);
            }
        }
    }
    if (effect->frame >= ATTACK_FRAMES) {
        fade = 0;
        g_BattleStageTint.color.r = g_BattleStageTint.color.g = 0;
        effect->startFrame = EFFECT_DONE;
        BattleAkaoCommand(AKAO_PLAY_SOUND, BattleEntityGetStereoPan(g_MagicTargetMask), 0);
    }
    g_BattleStageTint.level = fade;
    effect->frame++;
}
