# Model renderer of CHOCOBO and HIGHWAY: the code of the field engine with variables of the module.
#
# field_model_draw.s explains the routines, their registers and the scratchpad:
#   KawaiDrawModel          = FieldModelPrepareRender: loads the matrix of each visible part and draws the part
#                             with FieldModelAddToRender
#   KawaiBuildBoneMatrices  = FieldModelAnimCalcMtrxs: bone matrices of one animation frame
# kawai_model.h declares them for the C code.
#
# Signs of handwritten code: what no function has that is compiled from C in the overlays of the American version
# (309,540 instructions, 34,936 branches and jumps).
#
#   routine                  bytes  sign
#   FieldModelPrepareRender    672  a stack frame of 60 bytes; the ABI and gcc keep $sp a multiple of 8
#   FieldModelAddToRender     2376  eight loads in delay slots of branches and jumps
#   FieldModelAnimCalcMtrxs   2248  one trapping "sub"
# GTE commands without the two "nop" of the SDK macros in front of them: 0 of 4, 11 of 14 and 12 of 24.

# Ordering table, index of the frame buffer (0 or 1) and table of {sine, cosine}
.set g_FieldCurrentRenderData, g_KawaiOt
.set g_FieldPrimitiveBufferIndex, g_KawaiBufferIndex
.set g_FieldSinCosTable, g_KawaiSinCos

.include "src/PREVIEWS/overlays/field/field_model_draw.s"

.globl KawaiDrawModel
.globl KawaiBuildBoneMatrices
.set KawaiDrawModel, FieldModelPrepareRender
.set KawaiBuildBoneMatrices, FieldModelAnimCalcMtrxs
