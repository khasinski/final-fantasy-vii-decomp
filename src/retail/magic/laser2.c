//! PSYQ=3.3 CC1=2.6.3
#include "laser2.h"

extern Laser2BeamEffect g_BattleEffectSlots[];
extern u8 g_BattleHitActor;

Laser2Trail* MagicAllocLaserTrail(void) {
    s16 i;

    for (i = 0; i < 500; i++) {
        if (g_MagicTrails[i].active == 0) {
            g_MagicTrails[i].active = 1;
            g_MagicTrails[i].frame = 0;
            return &g_MagicTrails[i];
        }
    }
    return NULL;
}

// Every piece of a trail is an upright band that fades out within 8 frames.
void MagicDrawLaserTrails(void) {
    s16 i;
    SVECTOR v0;
    SVECTOR v1;
    SVECTOR v2;
    SVECTOR v3;
    s32 p;
    s32 flag;
    s32 otz;
    POLY_G4* poly;
    Laser2Trail* trail;
    s16 level;

    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    for (i = 0; i < 500; i++) {
        if (g_MagicTrails[i].active != 0) {
            trail = &g_MagicTrails[i];
            v0.vx = trail->p0.vx;
            v0.vy = trail->p0.vy + 20;
            v0.vz = trail->p0.vz;
            v2.vx = trail->p0.vx;
            v2.vy = trail->p0.vy - 20;
            v2.vz = trail->p0.vz;
            v1.vx = trail->p1.vx;
            v1.vy = trail->p1.vy + 20;
            v1.vz = trail->p1.vz;
            v3.vx = trail->p1.vx;
            v3.vy = trail->p1.vy - 20;
            v3.vz = trail->p1.vz;

            poly = g_MagicPrimBuffer;
            otz = RotAverage4(&v0, &v1, &v2, &v3, (long*)&poly->x0, (long*)&poly->x1, (long*)&poly->x2,
                              (long*)&poly->x3, &p, &flag);
            if (otz > 0) {
                poly->code = 0x3A;
                poly->tag = 8 << 24;
                level = 0x80 - g_MagicTrails[i].frame * 16;
                poly->r0 = poly->r1 = poly->r2 = poly->r3 = 0;
                poly->g0 = poly->g1 = poly->g2 = poly->g3 = level >> 1;
                poly->b0 = poly->b1 = poly->b2 = poly->b3 = level;
                AddPrim(&g_cDb->ot[otz >> 2], poly);
                g_MagicPrimBuffer = poly + 1;
            }
        }
    }
}

void MagicUpdateLaserTrails(void) {
    Laser2BeamEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    s16 i;

    MagicDrawLaserTrails();
    if (!g_BattlePaused) {
        for (i = 0; i < 500; i++) {
            if (g_MagicTrails[i].active != 0) {
                if (++g_MagicTrails[i].frame == 8) {
                    g_MagicTrails[i].active = 0;
                }
            }
        }
        if (++slot->frame == 30) {
            slot->state = EFFECT_DONE;
        }
    }
}

void MagicComputeLaserPoint(Laser2BeamEffect* slot, SVECTOR* out) {
    out->vx = slot->pos.vx + ((rcos(slot->angle) * slot->radius) >> 12);
    out->vy = slot->pos.vy;
    out->vz = slot->pos.vz + ((rsin(slot->angle) * slot->radius) >> 12);
}

void MagicUpdateLaserBeam(void) {
    Laser2BeamEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    Laser2Trail* trail;
    SVECTOR unused0;
    SVECTOR unused1;

    if (!g_BattlePaused) {
        trail = MagicAllocLaserTrail();
        if (trail != NULL) {
            MagicComputeLaserPoint(slot, &trail->p0);
        }
        if (slot->frame < 10) {
            slot->pos.vx += slot->vel.vx;
            slot->pos.vy += slot->vel.vy;
            slot->pos.vz += slot->vel.vz;
            slot->radius = (rsin(slot->frame * 200) * slot->maxRadius) >> 12;
        } else {
            slot->angle += slot->angleSpeed;
            slot->radius -= slot->radius / 16;
        }
        if (trail != NULL) {
            MagicComputeLaserPoint(slot, &trail->p1);
        }
        if (++slot->frame == 16) {
            slot->state = EFFECT_DONE;
        }
    }
}

// Fires ten beams that spread to both sides and meet at the target, then shows the hits.
void MagicUpdateLaserMain(void) {
    SVECTOR offset;
    SVECTOR targetPos;
    MATRIX matrix;
    s32 flag;
    Laser2BeamEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    Laser2BeamEffect* child;
    s16 height;
    s16 i;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawMuzzle)];
        child->vel.vx = child->vel.vz = 0;
        child->vel.vy = ratan2(effect->vel.vx - effect->pos.vx, effect->vel.vz - effect->pos.vz);
        offset.vx = offset.vy = 0;
        offset.vz = 400;
        RotMatrixYXZ(&child->vel, &matrix);
        matrix.t[0] = matrix.t[1] = matrix.t[2] = 0;
        SetRotMatrix(&matrix);
        SetTransMatrix(&matrix);
        RotTransSV(&offset, &offset, &flag);
        child->pos.vx = effect->pos.vx + offset.vx;
        child->pos.vy = effect->pos.vy + offset.vy;
        child->pos.vz = effect->pos.vz + offset.vz;
        child->vel.vy -= 0x400;
        BattleGetPartPosition(effect->target, g_BattleModels[effect->target].boneIndices[10], &targetPos);
        height = targetPos.vy - 200;
        for (i = 0; i < 10; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateLaserBeam)];
            child->pos.vx = effect->pos.vx + offset.vx;
            child->pos.vy = effect->pos.vy + offset.vy;
            child->pos.vz = effect->pos.vz + offset.vz;
            child->vel.vx = (effect->vel.vx - child->pos.vx) / 10;
            child->vel.vy = ((s16)(height / 10) * i - child->pos.vy) / 10;
            child->vel.vz = (effect->vel.vz - child->pos.vz) / 10;
            if (!(i & 1)) {
                child->angle = rand() % 512 - 0x100;
                child->angleSpeed = g_MagicLaserDir * 0x180;
            } else {
                child->angle = rand() % 512 + 0x700;
                child->angleSpeed = -(g_MagicLaserDir * 0x180);
            }
            child->radius = 0;
            child->maxRadius = (rsin(i * 204) * 900 >> 12) + 300;
        }
    }
    if (effect->frame == 10) {
        BattleQueueTargetImpact(effect->target);
    }
    if (effect->frame >= 11 && effect->frame < 15) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawImpact)];
        BattleGetPartPosition(effect->target, g_BattleModels[g_BattleHitActor].boneIndices[0], &child->pos);
        child->pos.vx += rand() % 1000 - 500;
        child->pos.vy += rand() % 1000 - 500;
        child->pos.vz += rand() % 1000 - 500;
    }
    if (++effect->frame == 30) {
        effect->state = EFFECT_DONE;
    }
}

void MagicSpawnLaserTarget(s32 target, s32 caster) {
    Laser2BeamEffect* child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateLaserMain)];

    BattleGetPartPosition(caster, g_BattleModels[caster].boneIndices[8], &child->pos);
    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &child->vel);
    child->target = target;
    if (child->pos.vz > child->vel.vz) {
        g_MagicLaserDir = -1;
    }
    BattleEffectRegister(MagicUpdateLaserTrails);
}

void MagicStartLaser2(s32 targetMask, s32 caster) {
    s16 i;

    BattleEffectRegister(MagicFlipPage);
    BattleSetLoadTimToVram(g_MagicTimData, 0, 0, 0);
    MagicAnimationRegister(targetMask, caster, 4, MagicSpawnLaserTarget);
    BattlePlaySoundAtActor(0x6C, caster, 0x40);
    for (i = 0; i < 500; i++) {
        g_MagicTrails[i].active = 0;
    }
}
