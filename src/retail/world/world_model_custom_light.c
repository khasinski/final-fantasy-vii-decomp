//! PSYQ=3.3 CC1=2.6.3
// The model engine of the field with names of the world map.
#define KAWAI_PART KAWAI_PART_LIGHT
#define KawaiSetCustomLightToModelPkts WmUpdateModelLighting
#define KawaiSetVertexColorFromLighting WmUpdatePartLighting
#define g_KawaiNormals g_WorldKawaiNormals
#define g_FieldCurrentRenderData g_WorldKawaiOt
#define g_FieldPrimitiveBufferIndex g_WorldKawaiBufferIndex
#include "../../PREVIEWS/overlays/field/field_kawai_char_model.c"

s32 WmGetModelTotalRenderPacketSize(FieldModel* model) {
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
