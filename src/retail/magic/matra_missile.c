//! PSYQ=3.3 CC1=2.6.3
#include "matra.h"
#include "effect_prims.h"
#include "gte_far_color.h"

void MagicDrawBlast(void) {
    MagicMatraEffect* effect = CURRENT_EFFECT;

    g_MagicBlast.frameIndex = effect->frame;
    BattleSetBillboardMatrix(&effect->pos, effect->size, -(effect->size >> 3));
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicBlast, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 11) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

// One missile: it rises, aims at its target and homes in with a swing, and drags a tube behind it.
void MagicUpdateMissile(void) {
    MagicMatraEffect* effect = CURRENT_EFFECT;
    MagicTubeWork* work = (MagicTubeWork*)0x1F800000;
    MagicMissile* missile = &g_MagicMissiles[effect->pos.vx];
    MagicMatraEffect* child;
    s16 frame = effect->frame;
    SVECTOR step;
    SVECTOR unused; // the original reserves this space
    SVECTOR head;
    SVECTOR unused2; // the original reserves this space
    VECTOR axis;
    VECTOR unused3; // the original reserves this space
    MATRIX matrix;
    s16 state;
    s32 moved;
    s32 write; // or an angle, or a distance
    s32 read;  // or the present swing
    s32 n;
    s32 color;
    s32 i;

    if (g_BattlePaused) {
        state = MISSILE_PAUSED;
    } else {
        state = missile->state;
    }
    moved = 0;
    switch (state) {
    case MISSILE_LAUNCH:
        missile->state = MISSILE_RISE;
        state = g_MagicOriginSize / 10;
        missile->swing = g_MagicOriginSize + (g_MagicOriginSize >> 1);
        missile->speed = state;
        // fall through
    case MISSILE_RISE:
        step.vx = (missile->speed * missile->side.vx) >> 12;
        step.vy = (missile->speed * missile->side.vy) >> 12;
        step.vz = (missile->speed * missile->side.vz) >> 12;
        missile->pos.vx += step.vx;
        missile->pos.vy += step.vy;
        missile->pos.vz += step.vz;
        read = (rsin((frame + 1) * 170) * missile->swing) >> 12;
        head.vx = missile->pos.vx + ((read * -missile->direction.vx) >> 12);
        head.vy = missile->pos.vy + ((read * -missile->direction.vy) >> 12);
        head.vz = missile->pos.vz + ((read * -missile->direction.vz) >> 12);
        moved = 1;
        if (frame == 11) {
            missile->state = MISSILE_AIM;
        }
        break;
    case MISSILE_AIM:
        missile->state = MISSILE_HOME;
        missile->speed = 603;
        missile->acceleration = rand() % 14 + 16;
        missile->swingGrowth = rand() % 12 + 12;
        missile->held = 0;
        missile->aim.vx = missile->goal.vx - missile->pos.vx;
        missile->aim.vy = missile->goal.vy - missile->pos.vy;
        missile->aim.vz = missile->goal.vz - missile->pos.vz;
        missile->distance = VectorNormal(&missile->aim, &missile->aim);
        write = MagicGetRotationAxis(&missile->direction, &missile->aim, &axis);
        MagicRotateAboutAxis(write, &matrix, &axis);
        ApplyMatrixLV(&matrix, &missile->side, &missile->side);
        missile->swing = write * 2 + (write >> 1);
        missile->side.pad = 0x1000 / (rand() % 8 + 10);
        missile->direction.pad = missile->side.pad;
        missile->aim.pad = rand() % 8 + 6;
        // fall through
    case MISSILE_HOME:
        step.vx = (missile->speed * missile->aim.vx) >> 12;
        step.vy = (missile->speed * missile->aim.vy) >> 12;
        step.vz = (missile->speed * missile->aim.vz) >> 12;
        missile->pos.vx += step.vx;
        missile->pos.vy += step.vy;
        missile->pos.vz += step.vz;
        read = (rsin(missile->direction.pad) * missile->swing) >> 12;
        head.vx = missile->pos.vx + ((read * missile->side.vx) >> 12);
        head.vy = missile->pos.vy + ((read * missile->side.vy) >> 12);
        head.vz = missile->pos.vz + ((read * missile->side.vz) >> 12);
        moved = 1;
        missile->speed += missile->acceleration;
        missile->swing += missile->swingGrowth;
        missile->direction.pad += missile->side.pad;
        missile->side.pad -= missile->aim.pad;
        axis.vx = missile->goal.vx - missile->pos.vx;
        axis.vy = missile->goal.vy - missile->pos.vy;
        axis.vz = missile->goal.vz - missile->pos.vz;
        write = VectorNormal(&axis, &axis);
        if (write < missile->reach || missile->distance < write) {
            missile->state = MISSILE_HIT;
            missile->hit = head;
        }
        missile->distance = write;
        break;
    case MISSILE_HIT:
        missile->state = MISSILE_FADE;
        missile->speed = frame;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBlast)];
        if (effect->pos.vy) {
            // The original takes the pan before it sets the position.
            BattleAkaoCommand(AKAO_PLAY_SLOT1, BattlePositionToStereoPan(&child->pos), 0xFA);
        }
        child->pos = missile->hit;
        child->size = (missile->goal.pad << 12) / 300;
        // fall through
    case MISSILE_FADE:
        read = missile->read;
        missile->trail[read++].pad = 0;
        if (read >= MISSILE_TRAIL) {
            read = 0;
        }
        if (read == missile->write) {
            missile->state = MISSILE_END;
        }
        missile->read = read;
        break;
    case MISSILE_END:
        effect->startFrame = EFFECT_DONE;
        missile->state = MISSILE_FREE;
        break;
    }
    if (moved) {
        write = missile->write;
        read = missile->read;
        missile->trail[write] = head;
        missile->trail[write++].pad = 1;
        if (write >= MISSILE_TRAIL) {
            write = 0;
        }
        if (write == read) {
            missile->trail[write].pad = 0;
            read = write + 1;
            if (read >= MISSILE_TRAIL) {
                read = 0;
            }
        }
        missile->write = write;
        missile->read = read;
    }

    color = 0xC0C0C;
    i = missile->read;
    work->to = missile->trail[i];
    work->from = work->to;
    work->base = work->color = color;
    work->from.vx -= 100;
    work->from.vy -= 100;
    work->from.vz -= 100;
    MagicProjectTube(work, 12, 0);
    write = i;
    for (moved = 0;; moved++) {
        if (write >= MISSILE_TRAIL) {
            write = 0;
        }
        read = write + 1;
        if (read >= MISSILE_TRAIL) {
            read = 0;
        }
        if (missile->trail[read].pad == 0) {
            break;
        }
        write++;
    }
    write = i;
    i = 1;
    while (1) {
        if (write >= MISSILE_TRAIL) {
            write = 0;
        }
        read = write + 1;
        if (read >= MISSILE_TRAIL) {
            read = 0;
        }
        if (missile->trail[read].pad == 0) {
            break;
        }
        work->from = missile->trail[write];
        work->to = missile->trail[read];
        for (n = 0; n < 4; n++) {
            work->lastScreen[n] = work->screen[n];
        }
        work->lastOtz = work->otz;
        work->lastColor = work->color;
        MagicProjectTube(work, 48, 0);
        MagicAddTube(work, i, moved, 0);
        if (i == moved && missile->state < MISSILE_HIT) {
            MagicDrawMissile(work);
        }
        write++;
        i++;
    }
    if (frame >= 55) {
        effect->startFrame = EFFECT_DONE;
        missile->state = MISSILE_FREE;
    }
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

// Adds the four sides between the last two rings of corners.
void MagicAddTube(MagicTubeWork* work, s32 step, s32 steps, s32 reverse) {
    POLY_G4* poly;
    s32 near;
    s32 far;
    s32 otz;
    s32 i;

    if (reverse) {
        near = work->lastColor;
        far = work->color;
    } else {
        gte_SetFarColor(0x60, 0x60, 0x60);
        i = (0x1000 / steps) * step;
        gte_ldrgb(&work->base);
        gte_lddp(i);
        gte_dpcs();
        gte_strgb(&work->color);
        near = work->color;
        far = work->lastColor;
    }
    poly = g_MagicPrimBuffer;
    otz = (work->lastOtz + work->otz) >> 3;
    for (i = 0; i < 4; i++) {
        *(s32*)&poly->x0 = work->screen[i];
        *(s32*)&poly->x1 = work->screen[(i + 1) & 3];
        *(s32*)&poly->x2 = work->lastScreen[i];
        *(s32*)&poly->x3 = work->lastScreen[(i + 1) & 3];
        *(s32*)&poly->r0 = near;
        *(s32*)&poly->r1 = near;
        *(s32*)&poly->r2 = far;
        *(s32*)&poly->r3 = far;
        setlen(poly, 8);
        poly->code = PRIM_POLY_G4 | PRIM_TRANS;
        addPrim(&g_cDb->ot[otz], poly);
        poly++;
    }
    g_MagicPrimBuffer = poly;
}

// Projects the corners of the tube at its end, or a quarter of its length further on.
void MagicProjectTube(MagicTubeWork* work, s32 radius, s32 advance) {
    if (advance) {
        advance = SquareRoot0(work->length) >> 2;
        work->matrix.t[0] += (advance * work->direction.vx) >> 12;
        work->matrix.t[1] += (advance * work->direction.vy) >> 12;
        work->matrix.t[2] += (advance * work->direction.vz) >> 12;
    } else {
        work->direction.vx = work->to.vx - work->from.vx;
        work->direction.vy = work->to.vy - work->from.vy;
        work->direction.vz = work->to.vz - work->from.vz;
        work->length = VectorNormal(&work->direction, &work->direction);
        MagicRotateAboutAxis(MagicGetRotationAxis(&g_MagicForward, &work->direction, &work->axis), &work->matrix,
                             &work->axis);
        work->matrix.t[0] = work->to.vx;
        work->matrix.t[1] = work->to.vy;
        work->matrix.t[2] = work->to.vz;
    }
    work->corners[0].vx = 0;
    work->corners[0].vy = -radius;
    work->corners[0].vz = 0;
    work->corners[1].vx = radius;
    work->corners[1].vy = 0;
    work->corners[1].vz = 0;
    work->corners[2].vx = 0;
    work->corners[2].vy = radius;
    work->corners[2].vz = 0;
    work->corners[3].vx = -radius;
    work->corners[3].vy = 0;
    work->corners[3].vz = 0;
    CompMatrix(&g_BattleWorldView, &work->matrix, &work->view);
    gte_SetRotMatrix(&work->view);
    gte_SetTransMatrix(&work->view);
    gte_ldv3(&work->corners[0], &work->corners[1], &work->corners[2]);
    gte_rtpt();
    gte_stsxy3(&work->screen[0], &work->screen[1], &work->screen[2]);
    gte_ldv0(&work->corners[3]);
    gte_rtps();
    gte_stsxy(&work->screen[3]);
    gte_avsz4();
    gte_stotz(&work->otz);
}

// The missile itself, ahead of its trail.
void MagicDrawMissile(MagicTubeWork* work) {
    VECTOR scale;
    s32 length = SquareRoot0(work->length) >> 2;

    work->matrix.t[0] += (length * work->direction.vx) >> 12;
    work->matrix.t[1] += (length * work->direction.vy) >> 12;
    work->matrix.t[2] += (length * work->direction.vz) >> 12;
    scale.vx = scale.vy = scale.vz = g_MagicMissileSize;
    ScaleMatrix(&work->matrix, &scale);
    CompMatrix(&g_BattleWorldView, &work->matrix, &work->view);
    gte_SetRotMatrix(&work->view);
    gte_SetTransMatrix(&work->view);
    MATRA_MODEL->model = g_MagicMissileModel;
    MATRA_MODEL->flags = MODEL_DEPTH_CUE;
    MATRA_MODEL->uvOffset = 0;
    MATRA_MODEL->color = 0;
    MATRA_MODEL->tpage = 0;
    MATRA_MODEL->clut = 0;
    g_MagicPrimBuffer = BattleModelAddPrims(MATRA_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);
}
