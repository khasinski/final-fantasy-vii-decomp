//! PSYQ=3.3 CC1=2.6.3
#include "knights.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR vel;
    s16 pad14[6];
} KnightSparkEffect;

extern KnightSparkEffect g_BattleEffectSlots[];

void MagicUpdateImpactSpark(void);

void MagicSpawnImpactSparks(SVECTOR* origin) {
    SVECTOR pos;
    SVECTOR rot;
    VECTOR diff;
    MATRIX mat;
    KnightSparkEffect* spark;
    s32 i;
    s32 j;

    if (!g_BattlePaused) {
        for (i = 0; i < 10; i++) {
            if ((g_MagicTargets >> i) & 1) {
                for (j = 0; j < 3; j++) {
                    spark = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateImpactSpark)];
                    MagicGetBoneLocalPos(i, g_BattleModels[i].boneIndices[0], &pos);
                    spark->pos = pos;
                    diff.vx = pos.vx - origin->vx;
                    diff.vy = pos.vy - origin->vy;
                    diff.vz = pos.vz - origin->vz;
                    VectorNormalS(&diff, &pos);
                    pos.vx >>= 4;
                    pos.vy >>= 4;
                    pos.vz >>= 4;
                    rot.vx = (rand() % 512) - 256;
                    rot.vy = (rand() % 512) - 256;
                    rot.vz = (rand() % 512) - 256;
                    RotMatrixYXZ(&rot, &mat);
                    ApplyMatrixSV(&mat, &pos, &spark->vel);
                }
            }
        }
    }
}
