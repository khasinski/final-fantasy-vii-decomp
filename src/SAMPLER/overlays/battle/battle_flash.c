//! PSYQ=3.3 CC1=2.6.3 COMM=true
#include "battle/battle_menu.h"
#undef BOX

s32 g_BattleBurstModel[51] = {
    64, -18022400, 65286, -131072, 65412, -17957114, 0, -65660, 0, -17957080, 65411, -65644, 65474, -17956989, 65320,
    -65598, 65428, 3866624, 6, 524344, 48, 2068315758, -2139161008, 8421440, 3670056, 3145760, 2068315758,
    -2139161008, 8421440, 2621464, 2097168, 2068315760, -2139161008, 8421440, 3145784, 8, 2068315728, -26312640,
    8421502, 2097192, 3145784, 2068315728, -26312640, 8421502, 1048600, 2097192, 2068315728, -26181568, 8421502, 0,
    0,
};
s32 g_BattlePillarModel[51] = {
    64, -32899072, 65286, -131072, 65286, -32833786, 0, -65786, 0, -32833752, 65411, -65752, 65411, -32833661, 65320,
    -65661, 65320, 3866624, 6, 524344, 48, 2064121662, -2143355136, 8421376, 3670056, 3145760, 2064121662,
    -2143355136, 8421376, 2621464, 2097168, 2064121662, -2143355136, 8421376, 3145784, 8, 2064121600, -12681216,
    8421438, 2097192, 3145784, 2064121600, -12681216, 8421438, 1048600, 2097192, 2064121600, -12681216, 8421438, 0,
    0,
};
MATRIX g_BattleBurstMatrix = {
    {
        {16384},
        {0, 16384},
        {0, 0, 16384},
    },
    {0},
};
MATRIX g_BattlePillarGrowMatrix = {
    {
        {0},
    },
    {0},
};

// Draws a quarter of a round model four times, mirrored into the other quarters.
void BattleDrawPillar(MATRIX* m, s32* model, s32 flags, s32 fade) {
    SetRotMatrix(m);
    SetTransMatrix(m);
    g_BattlePrim = BattleSceneModelAddPrims(model, g_CurrentDb->ot, 12, g_BattlePrim, flags, fade, 0, NULL, NULL);
    SetRotMatrix(m);
    g_BattlePrim = BattleSceneModelAddPrims(model, g_CurrentDb->ot, 12, g_BattlePrim, flags | MODEL_MIRROR_X, fade, 0, NULL,
                                            NULL);
    SetRotMatrix(m);
    g_BattlePrim = BattleSceneModelAddPrims(model, g_CurrentDb->ot, 12, g_BattlePrim, flags | MODEL_MIRROR_Z, fade, 0, NULL,
                                            NULL);
    SetRotMatrix(m);
    g_BattlePrim = BattleSceneModelAddPrims(model, g_CurrentDb->ot, 12, g_BattlePrim, flags | MODEL_MIRROR_X | MODEL_MIRROR_Z,
                                       fade, 0, NULL, NULL);
}

void BattlePillarBurstTick(void) {
    MATRIX m;
    BattlePillarSlot* slot = &g_BattleDetachedSlots[g_BattleDetachedCursor].pillar;
    s16 fade;

    g_BattleBurstMatrix.m[0][0] = g_BattleBurstMatrix.m[2][2] = slot->frame * 3 * 512;
    g_BattleBurstMatrix.m[1][1] = slot->frame * 3 * 1024;
    if (slot->frame < 8) {
        fade = 0;
    } else if (slot->frame < 16) {
        g_BattleBurstMatrix.m[1][1] = 0x6000;
        fade = (slot->frame - 8) << 9;
    }
    g_BattleBurstMatrix.t[0] = g_BattleModels[slot->actor].rootTrans.vx;
    g_BattleBurstMatrix.t[1] = g_BattleModels[slot->actor].rootTrans.vy;
    g_BattleBurstMatrix.t[2] = g_BattleModels[slot->actor].rootTrans.vz;
    CompMatrix(&g_BattleWorldView.m, &g_BattleBurstMatrix, &m);
    SetFarColor(0, 0, 0);
    BattleDrawPillar(&m, g_BattleBurstModel, MODEL_CUE_TEXTURED | MODEL_SEMI_TRANS, fade);
    if (g_BattlePaused == 0) {
        if (++slot->frame == 16) {
            slot->id = -1;
        }
    }
}

// Starts a burst every four frames.
void BattleBurstTrailTick(void) {
    BattlePillarSlot* slot = &g_BattleDetachedSlots[g_BattleDetachedCursor].pillar;
    BattlePillarSlot* burst;

    if (g_BattlePaused == 0) {
        if (!(slot->frame & 3)) {
            burst = &g_BattleDetachedSlots[BattleDetachedRegister(BattlePillarBurstTick)].pillar;
            burst->pos = slot->pos;
            burst->actor = slot->actor;
        }
        if (++slot->frame == 13) {
            slot->id = -1;
        }
    }
}

void BattleSpawnBurstTrail(s32 actor) {
    BattlePillarSlot* slot = &g_BattleDetachedSlots[BattleDetachedRegister(BattleBurstTrailTick)].pillar;

    slot->pos = g_BattleModels[actor].rootTrans;
    slot->actor = actor;
}

void BattlePillarGrowTick(void) {
    MATRIX m;
    BattlePillarSlot* slot;

    slot = &g_BattleDetachedSlots[g_BattleDetachedCursor].pillar;
    g_BattlePillarGrowMatrix.m[1][1] = rsin(slot->frame << 7) + FP12_ONE;
    g_BattlePillarGrowMatrix.m[0][0] = g_BattlePillarGrowMatrix.m[2][2] = slot->frame * 1024;
    g_BattlePillarGrowMatrix.t[0] = g_BattleModels[slot->actor].rootTrans.vx;
    g_BattlePillarGrowMatrix.t[1] = g_BattleModels[slot->actor].rootTrans.vy;
    g_BattlePillarGrowMatrix.t[2] = g_BattleModels[slot->actor].rootTrans.vz;
    CompMatrix(&g_BattleWorldView.m, &g_BattlePillarGrowMatrix, &m);
    SetFarColor(0, 0, 0);
    BattleDrawPillar(&m, g_BattlePillarModel, MODEL_CUE_TEXTURED | MODEL_SEMI_TRANS, 0);
    if (g_BattlePaused == 0) {
        if (++slot->frame == 16) {
            slot->id = -1;
        }
    }
}

// Starts a pillar every four frames.
void BattlePillarTrailTick(void) {
    BattlePillarSlot* slot = &g_BattleDetachedSlots[g_BattleDetachedCursor].pillar;
    BattlePillarSlot* pillar;

    if (g_BattlePaused == 0) {
        if (!(slot->frame & 3)) {
            pillar = &g_BattleDetachedSlots[BattleDetachedRegister(BattlePillarGrowTick)].pillar;
            pillar->pos = slot->pos;
            pillar->actor = slot->actor;
        }
        if (++slot->frame == 13) {
            slot->id = -1;
        }
    }
}

void BattleSpawnPillarTrail(s32 actor) {
    BattlePillarSlot* slot = &g_BattleDetachedSlots[BattleDetachedRegister(BattlePillarTrailTick)].pillar;

    slot->pos = g_BattleModels[actor].rootTrans;
    slot->actor = actor;
}
