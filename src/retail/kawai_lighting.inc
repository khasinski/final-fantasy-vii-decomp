#include "kawai_model.h"
#include <gte.h>

// The scaling of a model is the code of the field engine.
#define FieldModelScaleModel KawaiScaleModel
#define FieldModelScalePartVrtxs KawaiScaleVertices
#define FieldModelScaleAnimTranslat KawaiScaleAnimationTranslations
#include "../PREVIEWS/overlays/field/field_model_scale.c"

// So is the operation that adds a colour. These modules use it to light a model.
#define KawaiAddColorToModel KawaiLightModel
#define KawaiAddColorToPart KawaiLightPart
#define g_FieldPrimitiveBufferIndex g_KawaiBufferIndex[0]
#include "../PREVIEWS/overlays/field/field_kawai_add_color.inc"
