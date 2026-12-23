//! PSYQ=3.3 CC1=2.6.3
#include "lv4jibak.h"
#include <psxsdk/inline_c.h>

extern VECTOR g_MagicForward;
extern SVECTOR g_MagicCasterPos; // pad: set once it is known
extern s32 g_MagicArcCount;
extern s32* g_MagicPageTask;
extern u_long g_MagicTexture[];

void MagicSelectPage(void);

// The arc swings to one side of the straight way to the target, as a sine wave.
void MagicStartArc(s32 target, s32 caster) {
    ArcWork* work = ARC_WORK;
    MagicArcEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateArc)];
    MagicArc* arc;
    s32 radius;
    s32 random;
    s32 count;
    s32 value;
    s32 i;

    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &effect->pos);
    radius = g_BattleModels[target].collisionRadius + 0xE0;
    if (radius > 0x4F2) {
        radius = 0x4F2;
    }
    effect->radius = radius;
    effect->size = (radius << 12) / 300;
    effect->arc = g_MagicArcCount;
    effect->timer = 0;
    effect->state = ARC_FADE_IN;
    effect->target = target;
    arc = &g_MagicArcs[g_MagicArcCount++];
    if (!g_MagicCasterPos.pad) {
        BattleGetPartPosition(caster, g_BattleModels[caster].boneIndices[0], &g_MagicCasterPos);
        g_MagicCasterPos.vy = 0;
        g_MagicCasterPos.pad = true;
    }
    random = rand();
    arc->direction.vx = effect->pos.vx - g_MagicCasterPos.vx;
    arc->direction.vy = 0;
    arc->direction.vz = effect->pos.vz - g_MagicCasterPos.vz;
    if (random & 1) {
        arc->side.vx = -arc->direction.vz;
        arc->side.vz = arc->direction.vx;
    } else {
        arc->side.vx = arc->direction.vz;
        arc->side.vz = -arc->direction.vx;
    }
    arc->side.vy = 0;
    value = VectorNormal(&arc->direction, &arc->direction);
    VectorNormal(&arc->side, &arc->side);
    i = SquareRoot0(value);
    work->lastOtz = random % 140 + 200;
    radius /= 3;
    work->amplitude = radius + random % radius;
    work->phase = work->phaseStep = 0x1000 / (random % 12 + 16);
    work->points[0] = g_MagicCasterPos;
    work->points[1] = effect->pos;
    work->vectors[1].vx = (arc->direction.vx * work->lastOtz) >> 12;
    work->vectors[1].vy = 0;
    work->vectors[1].vz = (arc->direction.vz * work->lastOtz) >> 12;
    work->vectors[2] = arc->side;
    count = i / work->lastOtz + 1;
    if (count > 32) {
        count = 32;
    }
    arc->count = count;
    count++;
    arc->nodes[0].pos = work->points[0];
    for (i = 1; i < count; i++) {
        work->points[0].vx += work->vectors[1].vx;
        work->points[0].vz += work->vectors[1].vz;
        value = (rsin(work->phase) * work->amplitude) >> 12;
        work->points[2].vx = work->points[0].vx + ((value * work->vectors[2].vx) >> 12);
        work->points[2].vy = 0;
        work->points[2].vz = work->points[0].vz + ((value * work->vectors[2].vz) >> 12);
        arc->nodes[i].pos = work->points[2];
        work->vectors[0].vx = work->points[2].vx - arc->nodes[i - 1].pos.vx;
        work->vectors[0].vy = 0;
        work->vectors[0].vz = work->points[2].vz - arc->nodes[i - 1].pos.vz;
        VectorNormal(&work->vectors[0], &work->vectors[0]);
        arc->nodes[i].angle = MagicGetRotationAxis(&g_MagicForward, &work->vectors[0], &work->vectors[3]);
        arc->nodes[i].axis = work->vectors[3];
        work->phase += work->phaseStep;
    }
    arc->nodes[0].axis = arc->nodes[1].axis;
    arc->nodes[0].angle = arc->nodes[1].angle;
}

void MagicStart(s32 targets, s32 caster) {
    g_MagicPageTask = (s32*)&g_BattleEffectSlots[BattleEffectRegister(MagicSelectPage)];
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    MagicAnimationRegister(targets, caster, 1, MagicStartArc);
    g_MagicCasterPos.pad = false;
    g_MagicArcCount = 0;
    BattleAkaoCommand(0x20, BattleEntityGetStereoPan(targets), 0x116);
}
