//! PSYQ=3.3 CC1=2.6.3

#include "confu.h"

void MagicDrawDust(void) {
    MagicStarEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];

    g_MagicDust.frameIndex = effect->frame;
    BattleSetBillboardMatrix(&effect->pos, effect->size, -(effect->size >> 3));
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicDust, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame > 10) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vz += effect->velocity.vz;
        effect->frame++;
    }
}

// Dust in every direction along the ground.
void MagicSpawnDust(void) {
    MagicOrbitEffect* effect = (MagicOrbitEffect*)&g_BattleEffectSlots[g_BattleEffectCursor];
    MagicStarEffect* dust;
    VECTOR direction;
    s32 scale;
    s32 radius;
    s32 i;

    if (effect->frame <= 0) {
        effect->frame++;
        return;
    }
    scale = effect->scale;
    for (i = 0; i < 22; i++) {
        if (g_BattleEffectCount >= 96) {
            break;
        }
        dust = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawDust)];
        dust->pos = effect->pos;
        dust->pos.vy -= 60;
        direction.vx = rand() % 0x1000 - 0x800;
        direction.vy = 0;
        direction.vz = rand() % 0x1000 - 0x800;
        VectorNormal(&direction, &direction);
        radius = effect->radius + rand() % 448;
        dust->velocity.vx = ((radius * direction.vx) >> 12) / 12;
        dust->velocity.vy = 0;
        dust->velocity.vz = ((radius * direction.vz) >> 12) / 12;
        radius = rand() % 0x800 + 0xA00;
        dust->size = (scale * radius) >> 12;
    }
    effect->startFrame = EFFECT_DONE;
    effect->frame++;
}

// A star that bounces on the ground. Every fourth frame it is twice as bright.
void MagicDrawStar(void) {
    MagicStarEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    u8 level;

    BattleSetBillboardMatrix(&effect->pos, effect->size, -(effect->size >> 3));
    if (effect->frame < 6) {
        level = effect->frame * 17;
    } else if (effect->frame >= 12) {
        level = 104 - (effect->frame - 12) * 13;
    } else {
        level = 104;
    }
    if (effect->frame % 4 == effect->blink) {
        level <<= 1;
    }
    g_MagicStar.color.r = g_MagicStar.color.g = g_MagicStar.color.b = level;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicStar, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 20) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        effect->velocity.vy += effect->gravity;
        effect->gravity -= effect->gravity >> 4;
        effect->angle += effect->spin;
        if (effect->pos.vy >= 0) {
            effect->velocity.vy = -(rand() % 300 + 40);
            effect->gravity += rand() % 50;
        }
        effect->frame++;
    }
}

void MagicSpawnStars(void) {
    MagicOrbitEffect* effect = (MagicOrbitEffect*)&g_BattleEffectSlots[g_BattleEffectCursor];
    MagicStarEffect* star;
    VECTOR direction;
    s32 scale;
    s32 radius;
    s32 i;

    if (effect->frame <= 0) {
        effect->frame++;
        return;
    }
    scale = effect->scale;
    for (i = 0; i < 24; i++) {
        if (g_BattleEffectCount >= 96) {
            break;
        }
        star = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawStar)];
        star->pos = effect->pos;
        direction.vx = rand() % 0x1000 - 0x800;
        direction.vy = 0;
        direction.vz = rand() % 0x1000 - 0x800;
        VectorNormal(&direction, &direction);
        radius = effect->radius + rand() % 672 + 224;
        star->velocity.vx = ((radius * direction.vx) >> 12) / 10;
        star->velocity.vy = -(rand() % 380 + 60);
        star->velocity.vz = ((radius * direction.vz) >> 12) / 10;
        radius = rand() % 0xC00 + 0xA00;
        star->size = (scale * radius) >> 12;
        star->blink = rand() % 4;
        star->gravity = rand() % 72 + 28;
    }
    effect->startFrame = EFFECT_DONE;
    effect->frame++;
}

// The version for a group: the doll only shows itself above it.
void MagicUpdateGroup(void) {
    MagicOrbitEffect* effect = (MagicOrbitEffect*)&g_BattleEffectSlots[g_BattleEffectCursor];
    EffectModelStartEvent* event;
    s32 i;

    if (effect->frame == 1) {
        event = (EffectModelStartEvent*)BattleEventQueuePush(BATTLE_EVENT_EFFECT_MODEL_START);
        event->Pos = effect->pos;
        event->RotY = effect->angle;
        BattleAkaoCommand(0x20, BattlePositionToStereoPan(&effect->pos), 0x19F);
    } else if (effect->frame == 42) {
        BattleEventQueuePush(BATTLE_EVENT_EFFECT_MODEL_END);
    }
    if (effect->frame >= 1 && effect->frame < 17) {
        g_BattleModels[EFFECT_MODEL].rootTrans.vy += effect->rise;
    }
    if (effect->frame >= 42 && effect->frame < 58) {
        g_BattleModels[EFFECT_MODEL].rootTrans.vy -= effect->rise;
    }
    if (effect->frame == 54) {
        for (i = 0; i < 10; i++) {
            if ((1 << i) & g_MagicTargets) {
                BattleQueueTargetImpact(i);
            }
        }
    }
    if (effect->frame >= 60) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

// Frames until something thrown from a height reaches the floor on its way down.
s32 MagicGetFallTime(s32 height, s32 velocity, s32 gravity, s32 floor) {
    s32 time;

    height += velocity;
    velocity += gravity;
    for (time = 0; time < 99; time++) {
        height += velocity;
        velocity += gravity;
        gravity -= gravity >> 4;
        if (height >= floor && velocity > 0) {
            break;
        }
    }
    return time;
}

void MagicUpdateDoll(void) {
    MagicHopEffect* effect = (MagicHopEffect*)&g_BattleEffectSlots[g_BattleEffectCursor];
    MagicOrbitEffect* child;
    EffectModelStartEvent* event;
    VECTOR delta;
    VECTOR unused[2]; // the original reserves this space
    SVECTOR unused2; // the original reserves this space
    s32 distance;
    s32 speed;
    s32 time;

    switch (effect->state) {
    case HOP_APPEAR:
        event = (EffectModelStartEvent*)BattleEventQueuePush(BATTLE_EVENT_EFFECT_MODEL_START);
        event->Pos = effect->pos;
        event->RotY = effect->angle;
        effect->state = HOP_RISE;
        BattleAkaoCommand(0x20, BattlePositionToStereoPan(&effect->pos), 0x1A1);
        break;
    case HOP_RISE:
        effect->pos.vy += effect->rise;
        if (effect->frame >= 17) {
            effect->velocity.vx = (g_MagicHopSpeed * g_MagicHopDirection.vx) >> 12;
            effect->velocity.vy = -300;
            effect->velocity.vz = (g_MagicHopSpeed * g_MagicHopDirection.vz) >> 12;
            effect->velocity.pad = 68;
            g_MagicHopSpeed += 20;
            effect->state = HOP_APPROACH;
            BattleAkaoCommand(0x20, BattlePositionToStereoPan(&effect->pos), 0x19F);
        }
        break;
    case HOP_APPROACH:
        if (effect->pos.vy < 0) {
            effect->pos.vx += effect->velocity.vx;
            effect->pos.vy += effect->velocity.vy;
            effect->pos.vz += effect->velocity.vz;
            effect->velocity.vy += effect->velocity.pad;
            effect->velocity.pad -= effect->velocity.pad >> 4;
            if (effect->pos.vy > 0) {
                effect->pos.vy = 0;
            }
        } else {
            if (g_MagicTarget == g_MagicCaster) {
                BattleGetPartPosition(g_MagicTarget, g_BattleModels[g_MagicTarget].boneIndices[10], &g_MagicTargetHead);
            }
            time = MagicGetFallTime(0, -380, 96, 0);
            speed = g_MagicHopSpeed << 1;
            time *= speed;
            time *= time;
            delta.vx = g_MagicTargetHead.vx - effect->pos.vx;
            delta.vy = 0;
            delta.vz = g_MagicTargetHead.vz - effect->pos.vz;
            distance = VectorNormal(&delta, &delta);
            g_MagicHopDirection = delta;
            if (time < distance) {
                effect->velocity.vx = (g_MagicHopSpeed * delta.vx) >> 12;
                effect->velocity.vy = -380;
                effect->velocity.vz = (g_MagicHopSpeed * delta.vz) >> 12;
                effect->velocity.pad = 96;
                g_MagicHopSpeed += 20;
                effect->pos.vy += effect->velocity.vy;
                effect->velocity.vy += effect->velocity.pad;
                BattleAkaoCommand(0x20, BattlePositionToStereoPan(&effect->pos), 0x99);
            } else {
                time = MagicGetFallTime(0, -1800, 220, g_MagicTargetHead.vy);
                if (time == 0) {
                    time = 1;
                }
                speed = SquareRoot0(distance) / time;
                effect->velocity.vx = (speed * delta.vx) >> 12;
                effect->velocity.vy = -1800;
                effect->velocity.vz = (speed * delta.vz) >> 12;
                effect->velocity.pad = 220;
                effect->pos.vy += effect->velocity.vy;
                effect->state = HOP_ATTACK;
                effect->velocity.vy += effect->velocity.pad;
                BattleAkaoCommand(0x20, BattlePositionToStereoPan(&effect->pos), 0x1A9);
            }
        }
        break;
    case HOP_ATTACK:
        if (effect->pos.vy < g_MagicTargetHead.vy || effect->velocity.vy < 0) {
            effect->pos.vx += effect->velocity.vx;
            effect->pos.vy += effect->velocity.vy;
            effect->pos.vz += effect->velocity.vz;
            effect->velocity.vy += effect->velocity.pad;
            effect->velocity.pad -= effect->velocity.pad >> 4;
            if (effect->pos.vy > g_MagicTargetHead.vy) {
                effect->pos.vy = g_MagicTargetHead.vy;
            }
        } else {
            g_MagicSwing.vx = rand() % 66 + 132;
            distance = g_MagicHopDirection.vx * g_MagicSide.vx + (g_MagicHopDirection.vy + g_MagicSide.vy) +
                       g_MagicHopDirection.vz * g_MagicSide.vz;
            if (distance < 0) {
                g_MagicSwing.vx = -g_MagicSwing.vx;
            }
            g_MagicSwing.vz = (rand() % 24 + 48) * (rand() % 2 - 1);
            distance = rand() % 80 + 160;
            effect->velocity.vx = (distance * g_MagicHopDirection.vx) >> 12;
            effect->velocity.vy = -(rand() % 120 + 400);
            effect->velocity.vz = (distance * g_MagicHopDirection.vz) >> 12;
            effect->velocity.pad = rand() % 40 + 70;
            effect->state = HOP_BOUNCE;
            effect->timer = 0;
            effect->pos.vy += effect->velocity.vy;
            effect->velocity.vy += effect->velocity.pad;
        }
        break;
    case HOP_BOUNCE:
        if (effect->timer < 20) {
            effect->pos.vx += effect->velocity.vx;
            effect->pos.vy += effect->velocity.vy;
            effect->pos.vz += effect->velocity.vz;
            effect->velocity.vy += effect->velocity.pad;
            effect->velocity.pad -= effect->velocity.pad >> 4;
            if (effect->pos.vy > -160) {
                effect->pos.vy = -160;
            }
        } else {
            effect->state = HOP_LEAVE;
        }
        if (effect->timer == 4) {
            BattleEventQueuePush(BATTLE_EVENT_EFFECT_MODEL_END);
            BattleQueueTargetImpact(g_MagicTarget);
        }
        if (effect->pos.vy >= -160) {
            effect->velocity.vy = -(rand() % 50 + 250);
            effect->velocity.pad = rand() % 30 + 50;
            effect->pos.vy += effect->velocity.vy;
            effect->velocity.vy += effect->velocity.pad;
        }
        effect->timer++;
        break;
    case HOP_LEAVE:
        effect->state = HOP_GONE;
        effect->startFrame = EFFECT_DONE;
        break;
    case HOP_GONE:
        break;
    }
    g_BattleModels[EFFECT_MODEL].rootTrans = effect->pos;
    if (effect->timer < 20) {
        g_BattleModels[EFFECT_MODEL].rootRot.vx += g_MagicSwing.vx;
        g_BattleModels[EFFECT_MODEL].rootRot.vz += g_MagicSwing.vz;
    }
    if (effect->pos.vy >= 0) {
        child = (MagicOrbitEffect*)&g_BattleEffectSlots[BattleEffectRegister(MagicSpawnDust)];
        child->pos = effect->pos;
        child->radius = effect->radius;
        child->scale = 0x1555;
    }
    if (effect->timer == 0) {
        child = (MagicOrbitEffect*)&g_BattleEffectSlots[BattleEffectRegister(MagicSpawnStars)];
        child->pos = effect->pos;
        child->radius = effect->radius;
        child->scale = 0xAAA;
    }
    g_BattleSennkokuTargetMask = g_MagicTargetHead.vy;
    effect->frame++;
}

// One of the eight stars around the head of a single target.
void MagicDrawOrbitStar(void) {
    MagicOrbitEffect* effect = (MagicOrbitEffect*)&g_BattleEffectSlots[g_BattleEffectCursor];
    SVECTOR rotation;
    SVECTOR offset;
    MATRIX view;
    VECTOR scale;
    u8 level;

    rotation.vx = 0;
    rotation.vy = effect->angle;
    rotation.vz = 0;
    RotMatrix(&rotation, &view);
    offset.vx = 0;
    offset.vy = 0;
    offset.vz = effect->distance;
    ApplyMatrix(&view, &offset, (VECTOR*)view.t);
    view.t[0] += effect->pos.vx;
    view.t[1] += effect->pos.vy;
    view.t[2] += effect->pos.vz;
    scale.vx = scale.vy = scale.vz = effect->radius;
    ScaleMatrix(&view, &scale);
    CompMatrix(&g_BattleWorldView.m, &view, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    if (effect->frame < 8) {
        level = effect->frame * 13;
    } else if (effect->frame >= 21) {
        level = 104 - (effect->frame - 21) * 13;
    } else {
        level = 104;
    }
    g_MagicOrbitStar.color.r = g_MagicOrbitStar.color.g = g_MagicOrbitStar.color.b = level;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicOrbitStar, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 29) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->angle += effect->spin;
        effect->frame++;
    }
}

void MagicDrawFallingStar(void) {
    MagicStarEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    SVECTOR rotation;
    SVECTOR unused; // the original reserves this space
    MATRIX view;
    VECTOR scale;
    u8 level;

    rotation.vx = 0;
    rotation.vy = effect->angle;
    rotation.vz = 0;
    RotMatrix(&rotation, &view);
    view.t[0] = effect->pos.vx;
    view.t[1] = effect->pos.vy;
    view.t[2] = effect->pos.vz;
    scale.vx = scale.vy = scale.vz = effect->size;
    ScaleMatrix(&view, &scale);
    CompMatrix(&g_BattleWorldView.m, &view, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    if (effect->frame < 6) {
        level = effect->frame * 17;
    } else if (effect->frame >= 21) {
        level = 104 - (effect->frame - 21) * 13;
    } else {
        level = 104;
    }
    g_MagicFallingStar.color.r = g_MagicFallingStar.color.g = g_MagicFallingStar.color.b = level;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicFallingStar, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 29) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        effect->velocity.vy += effect->gravity;
        effect->gravity -= effect->gravity >> 4;
        effect->angle += effect->spin;
        if (effect->pos.vy >= 0) {
            effect->velocity.vy = -(rand() % 80 + 250);
            effect->gravity += rand() % 50;
            effect->spin = rand() % 48 + 16;
            if (effect->angle < 0) {
                effect->spin = -effect->spin;
            }
        }
        effect->frame++;
    }
}

void MagicSpawnOrbit(void) {
    MagicOrbitEffect* effect = (MagicOrbitEffect*)&g_BattleEffectSlots[g_BattleEffectCursor];
    MagicOrbitEffect* star;
    s32 scale;
    s32 i;

    if (effect->frame == 17) {
        scale = 0xAAA;
        for (i = 0; i < 8; i++) {
            star = (MagicOrbitEffect*)&g_BattleEffectSlots[BattleEffectRegister(MagicDrawOrbitStar)];
            star->pos = effect->pos;
            star->angle = i << 9;
            star->spin = 0x55;
            star->radius = scale;
            star->distance = effect->radius;
        }
        BattleAkaoCommand(0x20, BattlePositionToStereoPan(&effect->pos), 0x19E);
    }
    if (effect->frame >= 60) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

// Stars fall in a ring around the center of a group, each facing outwards.
void MagicSpawnFallingStars(void) {
    MagicOrbitEffect* effect = (MagicOrbitEffect*)&g_BattleEffectSlots[g_BattleEffectCursor];
    MagicStarEffect* star;
    VECTOR direction;
    VECTOR forward = {0, 0, 0x1000};
    VECTOR axis;
    s32 radius;
    s32 scale;
    s32 i;

    if (effect->frame >= 17 && effect->frame < 21) {
        scale = 0xAAA;
        for (i = 0; i < 18; i++) {
            star = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawFallingStar)];
            star->pos = effect->pos;
            direction.vx = rand() % 0x1000 - 0x800;
            direction.vy = 0;
            direction.vz = rand() % 0x1000 - 0x800;
            VectorNormal(&direction, &direction);
            star->angle = MagicGetRotationAxis(&forward, &direction, &axis);
            if (axis.vy < 0) {
                star->angle = -star->angle;
            }
            star->spin = 0;
            radius = effect->radius + rand() % 448;
            star->velocity.vx = star->pos.vx + ((radius * direction.vx) >> 12);
            star->velocity.vy = 0;
            star->velocity.vz = star->pos.vz + ((radius * direction.vz) >> 12);
            star->velocity.vx = (star->velocity.vx - star->pos.vx) / 16;
            star->velocity.vy = -(rand() % 60 + 250);
            star->velocity.vz = (star->velocity.vz - star->pos.vz) / 16;
            star->size = scale;
            star->gravity = -star->pos.vy / 24;
        }
    }
    if (effect->frame == 17) {
        BattleAkaoCommand(0x20, BattlePositionToStereoPan(&effect->pos), 0x19E);
    }
    if (effect->frame >= 60) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}
