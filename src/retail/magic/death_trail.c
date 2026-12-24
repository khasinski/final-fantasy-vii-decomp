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

extern SVECTOR g_MagicDeathPoints[DEATH_POINTS];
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

// Eight quads between the points of the last two calls below.
void MagicAddDeathRibbon(MagicDeathTrail* trail, s32 color, s32 lastColor) {
    POLY_G4* prim = g_MagicPrimBuffer;
    s32 depth;
    s32 next;
    s32 i;

    for (i = 0; i < DEATH_POINTS - 1; prim++) {
        next = i + 1;
        depth = trail->depths[i] + trail->depths[next] + trail->lastDepths[i] + trail->lastDepths[next];
        *(s32*)&prim->x0 = trail->points[next];
        *(s32*)&prim->x1 = trail->points[i];
        *(s32*)&prim->x2 = trail->lastPoints[next];
        *(s32*)&prim->x3 = trail->lastPoints[i];
        depth >>= 4;
        *(s32*)&prim->r0 = color;
        *(s32*)&prim->r1 = color;
        *(s32*)&prim->r2 = lastColor;
        *(s32*)&prim->r3 = lastColor;
        setPolyG4(prim);
        setSemiTrans(prim, 1);
        addPrim(&g_cDb->ot[depth], prim);
        i = next;
    }
    g_MagicPrimBuffer = prim;
}

// Halves the way from the grip to the tip three times, all at the height of the grip.
void MagicProjectDeathPoints(MagicDeathTrail* trail, SVECTOR* grip, SVECTOR* tip) {
    s32 i;

    g_MagicDeathPoints[0] = *grip;
    g_MagicDeathPoints[8] = *tip;
    g_MagicDeathPoints[4].vx = (g_MagicDeathPoints[0].vx + g_MagicDeathPoints[8].vx) >> 1;
    g_MagicDeathPoints[4].vz = (g_MagicDeathPoints[0].vz + g_MagicDeathPoints[8].vz) >> 1;
    g_MagicDeathPoints[2].vx = (g_MagicDeathPoints[0].vx + g_MagicDeathPoints[4].vx) >> 1;
    g_MagicDeathPoints[2].vz = (g_MagicDeathPoints[0].vz + g_MagicDeathPoints[4].vz) >> 1;
    g_MagicDeathPoints[6].vx = (g_MagicDeathPoints[4].vx + g_MagicDeathPoints[8].vx) >> 1;
    g_MagicDeathPoints[6].vz = (g_MagicDeathPoints[4].vz + g_MagicDeathPoints[8].vz) >> 1;
    g_MagicDeathPoints[1].vx = (g_MagicDeathPoints[0].vx + g_MagicDeathPoints[2].vx) >> 1;
    g_MagicDeathPoints[1].vz = (g_MagicDeathPoints[0].vz + g_MagicDeathPoints[2].vz) >> 1;
    g_MagicDeathPoints[3].vx = (g_MagicDeathPoints[2].vx + g_MagicDeathPoints[4].vx) >> 1;
    g_MagicDeathPoints[3].vz = (g_MagicDeathPoints[2].vz + g_MagicDeathPoints[4].vz) >> 1;
    g_MagicDeathPoints[5].vx = (g_MagicDeathPoints[4].vx + g_MagicDeathPoints[6].vx) >> 1;
    g_MagicDeathPoints[5].vz = (g_MagicDeathPoints[4].vz + g_MagicDeathPoints[6].vz) >> 1;
    g_MagicDeathPoints[7].vx = (g_MagicDeathPoints[6].vx + g_MagicDeathPoints[8].vx) >> 1;
    g_MagicDeathPoints[7].vz = (g_MagicDeathPoints[6].vz + g_MagicDeathPoints[8].vz) >> 1;
    for (i = 0; i < DEATH_POINTS; i++) {
        g_MagicDeathPoints[i].vy = grip->vy;
        trail->depths[i] = RotTransPers(&g_MagicDeathPoints[i], &trail->points[i], &trail->depthCue, &trail->flag);
    }
}

// The quad between a blade and the one before it, in two given colors. Not used.
void MagicAddDeathQuad(MagicDeathTrail* trail, s32 color, s32 lastColor) {
    POLY_G4* prim = g_MagicPrimBuffer;
    s32 depth = (trail->lastDepth + trail->depth) >> 3;

    *(s32*)&prim->x0 = trail->points[1];
    *(s32*)&prim->x1 = trail->points[0];
    *(s32*)&prim->x2 = trail->lastPoints[1];
    *(s32*)&prim->x3 = trail->lastPoints[0];
    *(s32*)&prim->r0 = color;
    *(s32*)&prim->r1 = color;
    *(s32*)&prim->r2 = lastColor;
    *(s32*)&prim->r3 = lastColor;
    setPolyG4(prim);
    setSemiTrans(prim, 1);
    addPrim(&g_cDb->ot[depth], prim);
    prim++;
    g_MagicPrimBuffer = prim;
}

// The same quad for a blade of the swing: the step sets how far its color is on the way from dark to red.
void MagicDrawDeathTrail(MagicDeathTrail* trail, s32 step, s32 count) {
    POLY_G4* prim;
    s32 depth;
    s32 color;
    s32 lastColor;

    DpqColor((CVECTOR*)&trail->colors[TRAIL_DARK], 0x1000 / count * step, (CVECTOR*)&trail->colors[TRAIL_COLOR]);
    prim = g_MagicPrimBuffer;
    color = trail->colors[TRAIL_COLOR];
    lastColor = trail->colors[TRAIL_LAST_COLOR];
    depth = (trail->lastDepth + trail->depth) >> 3;
    *(s32*)&prim->x0 = trail->points[0];
    *(s32*)&prim->x1 = trail->points[1];
    *(s32*)&prim->x2 = trail->lastPoints[0];
    *(s32*)&prim->x3 = trail->lastPoints[1];
    *(s32*)&prim->r0 = color;
    *(s32*)&prim->r1 = color;
    *(s32*)&prim->r2 = lastColor;
    *(s32*)&prim->r3 = lastColor;
    setPolyG4(prim);
    setSemiTrans(prim, 1);
    addPrim(&g_cDb->ot[depth], prim);
    prim++;
    g_MagicPrimBuffer = prim;
}

void MagicProjectDeathBlade(MagicDeathTrail* trail, SVECTOR* grip, SVECTOR* tip) {
    trail->depth = RotTransPers(grip, &trail->points[0], &trail->depthCue, &trail->flag);
    RotTransPers(tip, &trail->points[1], &trail->depthCue, &trail->flag);
}
