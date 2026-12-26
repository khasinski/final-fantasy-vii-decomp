#include "kawai_model.h"
#include <gte.h>

// The scaling of a model is the code of the field engine.
#include "../PREVIEWS/overlays/field/field_model_scale.c"

// So is the operation that adds a colour. These modules use it to light a model.
// The index is an array of one here.
#define g_KawaiBufferIndex g_KawaiBufferIndex[0]
#include "../PREVIEWS/overlays/field/field_kawai_add_color.inc"
#undef g_KawaiBufferIndex
