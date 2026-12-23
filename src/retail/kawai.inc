# Model renderer of CHOCOBO and HIGHWAY: the code of the field engine with variables of the module.
.set g_FieldCurrentRenderData, g_KawaiOt
.set g_FieldPrimitiveBufferIndex, g_KawaiBufferIndex
.set g_FieldSinCosTable, g_KawaiSinCos

.include "src/PREVIEWS/overlays/field/field_model_draw.s"

.globl KawaiDrawModel
.globl KawaiBuildBoneMatrices
.set KawaiDrawModel, FieldModelPrepareRender
.set KawaiBuildBoneMatrices, FieldModelAnimCalcMtrxs
