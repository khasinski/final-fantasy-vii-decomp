#include <common.h>

// SAMPLER keeps the meshes of a unit as word pointers. The first word
// gives the number of vertex bytes before the primitive header.
typedef struct {
    s16 triangleCount;
    s16 tpage;
} BattleModelPrimHeader;

s32 BattleModelAddTexturePage(s32* model, s32 page) {
    u8* vertices = (u8*)(model + 1);
    BattleModelPrimHeader* header = (BattleModelPrimHeader*)(vertices + model[0]);
    s32 result = page + header->tpage;

    *(volatile s16*)&header->tpage = result;
    return result;
}
