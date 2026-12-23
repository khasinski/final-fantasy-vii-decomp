//! PSYQ=3.3 FORCE_MEM=true FORCE_ADDR=true COMM=true

#include <common.h>
#include <libgte.h>

enum {
    JET_MODEL_SHARD = 60,
    JET_MODEL_SPARKLE = 63,
    JET_OBJ_IMPACT = 202,
    JET_OBJ_FRAGMENT = 203,
    JET_AWARD_SPARKLE_BURST = 1,
    JET_AWARD_SHARD_BURST = 2,
    JET_AWARD_TILT = 3,
    JET_AWARD_NO_DEBRIS = 4,
    JET_AWARD_SPARKLE_SHOWER = 5,
};

typedef struct {
    /* 0x00 */ u8 pad00[0x28];
    /* 0x28 */ s16 modelId;
} JetNode;

typedef struct {
    /* 0x00 */ s32 points;
    /* 0x04 */ s32 pad04[9];
    /* 0x28 */ s32 awardMode;
    /* 0x2C */ s32 awardTilt;
    /* 0x30 */ s32 unk30;
    /* 0x34 */ s32 pad34[5];
    /* 0x48 */ s32 deathSfx;
    /* 0x4C */ s32 pad4C;
} JetCommonParams;

typedef struct {
    /* 0x00 */ s32 type;
    /* 0x04 */ s32 hit;
    /* 0x08 */ s32 modelId;
    /* 0x0C */ s32 life;
    /* 0x10 */ s32 needsInit;
    /* 0x14 */ u8 pad14[0x3C];
    /* 0x50 */ JetCommonParams common;
} JetObjectState;

typedef struct {
    /* 0x00 */ VECTOR position;
    /* 0x10 */ u8 pad10[8];
    /* 0x18 */ SVECTOR rotation;
    /* 0x20 */ u8 pad20[8];
    /* 0x28 */ JetObjectState state;
    /* 0xC8 */ u8 padC8[0x0C];
    /* 0xD4 */ JetNode* node;
} JetObject;

extern s16 g_JetPopupTimer;
extern s16 g_JetPopupPoints;
extern s16 g_JetPopupModelId;
extern s32 g_JetScore;
extern u8 g_JetScorePopupAlternate;
extern SVECTOR g_JetPopupRot;
extern JetObject g_JetSpawnTemplate;

s32 rand(void);
void JetPlaySfx(s16 soundId);
s16 JetObjectAlloc(JetObject* templateObj, s16 scheduled);

static inline void JetObjectCreateUnscheduled(s16 x, s16 y, s16 z, s16 type, s16 modelId) {
    g_JetSpawnTemplate.position.vx = x;
    g_JetSpawnTemplate.position.vy = y;
    g_JetSpawnTemplate.position.vz = z;
    g_JetSpawnTemplate.state.type = type;
    g_JetSpawnTemplate.state.needsInit = 1;
    g_JetSpawnTemplate.state.modelId = modelId;
    g_JetSpawnTemplate.state.hit = 0;
    g_JetSpawnTemplate.state.common.unk30 = 0;
    JetObjectAlloc(&g_JetSpawnTemplate, 0);
}

void JetObjectAwardPoints(JetObject* obj) {
    JetObjectState* objState = &obj->state;
    s32 i;

    if (objState->common.awardMode == JET_AWARD_SPARKLE_BURST) {
        s32 points;

        g_JetScore += objState->common.points;
        JetPlaySfx(objState->common.deathSfx);
        objState->life = 0;
        for (i = 0; i < 3; i++) {
            JetObjectCreateUnscheduled(
                obj->position.vx, obj->position.vy, obj->position.vz, JET_OBJ_IMPACT, rand() % 3 + JET_MODEL_SPARKLE);
        }
        g_JetPopupModelId = obj->node->modelId;
        points = objState->common.points;
        g_JetPopupPoints = points;
        g_JetPopupTimer = 100;
        g_JetScorePopupAlternate = 1;
        g_JetPopupRot.vx = 0;
        g_JetPopupRot.vy = 0;
        g_JetPopupRot.vz = 0;
    }
    if (objState->common.awardMode == JET_AWARD_SHARD_BURST) {
        s32 points;

        g_JetScore += objState->common.points;
        JetPlaySfx(objState->common.deathSfx);
        objState->life = 0;
        for (i = 0; i < 3; i++) {
            JetObjectCreateUnscheduled(
                obj->position.vx, obj->position.vy, obj->position.vz, JET_OBJ_FRAGMENT, rand() % 3 + JET_MODEL_SHARD);
        }
        g_JetPopupModelId = obj->node->modelId;
        points = objState->common.points;
        g_JetPopupPoints = points;
        g_JetPopupTimer = 100;
        g_JetScorePopupAlternate = 1;
        g_JetPopupRot.vx = 0;
        g_JetPopupRot.vy = 0;
        g_JetPopupRot.vz = 0;
    }
    if (objState->common.awardMode == JET_AWARD_TILT) {
        s32 points;

        g_JetScore += objState->common.points;
        points = objState->common.awardTilt;
        obj->rotation.vx += points;
    }
    if (objState->common.awardMode == JET_AWARD_NO_DEBRIS) {
        s32 points;

        g_JetScore += objState->common.points;
        JetPlaySfx(objState->common.deathSfx);
        objState->life = 0;
        g_JetPopupModelId = obj->node->modelId;
        points = objState->common.points;
        g_JetPopupPoints = points;
        g_JetPopupTimer = 100;
        g_JetScorePopupAlternate = 1;
        g_JetPopupRot.vx = 0;
        g_JetPopupRot.vy = 0;
        g_JetPopupRot.vz = 0;
    }
    if (objState->common.awardMode == JET_AWARD_SPARKLE_SHOWER) {
        s32 points;

        g_JetScore += objState->common.points;
        JetPlaySfx(objState->common.deathSfx);
        objState->life = 0;
        for (i = 0; i < 100; i++) {
            JetObjectCreateUnscheduled(
                obj->position.vx, obj->position.vy, obj->position.vz, JET_OBJ_FRAGMENT, rand() % 3 + JET_MODEL_SPARKLE);
        }
        g_JetPopupModelId = obj->node->modelId;
        points = objState->common.points;
        g_JetPopupPoints = points;
        g_JetPopupTimer = 100;
        g_JetScorePopupAlternate = 1;
        g_JetPopupRot.vx = 0;
        g_JetPopupRot.vy = 0;
        g_JetPopupRot.vz = 0;
    }
}
