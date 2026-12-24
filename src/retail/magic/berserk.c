//! PSYQ=3.3 CC1=2.6.3
#include "berserk.h"
#include "effect_data.h"

#define FLAME_FRAMES 22
#define FACE_FRAMES 17
#define FADE_FRAME 12 // of the flame and the face
#define STEAM_FRAMES 14
#define STEAM_SPAWN_FRAMES 8

extern ModelRenderDesc g_MagicFlame;
extern SVECTOR g_MagicFlameRotation;
extern u8 g_MagicPages[2][0xF000];
extern u_long g_MagicTexture[]; // the sprites follow the picture

s32 BattleCountSetBits(s32 mask);
void MagicSpawnRage(s32 target, s32 caster);

// A flame that turns around the target.
void MagicDrawFlame(void) {
    MagicBerserkEffect* effect = CURRENT_EFFECT;
    MATRIX matrix;
    VECTOR scale;
    SVECTOR unused[5]; // the original reserves this space
    s32 picture;

    picture = effect->frame & 3;
    g_MagicFlame.uvOffset = (picture & 1) << 7;
    g_MagicFlame.tpage = (picture >> 1) | 0x20;
    g_MagicFlameRotation.vy = (effect->frame * 80) & 0xFFF;
    if (effect->frame < FADE_IN_FRAMES) {
        // A phase of no frames: never reached, but the original has the division by zero.
        scale.vx = scale.vy = scale.vz = (effect->frame << 12) / FADE_IN_FRAMES;
    } else {
        scale.vx = scale.vy = scale.vz = 0x1000;
    }
    if (effect->frame < FADE_FRAME) {
        g_MagicFlame.color = 0x80;
    } else {
        g_MagicFlame.color = 0x80 - ((effect->frame - FADE_FRAME) << 7) / (FLAME_FRAMES - FADE_FRAME);
    }
    SetFarColor(0, 0, 0);
    RotMatrixYXZ(&g_MagicFlameRotation, &matrix);
    ScaleMatrix(&matrix, &scale);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicFlame, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame >= FLAME_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawFace(void) {
    SpriteRenderDesc sprite = {(SpriteAnim*)&g_MagicTexture[0x8205], {0x80, 0x80, 0x80, SPRITE_POLY_TRANS}, 0, 0};
    MagicBerserkEffect* effect = CURRENT_EFFECT;

    sprite.frameIndex = effect->frame & 3;
    if (effect->frame < FADE_FRAME) {
        sprite.color.r = sprite.color.g = sprite.color.b = 0x80;
    } else {
        sprite.color.r = sprite.color.g = sprite.color.b =
            0x80 - ((effect->frame - FADE_FRAME) << 7) / (FACE_FRAMES - FADE_FRAME);
    }
    BattleSetBillboardMatrix(&effect->pos, 0x2500, effect->depth);
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&sprite, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame >= FACE_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// Leaves the feet of the target in every direction and rises.
void MagicDrawSteam(void) {
    SpriteRenderDesc sprite = {(SpriteAnim*)&g_MagicTexture[0x825B], {0x80, 0x80, 0x80, SPRITE_POLY_TRANS}, 0, 0};
    MagicBerserkEffect* effect = CURRENT_EFFECT;

    sprite.frameIndex = effect->frame;
    BattleSetBillboardMatrix(&effect->pos, 0x1500, 0);
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&sprite, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        effect->velocity.vy -= 8;
        if (++effect->frame >= STEAM_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicUpdateRage(void) {
    MagicBerserkEffect* effect = CURRENT_EFFECT;
    MagicBerserkEffect* child;
    s32 angle;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawFlame)];
        child->pos = effect->pos;
        child->pos.vy = 0;
    }
    if (effect->frame == 0) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawFace)];
        child->pos = effect->pos;
        child->depth = -g_BattleModels[effect->target].collisionRadius;
    }
    if (effect->frame >= 0 && effect->frame < STEAM_SPAWN_FRAMES) {
        for (i = 0; i < 3; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSteam)];
            child->pos = effect->pos;
            child->pos.vy = 0;
            angle = rand() & 0xFFF;
            child->pos.vx += (rsin(angle) * 250) >> 12;
            child->pos.vz += (rcos(angle) * 250) >> 12;
            child->velocity.vx = (rsin(angle) * 70) >> 12;
            child->velocity.vz = (rcos(angle) * 70) >> 12;
            child->velocity.vy = 0;
        }
    }
    if (effect->frame == STEAM_SPAWN_FRAMES) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

void MagicSpawnRage(s32 target, s32 caster) {
    MagicBerserkEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateRage)];

    effect->target = target;
    effect->caster = caster;
    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &effect->pos);
    BattleQueueTargetImpact(target);
    BattleAkaoCommand(AKAO_PLAY_SOUND, BattlePositionToStereoPan(&g_BattleModels[target].rootTrans), 0x42);
}

void MagicFlipPage(void) {
    MagicBerserkEffect* effect = CURRENT_EFFECT;

    g_MagicPrimBuffer = g_MagicPages[effect->frame];
    effect->frame ^= 1;
    if (g_BattleEffectCount < 2) {
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicStart(s32 targets, s32 caster) {
    s32 step = 0;

    if (BattleCountSetBits(targets) >= 4) {
        step = 8;
    }
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    BattleEffectRegister(MagicFlipPage);
    MagicAnimationRegister(targets, caster, step, MagicSpawnRage);
}
