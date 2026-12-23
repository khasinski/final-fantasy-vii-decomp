# Model renderer of CHOCOBO and HIGHWAY: the code of the field engine with variables of the module.
#
# field_model_draw.s explains the routines, their registers and the scratchpad:
#   KawaiDrawModel          = FieldModelPrepareRender: loads the matrix of each visible part and draws the part
#                             with FieldModelAddToRender
#   KawaiBuildBoneMatrices  = FieldModelAnimCalcMtrxs: bone matrices of one animation frame
# kawai_model.h declares them for the C code.

# Ordering table, index of the frame buffer (0 or 1) and table of {sine, cosine}
.set g_FieldCurrentRenderData, g_KawaiOt
.set g_FieldPrimitiveBufferIndex, g_KawaiBufferIndex
.set g_FieldSinCosTable, g_KawaiSinCos

.include "src/PREVIEWS/overlays/field/field_model_draw.s"

.globl KawaiDrawModel
.globl KawaiBuildBoneMatrices
.set KawaiDrawModel, FieldModelPrepareRender
.set KawaiBuildBoneMatrices, FieldModelAnimCalcMtrxs
