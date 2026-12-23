//! PSYQ=3.3 CC1=2.6.3
#include "reito.h"

extern s32 g_MagicIceSize;            // of the vertex pool
extern SVECTOR g_MagicIceVertices[]; // the pool, the count of shards and the shards
extern s16 g_MagicShardOrder[SHARD_COUNT];
extern s16 g_MagicShardFalls[SHARD_COUNT];
extern SVECTOR g_MagicShardOffsets[SHARD_COUNT];
extern s16 g_MagicNextShard;
extern SVECTOR g_MagicIceAngles;
extern VECTOR g_MagicIceScale;
extern ModelRenderDesc g_MagicIce;
extern s32* g_MagicIceModels[9];
extern ModelRenderDesc g_MagicWind;
extern VECTOR g_MagicBeamScale;
extern ModelRenderDesc g_MagicBeam;
extern SVECTOR g_MagicBeamAngles;

// The ice grows around the target, then falls apart from below.
void MagicDrawIce(void) {
    MATRIX view;
    MATRIX spin;
    MagicFreezeEffect* effect = CURRENT_EFFECT;
    MagicShardFace* faces;
    s32 shard;
    s16 i;

    RotMatrixYXZ(&g_MagicIceAngles, &view);
    ScaleMatrix(&view, &g_MagicIceScale);
    view.t[0] = effect->pos.vx;
    view.t[1] = effect->pos.vy;
    view.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &view, &view);
    SetFarColor(0, 0, 0);
    if (effect->frame < FALL_FRAME) {
        SetRotMatrix(&view);
        SetTransMatrix(&view);
        g_MagicIce.model = g_MagicIceModels[effect->frame < 16 ? effect->frame >> 1 : 7];
        g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicIce, g_cDb->ot, 12, g_MagicPrimBuffer);
    } else {
        RotMatrixYXZ(&g_MagicIceAngles, &spin);
        g_MagicPrimBuffer = MagicAddScatteredPrims(&g_MagicIce, (ScatterBucket*)g_cDb->ot, 12, g_MagicPrimBuffer,
                                                   g_MagicShardOffsets, &view, &spin);
    }
    if (!g_BattlePaused) {
        if (effect->frame >= FALL_FRAME) {
            if (g_MagicNextShard != SHARD_COUNT) {
                for (i = 0; i < 4; i++) {
                    shard = g_MagicShardOrder[g_MagicNextShard];
                    g_MagicNextShard++;
                    g_MagicShardFalls[shard] = 1;
                }
            }
            faces = (MagicShardFace*)((s32*)g_MagicIceVertices + 1);
            faces = (MagicShardFace*)((u8*)faces + g_MagicIceSize);
            for (i = 0; i < SHARD_COUNT; i++) {
                if (g_MagicShardFalls[i] == 1) {
                    g_MagicShardOffsets[i].vy += 20;
                    if (faces[i].grey != 0) {
                        faces[i].grey -= 0x10;
                    }
                }
            }
        }
        effect->frame++;
        if (effect->frame == 60) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// Two layers of wind turning against each other come down on the target.
void MagicDrawWind(void) {
    MATRIX matrix;
    MATRIX unused;
    SVECTOR angles;
    VECTOR scale;
    MagicFreezeEffect* effect = CURRENT_EFFECT;
    MagicFreezeEffect* spark;
    s16 i;

    angles.vx = angles.vz = 0;
    angles.vy = effect->frame << 8;
    RotMatrixYXZ(&angles, &matrix);
    scale.vy = 0x3000;
    scale.vx = scale.vz = (rsin(effect->frame << 7) * 0x4000 + 0x2000) >> 12;
    ScaleMatrix(&matrix, &scale);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicWind, g_cDb->ot, 12, g_MagicPrimBuffer);
    angles.vx = angles.vz = 0;
    angles.vy = -effect->frame << 8;
    RotMatrixYXZ(&angles, &matrix);
    scale.vx = scale.vz = (rsin(effect->frame << 7) * 0x3000 + 0x2000) >> 12;
    ScaleMatrix(&matrix, &scale);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicWind, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->pos.vy += 190;
        for (i = 0; i < 3; i++) {
            spark = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawOrbitSpark)];
            spark->pos.vx = effect->pos.vx;
            spark->pos.vz = effect->pos.vz;
            spark->pos.vy = effect->pos.vy;
            spark->angle = rand() % 0x1000;
            spark->radius = (rsin(effect->frame << 7) * 800 + 400) >> 12;
        }
        effect->frame++;
        if (effect->frame == 15) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawBeam(void) {
    MATRIX matrix;
    MATRIX unused;
    MagicFreezeEffect* effect = CURRENT_EFFECT;

    RotMatrix(&g_MagicBeamAngles, &matrix);
    MulMatrix0(&g_MagicHeading, &matrix, &matrix);
    ScaleMatrix(&matrix, &g_MagicBeamScale);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicBeam, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        effect->frame++;
        if (effect->frame == 7) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
