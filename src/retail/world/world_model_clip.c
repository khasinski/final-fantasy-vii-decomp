//! PSYQ=3.3 CC1=2.6.3
// The model engine of the field with names of the world map.
#define KAWAI_PART KAWAI_PART_CLIP
#define KawaiClipByPlane WmClipModelByPlane
#define KawaiRenderClippedPart WmUpdatePacketForModelPartWithMatrixes
#define g_KawaiClippedVertices g_WorldKawaiClippedVertices
#define g_KawaiWork g_WorldKawaiWork
#define g_KawaiNormals g_WorldKawaiNormals
#define g_FieldCurrentRenderData g_WorldKawaiOt
#define g_FieldPrimitiveBufferIndex g_WorldKawaiBufferIndex
#include "../../PREVIEWS/overlays/field/field_kawai_char_model.c"
