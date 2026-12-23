//! PSYQ=3.3 CC1=2.6.3
#include "death.h"

#define DEATH_BLADE_BONE 6
#define FIXED_MUL(a, b) (((a) * (b)) >> 12)

typedef struct {
    SVECTOR grip;
    SVECTOR tip;
} MagicDeathArc;

extern SVECTOR g_MagicDeathGrip;
extern SVECTOR g_MagicDeathPos;
extern MagicDeathArc g_MagicDeathArcs[];

s32 MagicGetRotationAxis(VECTOR* from, VECTOR* to, VECTOR* axis);
void MagicRotateAboutAxis(s32 angle, MATRIX* matrix, VECTOR* axis);
void MagicAddDeathRibbon(MagicDeathTrail* trail, s32 color, s32 lastColor);
void MagicProjectDeathPoints(MagicDeathTrail* trail, SVECTOR* grip, SVECTOR* tip);
void MagicGetBonePoint(MATRIX* bone, SVECTOR* point, SVECTOR* out);

// Like MagicUpdateDeathTrail, but the blades lie level around the reaper, drift outwards and are
// joined by an arc instead of a straight quad.
void MagicUpdateDeathFan(s32 swinging) {
    MagicDeathTrail* trail = DEATH_TRAIL;
    SVECTOR grip;
    SVECTOR tip;
    SVECTOR* center;
    s32 color; // also the angle between two blades
    s32 write; // also the older of two blades
    s32 read;  // also the newer one
    s32 count;
    s32 step;
    s32 total;
    s32 arcs; // also the share of one arc in the fading
    s32 steps;
    s32 i;
    s32 j;

    MagicGetBonePoint(&g_BattleModels[EFFECT_MODEL_SLOT].boneTransforms[DEATH_BLADE_BONE].m, &g_MagicDeathGrip, &grip);
    trail->direction.vx = grip.vx - g_MagicDeathPos.vx;
    trail->direction.vy = 0;
    trail->direction.vz = grip.vz - g_MagicDeathPos.vz;
    VectorNormal(&trail->direction, &trail->direction);
    grip.vx = g_MagicDeathPos.vx + FIXED_MUL(trail->direction.vx, 300);
    grip.vz = g_MagicDeathPos.vz + FIXED_MUL(trail->direction.vz, 300);
    tip.vx = g_MagicDeathPos.vx + FIXED_MUL(trail->direction.vx, 4400);
    tip.vz = g_MagicDeathPos.vz + FIXED_MUL(trail->direction.vz, 4400);
    grip.vy = tip.vy = g_MagicDeathPos.vy - 700;
    if (swinging) {
        if (!g_BattlePaused) {
            write = g_MagicDeathBladeWrite;
            read = g_MagicDeathBladeRead;
            count = g_MagicDeathBladeCount;
            g_MagicDeathBlades[write].grip = grip;
            g_MagicDeathBlades[write].tip = tip;
            g_MagicDeathBlades[write].tip.pad = 1;
            g_MagicDeathBlades[write].direction = trail->direction;
            write++;
            count++;
            if (count >= DEATH_SLASHES) {
                count = DEATH_SLASHES;
            }
            if (write >= DEATH_SLASHES) {
                write = 0;
            }
            if (write == read) {
                g_MagicDeathBlades[write].tip.pad = 0;
                count--;
                read = write + 1;
                if (count < 0) {
                    count = 0;
                }
                if (read >= DEATH_SLASHES) {
                    read = 0;
                }
            }
            g_MagicDeathBladeWrite = write;
            g_MagicDeathBladeRead = read;
            g_MagicDeathBladeCount = count;
        }
    } else {
        if (g_MagicDeathBladeRead != g_MagicDeathBladeWrite) {
            read = g_MagicDeathBladeRead;
            g_MagicDeathBlades[read].tip.pad = 0;
            read++;
            if (read >= DEATH_SLASHES) {
                read = 0;
            }
            g_MagicDeathBladeRead = read;
        }
    }
    trail->colors[TRAIL_FADED] = 16;
    trail->colors[TRAIL_COLOR] = 16;
    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    MagicProjectDeathPoints(trail, &g_MagicDeathBlades[g_MagicDeathBladeRead].grip,
                            &g_MagicDeathBlades[g_MagicDeathBladeRead].tip);
    write = g_MagicDeathBladeRead;
    total = g_MagicDeathBladeCount;
    step = 1;
    center = &g_MagicDeathPos;
    for (;; step++, write++) {
        if (write >= DEATH_SLASHES) {
            write = 0;
        }
        read = write + 1;
        if (read >= DEATH_SLASHES) {
            read = 0;
        }
        if (g_MagicDeathBlades[read].tip.pad == 0) {
            break;
        }
        g_MagicDeathArcs[0].grip = g_MagicDeathBlades[write].grip;
        trail->lastGrip = g_MagicDeathArcs[0].grip;
        g_MagicDeathArcs[0].tip = g_MagicDeathBlades[write].tip;
        trail->lastTip = g_MagicDeathArcs[0].tip;
        trail->direction.vx = trail->lastGrip.vx - center->vx;
        trail->direction.vy = 0;
        trail->direction.vz = trail->lastGrip.vz - center->vz;
        trail->gripRadius = VectorNormal(&trail->direction, &trail->direction);
        trail->gripRadius = SquareRoot0(trail->gripRadius);
        arcs = 1;
        trail->direction.vx = trail->lastTip.vx - center->vx;
        trail->direction.vy = 0;
        trail->direction.vz = trail->lastTip.vz - center->vz;
        trail->tipRadius = VectorNormal(&trail->direction, &trail->direction);
        trail->tipRadius = SquareRoot0(trail->tipRadius);
        trail->direction.vx = g_MagicDeathBlades[read].grip.vx - center->vx;
        trail->direction.vy = 0;
        trail->direction.vz = g_MagicDeathBlades[read].grip.vz - center->vz;
        trail->gripStep = VectorNormal(&trail->direction, &trail->direction);
        trail->gripStep = SquareRoot0(trail->gripStep);
        trail->direction.vx = g_MagicDeathBlades[read].tip.vx - center->vx;
        trail->direction.vy = 0;
        trail->direction.vz = g_MagicDeathBlades[read].tip.vz - center->vz;
        trail->tipStep = VectorNormal(&trail->direction, &trail->direction);
        trail->tipStep = SquareRoot0(trail->tipStep);
        trail->direction = g_MagicDeathBlades[write].direction;
        trail->nextDirection = g_MagicDeathBlades[read].direction;
        color = MagicGetRotationAxis(&trail->direction, &trail->nextDirection, &trail->axis);
        steps = color >> 7;
        if (steps >= 2) {
            trail->gripRadius = (trail->gripRadius - trail->gripStep) / steps;
            trail->tipRadius = (trail->tipRadius - trail->tipStep) / steps;
            trail->lastGrip.vx -= center->vx;
            trail->lastGrip.vz -= center->vz;
            trail->gripStep = trail->gripRadius;
            trail->tipStep = trail->tipRadius;
            trail->lastTip.vx -= center->vx;
            trail->lastTip.vz -= center->vz;
            trail->grip.vy = trail->tip.vy = trail->lastGrip.vy;
            for (i = 1; i < steps; i++) {
                trail->grip.vx = trail->lastGrip.vx - FIXED_MUL(trail->gripRadius, trail->direction.vx);
                trail->grip.vz = trail->lastGrip.vz - FIXED_MUL(trail->gripRadius, trail->direction.vz);
                trail->tip.vx = trail->lastTip.vx - FIXED_MUL(trail->tipRadius, trail->direction.vx);
                trail->tip.vz = trail->lastTip.vz - FIXED_MUL(trail->tipRadius, trail->direction.vz);
                trail->gripRadius += trail->gripStep;
                trail->tipRadius += trail->tipStep;
                MagicRotateAboutAxis(i << 7, &trail->rotation, &trail->axis);
                ApplyMatrixSV(&trail->rotation, &trail->grip, &trail->grip);
                ApplyMatrixSV(&trail->rotation, &trail->tip, &trail->tip);
                g_MagicDeathArcs[i].grip.vx = trail->grip.vx + center->vx;
                g_MagicDeathArcs[i].grip.vz = trail->grip.vz + center->vz;
                g_MagicDeathArcs[i].tip.vx = trail->tip.vx + center->vx;
                g_MagicDeathArcs[i].tip.vz = trail->tip.vz + center->vz;
                g_MagicDeathArcs[i].grip.vy = g_MagicDeathArcs[i].tip.vy = trail->grip.vy;
                arcs++;
            }
            steps--;
        } else {
            steps = 0;
        }
        g_MagicDeathArcs[arcs].grip = g_MagicDeathBlades[read].grip;
        g_MagicDeathArcs[arcs].tip = g_MagicDeathBlades[read].tip;
        steps += 2;
        g_MagicDeathBlades[write].grip.vx += FIXED_MUL(trail->direction.vx, 800);
        g_MagicDeathBlades[write].grip.vz += FIXED_MUL(trail->direction.vz, 800);
        g_MagicDeathBlades[write].tip.vx += FIXED_MUL(trail->direction.vx, 1600);
        g_MagicDeathBlades[write].tip.vz += FIXED_MUL(trail->direction.vz, 1600);
        trail->colors[TRAIL_LAST_FADED] = trail->colors[TRAIL_FADED];
        j = 0x1000 / total * step;
        SetFarColor(0x78, 0x1A, 0x1A);
        DpqColor((CVECTOR*)&trail->colors[TRAIL_COLOR], j, (CVECTOR*)&trail->colors[TRAIL_FADED]);
        SetRotMatrix(&g_BattleWorldView.m);
        SetTransMatrix(&g_BattleWorldView.m);
        arcs = 0x1000 / steps;
        color = trail->colors[TRAIL_LAST_FADED];
        for (i = 1; i < steps; i++) {
            for (j = 0; j < DEATH_POINTS; j++) {
                trail->lastPoints[j] = trail->points[j];
                trail->lastDepths[j] = trail->depths[j];
            }
            MagicProjectDeathPoints(trail, &g_MagicDeathArcs[i].grip, &g_MagicDeathArcs[i].tip);
            j = arcs * i;
            count = color;
            SetFarColor(((CVECTOR*)&trail->colors[TRAIL_FADED])->r, ((CVECTOR*)&trail->colors[TRAIL_FADED])->g,
                        ((CVECTOR*)&trail->colors[TRAIL_FADED])->b);
            DpqColor((CVECTOR*)&trail->colors[TRAIL_LAST_FADED], j, (CVECTOR*)&color);
            MagicAddDeathRibbon(trail, color, count);
        }
    }
}
