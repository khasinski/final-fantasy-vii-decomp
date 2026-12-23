//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

typedef struct SatanMeshNode {
    s32 active;
    s32 pad[2];
} SatanMeshNode;

typedef struct SatanMeshState {
    u32* data;
} SatanMeshState;

extern s32 g_MagicSatanFlags2[14][9];
extern s32 g_MagicSatanCount;
extern SatanMeshNode g_MagicSatanNodes[1042];

extern void* MagicSatanMeshPass1(SatanMeshState* state, void* base, void* end);
extern void MagicSatanMeshPass2(SatanMeshState* state, void* base, void* result);

void MagicSatanRenderMesh(SatanMeshState* state) {
    s32 i;
    s32 j;
    u32* data;
    void* base;
    void* res;

    g_MagicSatanCount = 0;
    for (i = 0; i < 14; i++) {
        for (j = 8; j >= 0; j--) {
            g_MagicSatanFlags2[i][j] = 1;
        }
    }
    for (i = 0; i < 1042; i++) {
        g_MagicSatanNodes[i].active = 1;
    }

    data = state->data;
    base = data + 1;
    res = MagicSatanMeshPass1(state, base, (u8*)base + *data);
    MagicSatanMeshPass2(state, base, res);
}
