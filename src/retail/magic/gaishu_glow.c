//! PSYQ=3.3 CC1=2.6.3
#define MAGIC_CAMERA_RECHECK_PAUSE // g_BattlePaused is volatile here too
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR rotation;
    s16 pad14[5];
    s16 caster;
} MagicGlowEffect;

extern MagicGlowEffect g_BattleEffectSlots[];
extern s16 g_MagicTargets;
extern SVECTOR g_MagicCenter;
extern u_long g_MagicTexture[];

void MagicDrawDome(void);
void MagicDrawRing(void);

// A line of light that runs in to the middle within 10 frames.
void MagicDrawRay(void) {
    MATRIX matrix;
    SVECTOR start;
    SVECTOR end;
    s32 flag;
    s32 depth;
    MagicGlowEffect* effect = CURRENT_EFFECT;
    LINE_G2* line;
    s32 z;

    RotMatrixYXZ(&effect->rotation, &matrix);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    start.vz = (10 - effect->frame) * 800;
    start.vx = start.vy = 0;
    RotTransSV(&start, &start, &flag);
    end.vz = (10 - effect->frame) * 200;
    end.vx = end.vy = 0;
    RotTransSV(&end, &end, &flag);
    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    line = g_MagicPrimBuffer;
    SetLineG2(line);
    SetSemiTrans(line, 1);
    z = RotTransPers(&start, (s32*)&line->x0, &depth, &flag);
    if (z > 0) {
        line->r0 = line->g0 = line->b0 = 0;
        line->r1 = line->g1 = line->b1 = 128;
        RotTransPers(&end, (s32*)&line->x1, &depth, &flag);
        AddPrim(&g_cDb->ot[z >> 2], line);
        g_MagicPrimBuffer = line + 1;
    }
    if (!g_BattlePaused) {
        if (++effect->frame == 10) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// Fewer and fewer rays come in, under a dome of light.
void MagicUpdateGlow(void) {
    MagicGlowEffect* effect = CURRENT_EFFECT;
    MagicGlowEffect* child;
    SVECTOR unused[3];
    s16 i;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 20) {
        g_AkaoCmd.opcode = 0x21;
        g_AkaoCmd.params[0] = BattleEntityGetStereoPan(g_MagicTargets);
        g_AkaoCmd.params[1] = 0x130;
        g_AkaoCmd.params[2] = 0x145;
        AkaoExec();
    }
    if (effect->frame == 30) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawRing)];
        child->pos.vx = g_MagicCenter.vx;
        child->pos.vy = g_MagicCenter.vy;
        child->pos.vz = g_MagicCenter.vz;
        g_BattleStageFarColor.r = g_BattleStageFarColor.g = 0;
        g_BattleStageFarColor.b = 0x40;
        BattleFixedPointRampUpdateInit(0x1000, 10);
    }
    if (effect->frame >= 20 && effect->frame < 80) {
        for (i = 0; i < (80 - effect->frame) / 10; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawRay)];
            child->pos.vx = g_MagicCenter.vx;
            child->pos.vy = g_MagicCenter.vy;
            child->pos.vz = g_MagicCenter.vz;
            child->rotation.vx = 0;
            child->rotation.vy = rand() % 4096;
            child->rotation.vz = 0;
        }
    }
    if (effect->frame == 40) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawDome)];
        child->pos.vx = g_MagicCenter.vx;
        child->pos.vy = g_MagicCenter.vy;
        child->pos.vz = g_MagicCenter.vz;
    }
    if (effect->frame == 80) {
        for (i = 0; i < 10; i++) {
            if ((g_MagicTargets >> i) & 1) {
                BattleQueueTargetImpact(i);
            }
        }
    }
    if (++effect->frame == 100) {
        effect->startFrame = EFFECT_DONE;
        BattleFixedPointRampUpdateInit(0, 10);
    }
}
