//! PSYQ=3.3 CC1=2.6.3
#include "death.h"

// The red trail that the blade of the scythe leaves in the air. A swing keeps the last places of the blade in a ring;
// the parts between them fade with their age. The blow at one target leaves straight quads, the sweep over a group
// leaves arcs around the reaper that drift outwards.
#define DEATH_POINTS 9 // along a blade
#define DEATH_BLADE_BONE 6

// Of the sweep: from the reaper to both ends of the blade, and how far these drift in a frame.
#define FAN_INNER 300
#define FAN_OUTER 4400
#define FAN_HEIGHT 700
#define FAN_INNER_SPEED 800
#define FAN_OUTER_SPEED 1600
#define ARC_SHIFT 7 // an arc is an angle of 0x80

#define FIXED_MUL(a, b) (((a) * (b)) >> 12)

enum { TRAIL_DARK, TRAIL_COLOR, TRAIL_LAST_COLOR };

// Works out the trail between two blades, in the scratchpad.
typedef struct {
    s32 pad0;
    s32 depthCue;
    s32 depth;
    s32 flag;
    SVECTOR grip; // these two relative to the middle of the swing
    SVECTOR tip;
    SVECTOR lastGrip;
    SVECTOR lastTip;
    s32 points[10];
    s32 depths[10];
    s32 lastPoints[10];
    s32 lastDepths[10];
    s32 lastDepth;
    s32 colors[3]; // of the oldest blade, of this one and of the one before
    s32 gripRadius;
    s32 tipRadius;
    s32 gripStep;
    s32 tipStep;
    MATRIX rotation;
    VECTOR direction;
    VECTOR nextDirection;
    VECTOR axis;
} MagicDeathTrail;

#define DEATH_TRAIL ((MagicDeathTrail*)0x1F800000)

typedef struct {
    SVECTOR grip;
    SVECTOR tip;
} MagicDeathArc;

extern SVECTOR g_MagicDeathGrip; // both ends of the blade, in the space of its bone
extern SVECTOR g_MagicDeathTip;
extern MagicDeathArc g_MagicDeathArcs[];

// After a blade is written: goes on to the next place of the ring, and drops the oldest blade when it is full.
#define KEEP_BLADE()                                                                                                   \
    write++;                                                                                                           \
    count++;                                                                                                           \
    if (count >= DEATH_SLASHES) {                                                                                      \
        count = DEATH_SLASHES;                                                                                         \
    }                                                                                                                  \
    if (write >= DEATH_SLASHES) {                                                                                      \
        write = 0;                                                                                                     \
    }                                                                                                                  \
    if (write == read) {                                                                                               \
        g_MagicDeathBlades[write].tip.pad = 0;                                                                         \
        count--;                                                                                                       \
        read = write + 1;                                                                                              \
        if (count < 0) {                                                                                               \
            count = 0;                                                                                                 \
        }                                                                                                              \
        if (read >= DEATH_SLASHES) {                                                                                   \
            read = 0;                                                                                                  \
        }                                                                                                              \
    }                                                                                                                  \
    g_MagicDeathBladeWrite = write;                                                                                    \
    g_MagicDeathBladeRead = read;                                                                                      \
    g_MagicDeathBladeCount = count;

// No new blade: the oldest one goes.
#define DROP_BLADE()                                                                                                   \
    if (g_MagicDeathBladeRead != g_MagicDeathBladeWrite) {                                                             \
        read = g_MagicDeathBladeRead;                                                                                  \
        g_MagicDeathBlades[read].tip.pad = 0;                                                                          \
        read++;                                                                                                        \
        if (read >= DEATH_SLASHES) {                                                                                   \
            read = 0;                                                                                                  \
        }                                                                                                              \
        g_MagicDeathBladeRead = read;                                                                                  \
    }

void MagicUpdateDeathTrail(s32 swinging) {
    MagicDeathTrail* trail = DEATH_TRAIL;
    SVECTOR grip;
    SVECTOR tip;
    s32 write; // also the older of two blades
    s32 read;  // also the newer one
    s32 count; // also the first blade
    s32 step;
    s32 total;

    MagicGetBonePoint(&g_BattleModels[EFFECT_MODEL_SLOT].boneTransforms[DEATH_BLADE_BONE].m, &g_MagicDeathGrip, &grip);
    MagicGetBonePoint(&g_BattleModels[EFFECT_MODEL_SLOT].boneTransforms[DEATH_BLADE_BONE].m, &g_MagicDeathTip, &tip);
    if (swinging) {
        write = g_MagicDeathBladeWrite;
        read = g_MagicDeathBladeRead;
        count = g_MagicDeathBladeCount;
        g_MagicDeathBlades[write].grip = grip;
        g_MagicDeathBlades[write].tip = tip;
        g_MagicDeathBlades[write].tip.pad = 1;
        KEEP_BLADE();
    } else {
        DROP_BLADE();
    }
    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    SetFarColor(0x68, 0x28, 0x28);
    count = g_MagicDeathBladeRead;
    total = g_MagicDeathBladeCount;
    trail->colors[TRAIL_COLOR] = 16;
    trail->colors[TRAIL_DARK] = 16;
    MagicProjectDeathBlade(trail, &g_MagicDeathBlades[count].grip, &g_MagicDeathBlades[count].tip);
    for (step = 1, write = count;; step++, write++) {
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
        trail->lastPoints[0] = trail->points[0];
        trail->lastPoints[1] = trail->points[1];
        trail->lastDepth = trail->depth;
        trail->colors[TRAIL_LAST_COLOR] = trail->colors[TRAIL_COLOR];
        MagicProjectDeathBlade(trail, &g_MagicDeathBlades[read].grip, &g_MagicDeathBlades[read].tip);
        MagicDrawDeathTrail(trail, step, total);
    }
}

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
    grip.vx = g_MagicDeathPos.vx + FIXED_MUL(trail->direction.vx, FAN_INNER);
    grip.vz = g_MagicDeathPos.vz + FIXED_MUL(trail->direction.vz, FAN_INNER);
    tip.vx = g_MagicDeathPos.vx + FIXED_MUL(trail->direction.vx, FAN_OUTER);
    tip.vz = g_MagicDeathPos.vz + FIXED_MUL(trail->direction.vz, FAN_OUTER);
    grip.vy = tip.vy = g_MagicDeathPos.vy - FAN_HEIGHT;
    if (swinging) {
        if (!g_BattlePaused) {
            write = g_MagicDeathBladeWrite;
            read = g_MagicDeathBladeRead;
            count = g_MagicDeathBladeCount;
            g_MagicDeathBlades[write].grip = grip;
            g_MagicDeathBlades[write].tip = tip;
            g_MagicDeathBlades[write].tip.pad = 1;
            g_MagicDeathBlades[write].direction = trail->direction;
            KEEP_BLADE();
        }
    } else {
        DROP_BLADE();
    }
    trail->colors[TRAIL_COLOR] = 16;
    trail->colors[TRAIL_DARK] = 16;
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
        steps = color >> ARC_SHIFT;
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
                MagicRotateAboutAxis(i << ARC_SHIFT, &trail->rotation, &trail->axis);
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
        g_MagicDeathBlades[write].grip.vx += FIXED_MUL(trail->direction.vx, FAN_INNER_SPEED);
        g_MagicDeathBlades[write].grip.vz += FIXED_MUL(trail->direction.vz, FAN_INNER_SPEED);
        g_MagicDeathBlades[write].tip.vx += FIXED_MUL(trail->direction.vx, FAN_OUTER_SPEED);
        g_MagicDeathBlades[write].tip.vz += FIXED_MUL(trail->direction.vz, FAN_OUTER_SPEED);
        trail->colors[TRAIL_LAST_COLOR] = trail->colors[TRAIL_COLOR];
        j = 0x1000 / total * step;
        SetFarColor(0x78, 0x1A, 0x1A);
        DpqColor((CVECTOR*)&trail->colors[TRAIL_DARK], j, (CVECTOR*)&trail->colors[TRAIL_COLOR]);
        SetRotMatrix(&g_BattleWorldView.m);
        SetTransMatrix(&g_BattleWorldView.m);
        arcs = 0x1000 / steps;
        color = trail->colors[TRAIL_LAST_COLOR];
        for (i = 1; i < steps; i++) {
            for (j = 0; j < DEATH_POINTS; j++) {
                trail->lastPoints[j] = trail->points[j];
                trail->lastDepths[j] = trail->depths[j];
            }
            MagicProjectDeathPoints(trail, &g_MagicDeathArcs[i].grip, &g_MagicDeathArcs[i].tip);
            j = arcs * i;
            count = color;
            SetFarColor(((CVECTOR*)&trail->colors[TRAIL_COLOR])->r, ((CVECTOR*)&trail->colors[TRAIL_COLOR])->g,
                        ((CVECTOR*)&trail->colors[TRAIL_COLOR])->b);
            DpqColor((CVECTOR*)&trail->colors[TRAIL_LAST_COLOR], j, (CVECTOR*)&color);
            MagicAddDeathRibbon(trail, color, count);
        }
    }
}
