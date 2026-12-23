//! PSYQ=3.3 CC1=2.6.3

#include "matra.h"

#define gte_SetFarColor(r, g, b)                                                                                       \
    __asm__ volatile("sll $12,%0,4;"                                                                                   \
                     "sll $13,%1,4;"                                                                                   \
                     "sll $14,%2,4;"                                                                                   \
                     "ctc2 $12,$21;"                                                                                   \
                     "ctc2 $13,$22;"                                                                                   \
                     "ctc2 $14,$23" : : "r"(r), "r"(g), "r"(b) : "$12", "$13", "$14")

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
        poly->code = 0x3A;
        addPrim(&g_cDb->ot[otz], poly);
        poly++;
    }
    g_MagicPrimBuffer = poly;
}

// Projects the corners of the tube at its end, or one more length ahead.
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

void MagicAddWorldLine(MagicTubeWork* work, SVECTOR* from, SVECTOR* to, s32 color) {
    LINE_G2* line;

    SetRotMatrix(&g_BattleWorldView);
    SetTransMatrix(&g_BattleWorldView);
    line = g_MagicPrimBuffer;
    work->otz = RotTransPers(from, (long*)&line->x0, (long*)&work->p, (long*)&work->flag);
    RotTransPers(to, (long*)&line->x1, (long*)&work->p, (long*)&work->flag);
    *(s32*)&line->r0 = color;
    *(s32*)&line->r1 = color;
    setlen(line, 4);
    line->code = 0x52;
    addPrim(&g_cDb->ot[work->otz >> 2], line);
    line++;
    g_MagicPrimBuffer = line;
}

void MagicUpdateMatra(void) {
    MagicMatraEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    MagicMatraEffect* child;
    VECTOR direction;
    VECTOR side;
    MATRIX matrix;
    MagicMissile* missile;
    s32 target;
    s32 slot;
    s32 n; // targets left to order, then the radius of the target, then targets served
    s32 i;
    s32 j;
    s32 k;

    if (g_BattlePaused) {
        return;
    }
    if (g_MagicPhase == 1) {
        // Visit the targets in a new order.
        switch (g_MagicTargetCount) {
        case 0:
            break;
        case 1:
            g_MagicOrder[0] = 0;
            break;
        case 2:
            i = rand() % 2;
            g_MagicOrder[0] = i;
            g_MagicOrder[1] = (i + 1) & 1;
            break;
        default:
            for (i = 0; i < g_MagicTargetCount; i++) {
                g_MagicOrder[i] = i;
            }
            for (i = 0; i < g_MagicTargetCount; i++) {
                n = g_MagicTargetCount - i;
                if (n < 2) {
                    break;
                }
                k = rand() % n + i;
                slot = g_MagicOrder[i];
                g_MagicOrder[i] = g_MagicOrder[k];
                g_MagicOrder[k] = slot;
            }
            break;
        }
        g_MagicPhase = 0;
        g_MagicOrderIndex = 0;
    }
    if (g_MagicPhase == 0) {
        if (g_MagicMissiles[effect->next].state == MISSILE_FREE) {
            slot = effect->next++;
            if (effect->next >= MISSILE_COUNT) {
                effect->next = 0;
            }
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateMissile)];
            child->pos.vx = slot;
            target = g_MagicOrder[g_MagicOrderIndex];
            n = g_MagicMatraTargets[target].pos.pad;
            j = n >> 1;
            j *= j;
            k = n * 2;
            g_MagicMatraTargets[target].launched++;
            if (g_MagicMatraTargets[target].launched == 1 || g_MagicMatraTargets[target].launched == 4) {
                child->pos.vy = 1;
            } else {
                child->pos.vy = 0;
            }
            g_MagicMissiles[slot].state = MISSILE_LAUNCH;
            g_MagicMissiles[slot].pos = g_MagicOrigin;
            missile = &g_MagicMissiles[slot];
            missile->hit = g_MagicMatraTargets[target].pos;
            g_MagicMissiles[slot].goal = missile->hit;
            g_MagicMissiles[slot].goal.vx += rand() % k - n;
            g_MagicMissiles[slot].goal.vy += rand() % k - n;
            g_MagicMissiles[slot].goal.vz += rand() % k - n;
            g_MagicMissiles[slot].goal.pad = n;
            g_MagicMissiles[slot].reach = j;
            g_MagicMissiles[slot].write = 0;
            g_MagicMissiles[slot].read = 0;
            j = rand() % 0x1000;
            direction.vx = g_MagicMissiles[slot].goal.vx - g_MagicOrigin.vx;
            direction.vy = g_MagicMissiles[slot].goal.vy - g_MagicOrigin.vy;
            direction.vz = g_MagicMissiles[slot].goal.vz - g_MagicOrigin.vz;
            side.vx = -direction.vy - direction.vz;
            side.vy = direction.vx - direction.vz;
            side.vz = direction.vx + direction.vy;
            VectorNormal(&direction, &direction);
            VectorNormal(&side, &side);
            MagicRotateAboutAxis(j, &matrix, &direction);
            ApplyMatrixLV(&matrix, &side, &side);
            g_MagicMissiles[slot].direction = direction;
            g_MagicMissiles[slot].side = side;
            for (j = MISSILE_TRAIL - 1; j >= 0; j--) {
                g_MagicMissiles[slot].trail[j].pad = 0;
            }
            g_MagicOrderIndex++;
            if (g_MagicOrderIndex >= g_MagicTargetCount) {
                n = 0;
                for (i = 0; i < g_MagicTargetCount; i++) {
                    if (g_MagicMatraTargets[i].launched >= MISSILES_PER_TARGET) {
                        n++;
                    }
                }
                if (n < g_MagicTargetCount) {
                    g_MagicPhase = 1;
                } else {
                    g_MagicPhase = 2;
                }
            }
        }
    }
    if (g_MagicPhase == 2) {
        if (g_MagicEndFrame == 15) {
            for (i = 0; i < g_MagicTargetCount; i++) {
                BattleQueueTargetImpact(g_MagicMatraTargets[i].target);
            }
        }
        g_MagicEndFrame++;
    }
    if (g_MagicEndFrame >= 20) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

void MagicStartMatra(void) {
    s32 radius;
    s32 target;
    s32 i;

    g_BattleEffectSlots[g_BattleEffectCursor].startFrame = EFFECT_DONE;
    for (i = 0; i < g_MagicTargetCount; i++) {
        target = g_MagicMatraTargets[i].target;
        BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &g_MagicMatraTargets[i].pos);
        radius = g_BattleModels[target].collisionRadius + 0x8C;
        if (radius > 0x4F2) {
            radius = 0x4F2;
        }
        g_MagicMatraTargets[i].pos.pad = radius;
        g_MagicMatraTargets[i].launched = 0;
    }
    g_BattleEffectSlots[BattleEffectRegister(MagicUpdateMatra)].next = 0;
    BattleGetPartPosition(g_MagicCaster, g_BattleModels[g_MagicCaster].boneIndices[0], &g_MagicOrigin);
    g_MagicOrigin.pad = g_BattleModels[g_MagicCaster].collisionRadius;
    g_MagicOriginSize = g_MagicOrigin.pad + 0x1F4;
    if (g_MagicOriginSize > 0x76C) {
        g_MagicOriginSize = 0x76C;
    }
}

void MagicStart(s32 targets, s32 caster) {
    SVECTOR rotation;
    MATRIX matrix;
    s32 count;
    s32 i;

    g_MagicPageTask = &g_BattleEffectSlots[BattleEffectRegister(MagicSelectPage)].startFrame;
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    for (i = 0; i < MISSILE_COUNT; i++) {
        g_MagicMissiles[i].state = MISSILE_FREE;
    }
    for (i = 0, count = 0; i < 10; i++) {
        if ((targets >> i) & 1) {
            g_MagicMatraTargets[count].target = i;
            count++;
        }
    }
    g_MagicTargetCount = count;
    g_MagicCaster = caster;
    g_MagicEndFrame = 0;
    g_MagicMissileSize = 0x400;
    g_MagicUnusedB4 = 0;
    g_MagicUnusedB8 = 0;
    g_MagicPhase = 1;
    rotation.vx = 0;
    rotation.vy = g_BattleModels[caster].rootRot.vy;
    rotation.vz = 0;
    RotMatrix(&rotation, &matrix);
    ApplyMatrixLV(&matrix, &g_MagicCasterForward, &g_MagicCasterForward);
    BattleEffectRegister(MagicStartMatra);
    BattleAkaoCommand(0x28, BattleEntityGetStereoPan(targets), 0x82);
}
