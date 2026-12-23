//! PSYQ=3.3 CC1=2.6.3
// The model engine of the field with names of the world map.
#define KawaiScaleModel WmScaleModelAll
#define KawaiScaleVertices WmScaleModelVertexes
#define KawaiScaleAnimationTranslations WmScaleModelAnimations
#define KawaiLightModel WmApplyModelLightingToPacket
#define KawaiLightPart WmApplyPolyLightingToPacket
#define g_KawaiBufferIndex g_WorldKawaiBufferIndex
#include "../kawai_lighting.inc"
