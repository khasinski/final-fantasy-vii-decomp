//! PSYQ=3.5
#include "common.h"
#include <libgte.h>

// PushMatrix and PopMatrix keep a byte offset, in steps of sizeof(MATRIX).
// Only the first word of the save area is used for the return address.
u32 g_MatrixSaveArea[3] = {0};
int g_MatrixStackOffset = 0;
MATRIX g_MatrixStack[20] = {0};

// The two error branches address adjacent strings at offsets 0 and 49.
char g_MatrixMessages[128] =
    "Error: Can't push matrix,stack(max 20) is full!\n\0"
    "Error: Can't pop matrix,stack is empty!\n\0"
    "This function is not implemented.\n";
