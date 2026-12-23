//! PSYQ=3.3 CC1=2.6.3
// The tunnels between the attacks and the wall that breaks at the end.
#include "../magic/effect_data.h"
#include "../magic/effect_tables.h"
#include "../magic/knights.h"
#include "../magic/knights_tunnel.h"

#define TILE_SIZE(w, h) ((h) << 16 | (w))
#define PRIM_SPRT 0x64

typedef struct KnightShardWork KnightShardWork; // of knights_model_prims.c
typedef struct KnightShatterWork KnightShatterWork; // of knights_shatter.c
typedef struct KnightTunnelWork KnightTunnelWork; // of knights_tunnel.c

extern s32 g_KnightsTunnelAModel[];
extern SVECTOR g_MagicTunnelOffsets[];
extern s32 g_KnightsOutRayModel[];
extern s32 g_KnightsTunnelGlowModel[];
extern s32 g_KnightsTunnelCoreBModel[];
extern s32 g_MagicPulseBall[];
extern s32 g_KnightsShardRenderModel[]; // g_MagicShardModel of the code

MATRIX g_MagicTunnelPlace = {{{0x1000, 0, 0}, {0, 0x1000, 0}, {0, 0, 0x1000}}, {0, 0, 0}};
KnightShiftDesc g_MagicTunnelA = {g_KnightsTunnelAModel, MODEL_SEMI_TRANS | MODEL_DEPTH_CUE, 0, 4096, TPAGE(0, 1, 0, 0),
    0, g_MagicTunnelOffsets};
KnightShiftDesc g_MagicTunnelB = {g_KnightsTunnelAModel, MODEL_SEMI_TRANS | MODEL_DEPTH_CUE, 128, 4096, TPAGE(0, 1, 0,
    0), 0, g_MagicTunnelOffsets};
KnightShiftDesc g_MagicTunnelC = {g_KnightsTunnelAModel, MODEL_SEMI_TRANS | MODEL_DEPTH_CUE, 0, 4096, TPAGE(0, 1, 0, 0),
    0, g_MagicTunnelOffsets};
KnightTunnelWork* g_MagicTunnelWork = (KnightTunnelWork*)getScratchAddr(0);
ModelRenderDesc g_MagicOutRay = {
    g_KnightsOutRayModel, MODEL_SEMI_TRANS | MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0,
};
KnightSpinWork* g_MagicOutRayWork = (KnightSpinWork*)getScratchAddr(0);
s32 g_MagicOutRayAccum = 0;
ModelRenderDesc g_MagicInRay = {
    g_KnightsOutRayModel, MODEL_SEMI_TRANS | MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0,
};
KnightSpinWork* g_MagicInRayWork = (KnightSpinWork*)getScratchAddr(0);
s32 g_MagicInRayAccum = 0;
KnightTile g_MagicMistTile = {
    0, 0, 0, 0, 0, 0, TILE_SIZE(256, 256), {128, 128, 128, PRIM_SPRT}, TPAGE(0, 1, 768, 0), getClut(128, 480),
};
s32 g_MagicMistScroll = 0;
ModelRenderDesc g_MagicTunnelGlow = {
    g_KnightsTunnelGlowModel, MODEL_SEMI_TRANS | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0,
};
KnightScaleWork* g_MagicTunnelGlowWork = (KnightScaleWork*)getScratchAddr(0);
ModelRenderDesc g_MagicTunnelCoreA = {
    g_KnightsTunnelGlowModel, MODEL_SEMI_TRANS | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0,
};
ModelRenderDesc g_MagicTunnelCoreB = {
    g_KnightsTunnelCoreBModel, MODEL_SEMI_TRANS | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0,
};
KnightScaleWork* g_MagicTunnelCoreWork = (KnightScaleWork*)getScratchAddr(0);
ModelRenderDesc g_MagicPulse = {g_MagicPulseBall, MODEL_SEMI_TRANS | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0};
KnightSpinWork* g_MagicPulseWork = (KnightSpinWork*)getScratchAddr(0);
KnightTunnel g_MagicTunnelsA[2] = {
    {{0x80, 0x40, 0x40, 0x00}, {1024, 0, 0}, {0, 0, 4}, {2048, 2048, 1024}, 84, 32, 27, 60, -2462, 2, 2, 0},
    {{0xFF, 0x00, 0x00, 0x00}, {1024, 0, 0}, {0, 0, 16}, {2048, 2048, 1024}, 84, 32, 27, 20, -2462, 2, 0, 1231},
};
KnightTunnel g_MagicTunnelsB[2] = {
    {{0x00, 0x00, 0xFF, 0x00}, {0, 1024, 0}, {0, 0, 4}, {2048, 2048, 1024}, 27, 78, 30, 20, -2462, 2, 0, 0},
    {{0x80, 0x00, 0x80, 0x00}, {0, 1024, 0}, {0, 0, 8}, {2048, 2048, 1024}, 27, 78, 30, 60, -2462, 2, 0, 1231},
};
KnightTunnel g_MagicTunnelRays = {{0x00, 0x40, 0x80, 0x00}, {0, 0, 0}, {0, 0, 4}, {2048, 2048, 2048}, 30, 56, 37, 25,
    -1231, 2, 1, 0};
KnightTunnel g_MagicTunnelMist = {{0x00, 0x80, 0x00, 0x00}, {0, 2048, 0}, {0, 0, 4}, {2048, 2048, 2048}, 37, 34, 36, 60,
    -3693, 2, 0, 0};
// not used
KnightTunnel g_MagicUnusedTunnel = {{0xF0, 0xF0, 0x00, 0x00}, {1024, 0, 0}, {0, 0, 8}, {2048, 2048, 2048}, 37, 71, 36,
    20, -2462, 2, 1, 1231};
KnightTunnel g_MagicTunnelPulse = {{0xF0, 0x80, 0x00, 0x00}, {0, 2048, 0}, {0, 0, -24}, {2048, 2048, 2048}, 36, 192, 51,
    0, -3693, 3, 0, 0};
KnightTunnelCore g_MagicCorePulse = {{0, 0, 0}, {32, 16, 5}, 36, 254, 75, 0};
KnightTunnelCore g_MagicCoreLast = {{0, 0, 0}, {136, 68, 17}, 108, 198, 15, 1};
KnightShardWork* g_MagicShardWaveWork = (KnightShardWork*)getScratchAddr(192);
KnightShardWork* g_MagicShardFlyWork = (KnightShardWork*)getScratchAddr(192);
ModelRenderDesc g_MagicShardRender = {g_KnightsShardRenderModel, 0, 0, 0, TPAGE(0, 1, 0, 0), 0};
s32 g_MagicShardPage = 0;
TILE g_MagicShardTiles[2] = {
    {PRIM_LENGTH(3), 255, 255, 255, PRIM_TILE | PRIM_TRANS, 0, 0, 320, 166},
    {PRIM_LENGTH(3), 255, 255, 255, PRIM_TILE | PRIM_TRANS, 0, 0, 320, 166},
};
KnightShatterWork* g_MagicShatterWork = (KnightShatterWork*)getScratchAddr(0);
s32 g_MagicKnightSlot = 0;
s32 g_MagicTunnelPage = 0;
