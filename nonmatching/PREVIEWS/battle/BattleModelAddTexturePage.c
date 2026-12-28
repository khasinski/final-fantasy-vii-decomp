#include "battle/battle_private.h"

// The mesh begins with the byte length of the vertices. The texture page
// follows the triangle count. Store the low halfword and return the full sum.
s32 BattleModelAddTexturePage(BattleModelMesh* model, s32 page) {
    u8* vertices = model->vertices;
    BattleModelPrimHeader* header = (BattleModelPrimHeader*)(vertices + model->vertexBytes);
    s32 result = page + header->tpage;

    *(volatile s16*)&header->tpage = result;
    return result;
}
