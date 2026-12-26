//! PSYQ=3.3 CC1=2.6.3
// The model engine of the field. Here it draws into an ordering table instead of the render data of the field.
#define KAWAI_PART KAWAI_PART_CLIP
#define g_FieldCurrentRenderData g_KawaiOt
#include "../../PREVIEWS/overlays/field/field_kawai_char_model.c"
