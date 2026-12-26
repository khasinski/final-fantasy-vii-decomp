//! PSYQ=3.3 CC1=2.6.3
// The model engine of the field. Here it draws into an ordering table instead of the render data of the field.
#define KAWAI_PART KAWAI_PART_LIGHT
#define g_FieldCurrentRenderData g_KawaiOt
#include "../../PREVIEWS/overlays/field/field_kawai_char_model.c"

s32 WorldGetModelTotalRenderPacketSize(FieldModel* model) {
    FieldModelPart* part;
    s32 size;
    u32 i;

    size = model->boneCount * sizeof(MATRIX);
    part = (FieldModelPart*)(model->partsOffset + model->modelData);
    for (i = 0; i < model->partCount; i++) {
        size += part->packetBufferSize * 2;
        part++;
    }
    return size;
}
