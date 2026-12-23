//! PSYQ=3.3 CC1=2.6.3
#include "death.h"

#define DEATH_BLADE_BONE 6

extern SVECTOR g_MagicDeathGrip;
extern SVECTOR g_MagicDeathTip;

void MagicProjectDeathBlade(MagicDeathTrail* trail, SVECTOR* grip, SVECTOR* tip) {
    trail->depth = RotTransPers(grip, &trail->points[0], &trail->depthCue, &trail->flag);
    RotTransPers(tip, &trail->points[1], &trail->depthCue, &trail->flag);
}

// A line from the grip to the tip. Not used.
void MagicAddDeathLine(MagicDeathTrail* trail, SVECTOR* grip, SVECTOR* tip, s32 color) {
    LINE_G2* prim;

    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    prim = g_MagicPrimBuffer;
    trail->depth = RotTransPers(grip, (int*)&prim->x0, &trail->depthCue, &trail->flag);
    RotTransPers(tip, (int*)&prim->x1, &trail->depthCue, &trail->flag);
    *(s32*)&prim->r0 = color;
    *(s32*)&prim->r1 = color;
    setLineG2(prim);
    setSemiTrans(prim, 1);
    addPrim(&g_cDb->ot[trail->depth >> 2], prim);
    prim++;
    g_MagicPrimBuffer = prim;
}

// From the space of a bone, which holds the view, to the battle's.
void MagicGetBonePoint(MATRIX* bone, SVECTOR* point, SVECTOR* out) {
    SVECTOR offset;
    MATRIX view;
    MATRIX matrix;

    offset.vx = bone->t[0] - g_BattleWorldView.m.t[0];
    offset.vy = bone->t[1] - g_BattleWorldView.m.t[1];
    offset.vz = bone->t[2] - g_BattleWorldView.m.t[2];
    TransposeMatrix(&g_BattleWorldView.m, &view);
    ApplyMatrixSV(&view, &offset, &offset);
    MulMatrix0(&view, bone, &matrix);
    ApplyMatrixSV(&matrix, point, out);
    out->vx += offset.vx;
    out->vy += offset.vy;
    out->vz += offset.vz;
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
    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    SetFarColor(0x68, 0x28, 0x28);
    count = g_MagicDeathBladeRead;
    total = g_MagicDeathBladeCount;
    trail->colors[TRAIL_FADED] = 16;
    trail->colors[TRAIL_COLOR] = 16;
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
        trail->colors[TRAIL_LAST_FADED] = trail->colors[TRAIL_FADED];
        MagicProjectDeathBlade(trail, &g_MagicDeathBlades[read].grip, &g_MagicDeathBlades[read].tip);
        MagicDrawDeathTrail(trail, step, total);
    }
}
