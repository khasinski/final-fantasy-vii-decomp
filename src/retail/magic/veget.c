//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define FLOOR_SPARKLES 5

typedef struct {
    s16 target;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    SVECTOR rotation;
    s16 gravity;
    s16 pad1E;
} MagicThrowEffect;

typedef struct {
    SVECTOR pos;
    MATRIX matrix;
} MagicScratch;

typedef struct {
    SVECTOR from;
    SVECTOR to;
} MagicThrowPath;

extern MagicThrowEffect g_BattleEffectSlots[];
extern ModelRenderDesc g_MagicItem;
extern ModelRenderDesc g_MagicShadow;
extern MATRIX g_MagicShadowMatrix;
extern MagicScratch* g_MagicScratch;
extern MagicThrowPath* g_MagicThrowPath;
extern s32* g_MagicItemModel;
extern s32 g_MagicItem0[];
extern s32 g_MagicItem1[];
extern s32 g_MagicItem2[];
extern s32 g_MagicItem3[];
extern s32 g_MagicItem4[];
extern s32 g_MagicItem5[];
extern s32 g_MagicItem6[];
extern s32 g_MagicItem7[];

void MagicStart();
void BattleSpawnSparkleEffect(SVECTOR* pos, s16 scaleX, s16 scaleY);

void MagicStartItem0(void) {
    g_MagicItemModel = g_MagicItem0;
    MagicStart();
}

void MagicStartItem1(void) {
    g_MagicItemModel = g_MagicItem1;
    MagicStart();
}

void MagicStartItem2(void) {
    g_MagicItemModel = g_MagicItem2;
    MagicStart();
}

void MagicStartItem3(void) {
    g_MagicItemModel = g_MagicItem3;
    MagicStart();
}

void MagicStartItem4(void) {
    g_MagicItemModel = g_MagicItem4;
    MagicStart();
}

void MagicStartItem5(void) {
    g_MagicItemModel = g_MagicItem5;
    MagicStart();
}

void MagicStartItem6(void) {
    g_MagicItemModel = g_MagicItem6;
    MagicStart();
}

void MagicStartItem7(void) {
    g_MagicItemModel = g_MagicItem7;
    MagicStart();
}

// Dropped on the target, bounces once and fades.
void MagicDrawItem(void) {
    MagicThrowEffect* effect = CURRENT_EFFECT;
    s32 angle;
    s32 frame;
    s32 i;

    if (effect->frame == 0) {
        g_MagicItem.flags = MODEL_PRIM_PACKET_BITS | MODEL_DEPTH_CUE;
        g_MagicItem.color = 0;
        g_MagicShadow.color = 0;
        g_MagicItem.model = g_MagicItemModel;
    }
    RotMatrix(&effect->rotation, &g_MagicScratch->matrix);
    g_MagicScratch->matrix.t[0] = g_MagicShadowMatrix.t[0] = effect->pos.vx;
    g_MagicScratch->matrix.t[1] = effect->pos.vy;
    g_MagicScratch->matrix.t[2] = g_MagicShadowMatrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &g_MagicScratch->matrix, &g_MagicScratch->matrix);
    SetRotMatrix(&g_MagicScratch->matrix);
    SetTransMatrix(&g_MagicScratch->matrix);
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicItem, g_cDb->ot, 12, g_MagicPrimBuffer);
    g_MagicShadowMatrix.t[1] = 0;
    CompMatrix(&g_BattleWorldView.m, &g_MagicShadowMatrix, &g_MagicScratch->matrix);
    SetRotMatrix(&g_MagicScratch->matrix);
    SetTransMatrix(&g_MagicScratch->matrix);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicShadow, g_cDb->otShadow, 0, g_MagicPrimBuffer);
    if (g_BattlePaused) {
        return;
    }
    frame = effect->frame;
    if (frame < 15) {
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        effect->velocity.vy += effect->gravity;
    } else {
        frame -= 15;
        if (frame < 4) {
            if (frame == 0) {
                effect->velocity.vx /= 4;
                effect->velocity.vy = -60;
                effect->velocity.vz /= 4;
                for (i = 0; i < FLOOR_SPARKLES; i++) {
                    angle = (i << 12) / FLOOR_SPARKLES + rand() % 819;
                    g_MagicScratch->pos.vx = effect->pos.vx + ((rsin(angle) * 100) >> 12);
                    g_MagicScratch->pos.vy = 0;
                    g_MagicScratch->pos.vz = effect->pos.vz + ((rcos(angle) * 100) >> 12);
                    BattleSpawnSparkleEffect(&g_MagicScratch->pos, 0x1000, 0x1000);
                }
                BattleAkaoCommand(AKAO_PLAY_SOUND, BattlePositionToStereoPan(&effect->pos), 0xCC);
            }
            effect->pos.vx += effect->velocity.vx;
            effect->pos.vy += effect->velocity.vy;
            effect->pos.vz += effect->velocity.vz;
            effect->velocity.vy += 30;
        } else {
            frame -= 4;
            if (frame < 10) {
                if (frame == 0) {
                    for (i = 0; i < FLOOR_SPARKLES; i++) {
                        angle = (i << 12) / FLOOR_SPARKLES + rand() % 819;
                        g_MagicScratch->pos.vx = effect->pos.vx + ((rsin(angle) * 100) >> 12);
                        g_MagicScratch->pos.vy = 0;
                        g_MagicScratch->pos.vz = effect->pos.vz + ((rcos(angle) * 100) >> 12);
                        BattleSpawnSparkleEffect(&g_MagicScratch->pos, 0x1000, 0x1000);
                    }
                    effect->pos.vy = 0;
                }
            } else {
                frame -= 10;
                if (frame < 10) {
                    if (frame == 0) {
                        g_MagicItem.flags |= MODEL_SEMI_TRANS;
                    }
                    g_MagicItem.color = g_MagicShadow.color = (frame << 12) / 10;
                } else {
                    BattleQueueTargetImpact(effect->target);
                    effect->target = EFFECT_DONE;
                    return;
                }
            }
        }
    }
    effect->frame++;
}

void MagicAttachTarget(s32 target, s32 caster) {
    MagicThrowEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawItem)];

    effect->target = target;
    BattleGetPartPosition(caster, g_BattleModels[caster].boneIndices[0], &g_MagicThrowPath->from);
    effect->pos = g_MagicThrowPath->from;
    g_MagicThrowPath->to.vx = g_BattleModels[target].rootTrans.vx -
                             ((rsin(g_BattleModels[target].rootRot.vy) *
                               (g_BattleModels[target].collisionRadius + 300)) >>
                              12);
    g_MagicThrowPath->to.vy = 0;
    g_MagicThrowPath->to.vz = g_BattleModels[target].rootTrans.vz -
                             ((rcos(g_BattleModels[target].rootRot.vy) *
                               (g_BattleModels[target].collisionRadius + 300)) >>
                              12);
    effect->velocity.vx = (g_MagicThrowPath->to.vx - g_MagicThrowPath->from.vx) / 16;
    effect->velocity.vy = -200;
    effect->velocity.vz = (g_MagicThrowPath->to.vz - g_MagicThrowPath->from.vz) / 16;
    effect->gravity = (2800 - g_MagicThrowPath->from.vy) / 98;
    effect->rotation.vx = effect->rotation.vy = effect->rotation.vz = 0;
}
