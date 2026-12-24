//! PSYQ=3.3 CC1=2.6.3
#include "vahamut0.h"

extern ModelRenderDesc g_MagicGlobeDesc;
extern MATRIX g_MagicGlobeMat;

// One colour behind the face
void MagicDrawBgFlash(void) {
    Vahamut0Effect* effect = CURRENT_EFFECT;

    AddPrim(&g_cDb->ot[0xFFF], &g_MagicBgTiles[g_MagicBgFlip]);
    g_MagicBgFlip ^= 1;
    if (!g_BattlePaused) {
        effect->frame++;
        if (effect->frame >= 70) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// The face of Bahamut from near: two models that come up, open and grow.
void MagicDrawFace(void) {
    Vahamut0Effect* effect = CURRENT_EFFECT;
    u_long* file;
    s32 frame;
    s32 t;
    s32 x;
    s32 y;
    s32 weight;
    s32 scale;

    if (effect->frame == 0) {
        g_MagicFaceModelA.model = (s32*)FILE_PART(g_MagicFaceFile, 2);
        file = g_MagicFaceFile;
        g_MagicFaceModelB.model = (s32*)FILE_PART(file, 3);
        g_MagicFaceDeltasA = (u8*)FILE_PART(file, 5);
        g_MagicFaceDeltasB = (u8*)FILE_PART(file, 6);
    }

    frame = effect->frame;
    if (frame < 40) {
        t = (frame << 12) / 40;
        weight = 0;
        x = ((t * 40) >> 12) - 40;
        y = (-(t * 40) >> 12) - 256;
        g_MagicFaceMatA.t[0] = x;
        g_MagicFaceMatA.t[1] = y;
        g_MagicFaceMatA.t[2] = 0x1000;
        g_MagicFaceMatB.t[0] = x;
        g_MagicFaceMatB.t[1] = y;
        g_MagicFaceMatB.t[2] = 0x1000;
        scale = 0x1000;
    } else {
        frame -= 40;
        if (frame < 15) {
            if (frame == 0) {
                g_MagicFaceMatA.t[1] = g_MagicFaceMatB.t[1] = -296;
                g_MagicFaceMatA.t[0] = g_MagicFaceMatB.t[0] = 0;
                g_MagicFaceMatA.t[2] = g_MagicFaceMatB.t[2] = 0x1000;
            }
            t = (frame << 12) / 15;
            scale = ((t * 0x600) >> 12) + 0x1000;
            weight = MagicEaseCamera(t, -0x2F0);
            g_MagicFaceRotA.vx = ((weight * 0x800) >> 12) + 0x400;
            weight = MagicEaseCamera(t, -0x2F0);
            g_MagicFaceRotB.vx = ((weight * 0x600) >> 12) + 0x400;
            weight = MagicEaseCamera(t, 0x3FF);
        } else {
            effect->startFrame = EFFECT_DONE;
            return;
        }
    }

    g_MagicFaceScale->vx = g_MagicFaceScale->vy = g_MagicFaceScale->vz = scale;
    RotMatrixYXZ(&g_MagicFaceRotA, &g_MagicFaceMatA);
    ScaleMatrix(&g_MagicFaceMatA, g_MagicFaceScale);
    SetRotMatrix(&g_MagicFaceMatA);
    SetTransMatrix(&g_MagicFaceMatA);
    g_BattlePrim =
        MagicAddMorphedPrims(&g_MagicFaceModelA, &g_cDb->ot[0xFFF], 0, g_BattlePrim, g_MagicFaceDeltasA, weight);
    g_MagicFaceScale->vx = g_MagicFaceScale->vy = g_MagicFaceScale->vz = scale;
    RotMatrixYXZ(&g_MagicFaceRotB, &g_MagicFaceMatB);
    ScaleMatrix(&g_MagicFaceMatB, g_MagicFaceScale);
    SetRotMatrix(&g_MagicFaceMatB);
    SetTransMatrix(&g_MagicFaceMatB);
    g_BattlePrim =
        MagicAddMorphedPrims(&g_MagicFaceModelB, &g_cDb->ot[0xFFF], 0, g_BattlePrim, g_MagicFaceDeltasB, weight);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

// A turning gleam over the face that flashes up after ten frames.
void MagicDrawGleam(void) {
    Vahamut0Effect* effect = CURRENT_EFFECT;
    s32 frame;

    if (effect->frame == 0) {
        g_MagicGleamModel.model = (s32*)FILE_PART(g_MagicFaceFile, 4);
    }

    frame = effect->frame;
    if (frame < 10) {
        if (!g_BattlePaused) {
            effect->frame++;
        }
        return;
    }
    frame -= 10;
    if (frame < 5) {
        frame = (frame << 12) / 5;
        g_MagicGleamWork->scale.vx = g_MagicGleamWork->scale.vy = g_MagicGleamWork->scale.vz =
            (frame * 0x400) >> 12;
    } else {
        frame -= 5;
        if (frame < 5) {
            frame = (frame << 12) / 5;
            g_MagicGleamWork->scale.vx = g_MagicGleamWork->scale.vy = g_MagicGleamWork->scale.vz =
                ((0x1000 - frame) * 0x400) >> 12;
        } else {
            effect->startFrame = EFFECT_DONE;
            return;
        }
    }

    frame = (effect->frame << 12) / 10;
    g_MagicGleamWork->rotation.vx = 0;
    g_MagicGleamWork->rotation.vy = 0;
    g_MagicGleamWork->rotation.vz = (frame * 0x600) >> 12;
    RotMatrixYXZ(&g_MagicGleamWork->rotation, &g_MagicGleamWork->matrix);
    g_MagicGleamWork->matrix.t[0] = 0;
    g_MagicGleamWork->matrix.t[1] = -296;
    g_MagicGleamWork->matrix.t[2] = 0x1000;
    ScaleMatrix(&g_MagicGleamWork->matrix, &g_MagicGleamWork->scale);
    SetRotMatrix(&g_MagicGleamWork->matrix);
    SetTransMatrix(&g_MagicGleamWork->matrix);
    g_BattlePrim = BattleModelAddPrims(&g_MagicGleamModel, &g_cDb->ot[0xFFE], 0, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

// A globe over the face grows out of nothing until it covers the picture.
void MagicDrawGlobe(void) {
    Vahamut0Effect* effect = CURRENT_EFFECT;
    s32 frame = effect->frame;

    if (frame < 45) {
        s32 s = ((MagicEaseCamera((frame << 12) / 45, -0x2F0) * 992) >> 12) + 16;
        g_MagicGlobeMat.m[2][2] = s;
        g_MagicGlobeMat.m[1][1] = s;
        g_MagicGlobeMat.m[0][0] = s;
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }

    SetRotMatrix(&g_MagicGlobeMat);
    SetTransMatrix(&g_MagicGlobeMat);
    g_BattlePrim = BattleModelAddPrims(&g_MagicGlobeDesc, &g_cDb->ot[4094], 0, g_BattlePrim);

    if (!g_BattlePaused) {
        effect->frame++;
    }
}
