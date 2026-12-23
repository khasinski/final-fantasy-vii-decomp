//! PSYQ=3.3 CC1=2.6.3
#include "knights.h"

extern KnightSpriteEffect g_BattleEffectSlots[];
extern SpriteRenderDesc g_MagicEmber;
extern SpriteAnim g_MagicEmberFrames;

// A spark that flies away from an impact: it slows down on its way.
void MagicDrawEmber(void) {
    KnightSpriteEffect* effect = CURRENT_EFFECT;

    MagicSetSpriteMatrix(&effect->pos, 0x6000, 0);
    g_MagicEmber.frameIndex = effect->frame;
    g_BattlePrim = BattleSpriteAnimAdd(&g_MagicEmber, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->frame++;
        if (effect->frame >= (u8)g_MagicEmberFrames.frameCount) {
            effect->startFrame = EFFECT_DONE;
            return;
        }
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        effect->velocity.vx = (effect->velocity.vx * 15) >> 4;
        effect->velocity.vy = (effect->velocity.vy * 15) >> 4;
        effect->velocity.vz = (effect->velocity.vz * 15) >> 4;
    }
}

void MagicSpawnImpactSparks(SVECTOR* origin) {
    SVECTOR pos;
    SVECTOR rot;
    VECTOR diff;
    MATRIX mat;
    KnightSpriteEffect* spark;
    s32 i;
    s32 j;

    if (!g_BattlePaused) {
        for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
            if ((g_MagicTargets >> i) & 1) {
                for (j = 0; j < 3; j++) {
                    spark = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawEmber)];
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
                    ApplyMatrixSV(&mat, &pos, &spark->velocity);
                }
            }
        }
    }
}

// Fades the stage for one frame and brings it back in seven.
void MagicStepRamp(void) {
    KnightSpriteEffect* effect = CURRENT_EFFECT;

    if (!g_BattlePaused) {
        if (effect->frame == 0) {
            BattleFixedPointRampInit(1);
        } else if (effect->frame == 1) {
            BattleFixedPointRampReconfigure(7);
            effect->startFrame = EFFECT_DONE;
        }
        effect->frame++;
    }
}

void MagicSpawnImpactFromBone(KnightModel* knight) {
    SVECTOR pos;

    MagicGetKnightPart(&knight->bones[knight->swordBone].m, &pos);
    MagicSpawnImpactSparks(&pos);
}
