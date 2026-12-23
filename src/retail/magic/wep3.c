//! PSYQ=3.3 CC1=2.7.2
// Rays and rings burst from the weapon, then orbs fly from it to the targets, leave trails and flash.
#include "wep3.h"

extern SpriteRenderDesc g_MagicFlash;
extern SpriteRenderDesc g_MagicOrb;
extern SpriteRenderDesc g_MagicRay;
extern SpriteRenderDesc g_MagicSpark;
extern s32 g_MagicGlowModel[];
extern s32 g_MagicWaveModel[];
extern s32 g_MagicRingModel[];
extern VECTOR g_MagicForward;
extern VECTOR g_MagicUp;
extern MagicOrbTrail g_MagicTrails[TRAIL_COUNT];
extern SVECTOR g_MagicTrailPoints[TRAIL_COUNT][TRAIL_POINTS];

// The glow at the weapon when it fires
void MagicDrawGlow(void) {
    MagicWeaponEffect* effect = CURRENT_EFFECT;
    SVECTOR unused; // the original reserves this space
    MATRIX unusedToo[2]; // the original reserves this space

    BattleSetBillboardMatrix(&effect->pos, effect->size, -(effect->size >> 4));
    SCRATCH_MODEL->model = g_MagicGlowModel;
    SCRATCH_MODEL->flags = MODEL_DEPTH_CUE | MODEL_SEMI_TRANS;
    SCRATCH_MODEL->uvOffset = 0;
    SCRATCH_MODEL->color = 0;
    SCRATCH_MODEL->tpage = 0;
    SCRATCH_MODEL->clut = 0;
    if (effect->frame > 0) {
        SCRATCH_MODEL->color = (effect->frame - 1) * 0x333;
    }
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(SCRATCH_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 6) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->size += effect->growth;
        if (effect->size > 0x7000) {
            effect->size = 0x7000;
        }
        effect->growth += effect->growth >> 3;
        effect->frame++;
    }
}

// A flash at the target, some frames after its orb has arrived
void MagicDrawFlash(void) {
    MagicWeaponEffect* effect = CURRENT_EFFECT;

    if (effect->delay > 0) {
        if (!g_BattlePaused) {
            effect->delay--;
        }
        return;
    }
    g_MagicFlash.frameIndex = effect->frame;
    BattleSetBillboardMatrix(&effect->pos, effect->size, -(effect->size >> 3));
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicFlash, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 15) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

// The trail grows from its oldest point to the orb.
void MagicDrawOrb(void) {
    s32 size = 0xC80;
    s32 i = 0;
    MagicWeaponEffect* effect = CURRENT_EFFECT;
    MagicOrbTrail* trail = &g_MagicTrails[effect->trail];
    SVECTOR* points = g_MagicTrailPoints[effect->trail];
    s32 index = trail->read;
    SVECTOR unused[2]; // the original reserves this space

    for (; i < trail->count; i++) {
        if (index >= trail->length) {
            index = 0;
        }
        BattleSetBillboardMatrix(trail->points[index], (s16)size, -(size >> 4));
        g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicOrb, g_cDb->ot, 12, g_MagicPrimBuffer);
        index++;
        size += size / 3;
    }
    if (effect->frame >= 11) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        points[trail->write] = effect->pos;
        MagicTrailPush(trail, &points[trail->write]);
        if (effect->frame < 8) {
            effect->pos.vx += effect->velocity.vx;
            effect->pos.vy += effect->velocity.vy;
            effect->pos.vz += effect->velocity.vz;
        }
        effect->frame++;
    }
}

// A wave that leaves the weapon in the direction of the targets
void MagicDrawWave(void) {
    MagicWeaponEffect* effect = CURRENT_EFFECT;
    SVECTOR unused; // the original reserves this space
    MATRIX matrix;
    VECTOR scale;
    VECTOR axis;

    MagicRotateAboutAxis(MagicGetRotationAxis(&g_MagicForward, &g_MagicDirection, &axis), &matrix, &axis);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    scale.vx = scale.vy = scale.vz = effect->size;
    ScaleMatrix(&matrix, &scale);
    CompMatrix(&g_BattleWorldView, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    SCRATCH_MODEL->model = g_MagicWaveModel;
    SCRATCH_MODEL->flags = MODEL_DEPTH_CUE | MODEL_NO_CULL | MODEL_SEMI_TRANS;
    SCRATCH_MODEL->uvOffset = 0;
    SCRATCH_MODEL->color = 0;
    SCRATCH_MODEL->tpage = 0;
    SCRATCH_MODEL->clut = 0;
    if (effect->frame >= 4) {
        SCRATCH_MODEL->color = (effect->frame - 4) * 0x2AA;
    }
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(SCRATCH_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 10) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->size += effect->growth;
        effect->growth += effect->growth >> 4;
        effect->frame++;
    }
}

// A ray from the weapon: gets longer, wider and thin again.
void MagicDrawRay(void) {
    MagicRayEffect* effect = (MagicRayEffect*)CURRENT_EFFECT;
    MATRIX matrix;
    VECTOR scale;
    VECTOR direction;
    VECTOR axis;

    direction = effect->direction;
    MagicRotateAboutAxis(MagicGetRotationAxis(&g_MagicUp, &direction, &axis), &matrix, &axis);
    matrix.t[0] = g_MagicCasterPos.vx;
    matrix.t[1] = g_MagicCasterPos.vy;
    matrix.t[2] = g_MagicCasterPos.vz;
    scale.vx = scale.vz = effect->width;
    scale.vy = effect->length;
    ScaleMatrix(&matrix, &scale);
    CompMatrix(&g_BattleWorldView, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicRay, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 10) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        if (effect->frame < 5) {
            effect->width += effect->widthSpeed;
        } else {
            effect->width -= effect->widthSpeed;
            effect->widthSpeed += effect->widthSpeed >> 5;
            if (effect->width < 0) {
                effect->width = 0;
            }
        }
        effect->length += effect->lengthSpeed;
        effect->lengthSpeed += effect->lengthSpeed >> 5;
        if (effect->length > 0x7000) {
            effect->length = 0x7000;
        }
        effect->frame++;
    }
}

// A ring that tumbles around the weapon, grows and fades.
void MagicDrawRing(void) {
    MagicWeaponEffect* effect = CURRENT_EFFECT;
    SVECTOR rotation;
    MATRIX matrix;
    VECTOR scale;

    if (effect->delay > 0) {
        if (!g_BattlePaused) {
            effect->delay--;
        }
        return;
    }
    rotation.vx = effect->velocity.vx;
    rotation.vy = 0;
    rotation.vz = effect->velocity.vz;
    RotMatrix(&rotation, &matrix);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    scale.vx = scale.vy = scale.vz = effect->size;
    ScaleMatrix(&matrix, &scale);
    CompMatrix(&g_BattleWorldView, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    SCRATCH_MODEL->model = g_MagicRingModel;
    SCRATCH_MODEL->flags = MODEL_SEMI_TRANS;
    SCRATCH_MODEL->color = 0x80;
    SCRATCH_MODEL->uvOffset = 0;
    SCRATCH_MODEL->tpage = BLEND_ADD;
    SCRATCH_MODEL->clut = 0;
    if (effect->frame >= 36) {
        SCRATCH_MODEL->color = 0x80 - (effect->frame - 36) * 16;
    }
    g_MagicPrimBuffer = BattleModelAddPrims(SCRATCH_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 44) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->velocity.vx += effect->velocity.vy;
        effect->velocity.vz += effect->velocity.pad;
        effect->velocity.vy--;
        if (effect->velocity.vy <= 0) {
            effect->velocity.vy = 1;
        }
        effect->velocity.pad--;
        if (effect->velocity.pad <= 0) {
            effect->velocity.pad = 1;
        }
        if (effect->frame < effect->growFrames) {
            effect->size += effect->growth;
        }
        effect->frame++;
    }
}

// A spark that rises around the weapon
void MagicDrawSpark(void) {
    MagicWeaponEffect* effect = CURRENT_EFFECT;
    u8 level;

    if (effect->frame >= 10) {
        level = 0x80 - (effect->frame - 10) * 21;
    } else {
        level = 0x80;
    }
    g_MagicSpark.color.r = g_MagicSpark.color.g = g_MagicSpark.color.b = level;
    BattleSetBillboardMatrix(&effect->pos, effect->size, -(effect->size >> 3));
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicSpark, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 16) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        effect->velocity.vx -= effect->velocity.vx >> 3;
        effect->velocity.vy += effect->velocity.vy >> 3;
        effect->velocity.vz -= effect->velocity.vz >> 3;
        effect->frame++;
    }
}

// One shot: a wave, an orb and three flashes where it lands
void MagicUpdateOrb(void) {
    MagicWeaponEffect* effect;
    MagicWeaponEffect* orb;
    MagicWeaponEffect* child;
    s32 scale;
    s32 size;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    effect = CURRENT_EFFECT;
    if (effect->frame == 0) {
        if (!(effect->delay & 1)) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawWave)];
            child->pos = g_MagicCasterPos;
            child->size = child->growth = 0x61D;
        }
        orb = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawOrb)];
        orb->pos = g_MagicCasterPos;
        orb->velocity.vx = (effect->pos.vx - orb->pos.vx) / 8;
        orb->velocity.vy = (effect->pos.vy - orb->pos.vy) / 8;
        orb->velocity.vz = (effect->pos.vz - orb->pos.vz) / 8;
        orb->size = 0xC80;
        orb->trail = effect->delay;
        g_MagicTrails[orb->trail].write = g_MagicTrails[orb->trail].read = g_MagicTrails[orb->trail].count = 0;
        g_MagicTrails[orb->trail].length = 6;
        g_MagicTrails[orb->trail].last = -1;
        g_MagicTrailPoints[orb->trail][0] = orb->pos;
        MagicTrailPush(&g_MagicTrails[orb->trail], g_MagicTrailPoints[orb->trail]);
    }
    if (effect->frame == 11) {
        size = 0x30C0;
        for (i = 0; i < 3; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawFlash)];
            child->pos = effect->pos;
            child->pos.vx += 600 - rand() % 1200;
            child->pos.vy += 600 - rand() % 1200;
            child->pos.vz += 600 - rand() % 1200;
            scale = rand() % 2560 + 0xC00;
            child->size = (size * scale) >> 12;
            child->delay = rand() % 6;
        }
        effect->startFrame = EFFECT_DONE;
    }
    if (effect->frame >= 30) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

// More and more rays, then fewer again
void MagicUpdateRays(void) {
    MagicWeaponEffect* effect;
    MagicRayEffect* ray;
    s32 count;
    s32 size;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    effect = CURRENT_EFFECT;
    if (effect->frame < 13) {
        count = (effect->frame >> 2) + 1;
    } else {
        count = ((26 - effect->frame) >> 2) + 1;
    }
    if (count != 0) {
        for (i = 0; i < count; i++) {
            ray = (MagicRayEffect*)&g_BattleEffectSlots[BattleEffectRegister(MagicDrawRay)];
            ray->direction.vx = rand() % 0x1000 - 0x800;
            ray->direction.vy = rand() % 0x1000 - 0x800;
            ray->direction.vz = rand() % 0x800;
            VectorNormal(&ray->direction, &ray->direction);
            size = 0x17C0;
            size = ((rand() % 2560 + 0xA00) * size) >> 12;
            ray->width = ray->length = 0;
            ray->lengthSpeed = ray->widthSpeed = size / 5;
        }
    }
    if (effect->frame >= 26) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}
