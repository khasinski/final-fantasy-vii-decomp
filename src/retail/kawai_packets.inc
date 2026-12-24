#include "kawai_model.h"
#include <psxsdk/inline_c.h>

// The packets of a model are made by the code of the field engine.
#define FieldModelCreatePktsAndScale KawaiInitModel
#define FieldModelCreatePktsForPart KawaiCreatePartPackets
#define FieldModelScaleModel KawaiScaleModel
#include "../PREVIEWS/overlays/field/field_model_packets.inc"
