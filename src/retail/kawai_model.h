#ifndef MINI_KAWAI_MODEL_H
#define MINI_KAWAI_MODEL_H

// KAWAI packet creation, bone transforms and lighting shared by HIGHWAY and
// CHOCOBO. Based on the US model routines in Xeeynamo/ff7-decomp.
#include <game.h>

extern u8 g_KawaiBufferIndex[1];
extern OT_TYPE* g_KawaiOt;

u8* KawaiInitModel(FieldModel* model, u8* nextFree, s32 modelId);
u8* KawaiCreatePartPackets(FieldModelPart* part, u8* nextFree, s32 relocate, s32 modelId);
void KawaiScaleModel(FieldModel* model, s16 scale, s32 force);
void KawaiScaleVertices(FieldModelPart* part, s16 scale, s32 force);
void KawaiScaleAnimationTranslations(FieldModelAnimation* animation, s16 scale, s32 force);
// params: red, green and blue as s16, then KAWAI_LIGHT_ALL to light also the packets that are in no ordering table.
#define KAWAI_LIGHT_ALL 1
s32 KawaiLightModel(FieldModel* model, u8* params);
void KawaiLightPart(FieldModelPart* part, s16 r, s16 g, s16 b);

void KawaiDrawModel(FieldModel* model);
// The first word of the scratchpad tells KawaiBuildBoneMatrices what to apply besides the rotation of the bones:
// the translations of the animation, and the place and rotation of the model.
#define KAWAI_MOVE_BONES 1
#define KAWAI_PLACE_MODEL 2
void KawaiBuildBoneMatrices(FieldModel* model, MATRIX* matrix, s32 animationId, s32 frame);

#endif
