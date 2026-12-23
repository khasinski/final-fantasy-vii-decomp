//! PSYQ=3.3 CC1=2.6.3
// The model engine of the field with names of the world map.
#define KAWAI_PART KAWAI_PART_MODEL
#define KawaiLightingApplyToModel WmCalculateModelLighting
#define KawaiLightingApplyToPolyColor WmCalculatePartLighting
#define KawaiApplyBoneTransform WmUpdateModelPacket
#define KawaiRenderClippedPart WmUpdatePacketForModelPartWithMatrixes
#define clipped_verts g_WorldKawaiClippedVertices
#define kawai_work g_WorldKawaiWork
#define normal_table g_WorldKawaiNormals
#define g_FieldCurrentRenderData g_WorldKawaiOt
#define g_FieldPrimitiveBufferIndex g_WorldKawaiBufferIndex
#include "../../PREVIEWS/overlays/field/field_kawai_char_model.c"
