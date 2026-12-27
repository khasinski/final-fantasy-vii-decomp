//! PSYQ=3.3 CC1=2.6.3 COMM=true
#include "battle/battle_menu.h"
#include <libetc.h>
#undef BOX

#define CAMERA_SCRATCH_PTR(field) getScratchAddr((u_long) & ((BattleCameraScratch*)0)->field / sizeof(s32))
#define CAMERA_SCRATCH(field) (*(s32*)CAMERA_SCRATCH_PTR(field))
#define CAMERA_SCRATCH_S16(field) (*(s16*)CAMERA_SCRATCH_PTR(field))
#define CAMERA_SCRATCH_U16(field) (*(u16*)CAMERA_SCRATCH_PTR(field))
// The next byte of the script that is running
#define NEXT_POS_BYTE (scratch->sequence[g_BattleCameraPosStates[variant].cursor++])
#define NEXT_TARGET_BYTE (scratch->sequence[g_BattleCameraTargetStates[variant].cursor++])

s32 g_BattleOpeningCamera;
BattleCameraSlot g_BattleCameraSlots[16];
s16 g_BattleCameraCursor;
u8 g_BattleCameraReturning;
SVECTOR g_BattleCameraTarget;
BattleCameraScriptState g_BattleCameraPosStates[4];
BattleCameraScriptState g_BattleCameraTargetStates[4];
SVECTOR g_BattleCameraPos;
u8 g_BattleIdleCameraScript[4] = {CAM_POS_END, 0, 0, 0};
u8 g_BattleIdleTargetScript[4] = {CAM_TARGET_END, 97, 107, 101};
// Scripts of BattleCameraPositionOp and BattleCameraTargetOp; operands of two bytes are little endian. The zeros behind
// the last END (255) are padding. Some arrays hold more scripts behind the first one, which nothing uses.
u8 s_CameraScript0[36] = {
    240, 0, 144, 1, 57, 225, 56, 234, 245, 10, 244, 228, 0, 120, 5, 145, 245, 44, 236, 28, 245, 28, 244, 229, 10, 18,
    20, 160, 241, 88, 233, 24, 245, 24, 244, 255,
};
u8 s_TargetScript0[28] = {
    232, 0, 0, 0, 0, 0, 12, 254, 7, 245, 7, 244, 245, 32, 244, 229, 0, 0, 0, 0, 0, 0, 0, 12, 245, 12, 244, 255,
};
u8 s_CameraScript1[36] = {
    240, 0, 156, 20, 4, 252, 232, 234, 245, 9, 244, 228, 0, 228, 8, 183, 246, 208, 238, 29, 245, 29, 244, 229, 10,
    54, 14, 104, 242, 52, 239, 12, 245, 12, 244, 255,
};
u8 s_TargetScript1[28] = {
    232, 0, 0, 0, 0, 0, 0, 0, 7, 245, 7, 244, 245, 32, 244, 229, 0, 0, 0, 0, 0, 0, 0, 16, 245, 16, 244, 255,
};
u8 s_CameraScript2[28] = {
    249, 133, 20, 53, 245, 101, 43, 245, 8, 244, 248, 20, 0, 220, 5, 44, 1, 0, 0, 60, 0, 245, 60, 244, 255, 0, 0, 0,
};
u8 s_TargetScript2[8] = {250, 0, 0, 0, 0, 0, 0, 255};
u8 s_CameraScript3[48] = {
    240, 0, 0, 0, 0, 0, 160, 15, 245, 10, 244, 228, 0, 253, 7, 36, 250, 194, 1, 12, 245, 12, 244, 228, 0, 0, 0, 80,
    251, 72, 244, 16, 245, 16, 244, 229, 0, 184, 242, 156, 230, 124, 227, 10, 245, 10, 244, 255,
};
u8 s_TargetScript3[28] = {
    232, 0, 0, 0, 0, 0, 0, 0, 7, 245, 7, 244, 245, 32, 244, 229, 0, 0, 0, 0, 0, 0, 0, 16, 245, 16, 244, 255,
};
u8 s_CameraScript4[44] = {
    240, 10, 212, 254, 12, 254, 241, 11, 245, 10, 244, 248, 10, 0, 128, 1, 0, 0, 20, 0, 32, 0, 245, 32, 244, 245, 2,
    244, 229, 10, 210, 13, 28, 238, 52, 33, 12, 245, 12, 244, 255, 0, 0, 0,
};
u8 s_TargetScript4[28] = {
    232, 10, 0, 0, 0, 0, 0, 0, 7, 245, 7, 244, 245, 38, 244, 229, 0, 0, 0, 0, 0, 0, 0, 16, 245, 16, 244, 255,
};
u8 s_CameraScript5[28] = {
    249, 77, 251, 245, 248, 196, 47, 245, 8, 244, 248, 25, 0, 220, 5, 210, 15, 0, 0, 60, 0, 245, 60, 244, 255, 0, 0,
    0,
};
u8 s_TargetScript5[8] = {250, 0, 0, 0, 0, 0, 0, 255};
u8 s_CameraScript6[44] = {
    240, 0, 212, 254, 134, 252, 241, 11, 245, 10, 244, 248, 60, 0, 128, 1, 0, 0, 10, 0, 28, 0, 245, 28, 244, 245, 2,
    244, 229, 10, 196, 9, 28, 238, 144, 232, 8, 245, 8, 244, 255, 0, 0, 0,
};
u8 s_TargetScript6[28] = {
    232, 0, 0, 0, 6, 255, 0, 0, 7, 245, 7, 244, 245, 34, 244, 229, 0, 0, 0, 0, 0, 0, 0, 12, 245, 12, 244, 255,
};
u8 s_CameraScript7[36] = {
    240, 0, 4, 255, 82, 3, 214, 243, 245, 10, 244, 228, 0, 4, 255, 174, 252, 214, 243, 28, 245, 28, 244, 229, 10, 8,
    7, 48, 248, 44, 232, 12, 245, 12, 244, 255,
};
u8 s_TargetScript7[40] = {
    232, 0, 0, 0, 0, 0, 0, 0, 7, 245, 7, 244, 245, 4, 244, 228, 0, 0, 0, 156, 255, 0, 0, 28, 245, 28, 244, 229, 10,
    0, 0, 0, 0, 0, 0, 18, 245, 18, 244, 255,
};
u8 s_CameraScript8[28] = {
    249, 24, 252, 245, 248, 216, 220, 245, 8, 244, 248, 231, 255, 76, 4, 40, 8, 10, 0, 60, 0, 245, 60, 244, 255, 0,
    0, 0,
};
u8 s_TargetScript8[8] = {250, 0, 0, 0, 0, 0, 0, 255};
u8 s_CameraScript9[40] = {
    240, 0, 116, 25, 180, 251, 116, 25, 245, 4, 244, 248, 30, 0, 32, 3, 0, 2, 246, 255, 39, 0, 245, 39, 244, 229, 0,
    0, 0, 24, 252, 72, 244, 6, 245, 6, 244, 255, 0, 0,
};
u8 s_TargetScript9[20] = {
    249, 0, 0, 0, 0, 0, 0, 0, 245, 50, 244, 248, 0, 0, 0, 206, 255, 0, 0, 255,
};
u8 s_CameraScript10[48] = {
    240, 0, 194, 1, 232, 249, 33, 244, 245, 4, 244, 228, 0, 194, 1, 24, 242, 33, 244, 19, 245, 19, 244, 247, 0, 105,
    255, 76, 250, 252, 11, 248, 60, 0, 128, 1, 0, 0, 0, 0, 30, 0, 245, 30, 244, 255, 0, 0,
};
u8 s_TargetScript10[24] = {
    232, 0, 0, 0, 0, 0, 0, 0, 7, 245, 7, 244, 245, 17, 244, 248, 0, 0, 0, 0, 0, 0, 0, 255,
};
u8 s_CameraScript11[28] = {
    249, 133, 20, 53, 245, 155, 212, 245, 8, 244, 248, 236, 255, 220, 5, 164, 6, 10, 0, 60, 0, 245, 60, 244, 255, 0,
    0, 0,
};
u8 s_TargetScript11[8] = {250, 0, 0, 0, 0, 0, 0, 255};
u8 s_CameraScript12[68] = {
    240, 0, 0, 0, 0, 0, 192, 224, 245, 8, 244, 228, 0, 0, 0, 206, 255, 92, 249, 10, 245, 10, 244, 228, 0, 0, 0, 198,
    248, 80, 251, 10, 245, 10, 244, 228, 0, 0, 0, 34, 242, 24, 252, 14, 245, 14, 244, 247, 0, 220, 5, 12, 254, 220,
    5, 230, 161, 7, 53, 243, 143, 204, 10, 245, 10, 244, 255, 0,
};
u8 s_TargetScript12[64] = {
    232, 0, 0, 0, 0, 0, 0, 0, 7, 245, 7, 244, 245, 2, 244, 228, 0, 0, 0, 246, 255, 0, 0, 10, 245, 10, 244, 228, 0, 0,
    0, 206, 255, 0, 0, 10, 245, 10, 244, 228, 0, 0, 0, 26, 255, 0, 0, 14, 245, 14, 244, 230, 0, 0, 0, 0, 0, 0, 10,
    245, 10, 244, 255, 0,
};
u8 s_CameraScript13[80] = {
    240, 0, 94, 1, 58, 183, 247, 27, 245, 8, 244, 228, 0, 188, 2, 121, 237, 246, 7, 8, 245, 8, 244, 228, 0, 234, 7,
    121, 237, 211, 254, 8, 245, 8, 244, 228, 0, 156, 255, 185, 245, 2, 248, 8, 245, 8, 244, 228, 0, 105, 255, 7, 3,
    3, 244, 10, 245, 10, 244, 247, 0, 0, 0, 56, 255, 24, 252, 229, 0, 0, 0, 80, 251, 96, 240, 10, 245, 10, 244, 255,
};
u8 s_TargetScript13[24] = {
    232, 0, 0, 0, 0, 0, 0, 0, 7, 245, 7, 244, 245, 36, 244, 248, 0, 0, 0, 0, 0, 0, 0, 255,
};
u8 s_CameraScript14[28] = {
    249, 133, 20, 53, 245, 101, 43, 245, 8, 244, 248, 20, 0, 220, 5, 200, 0, 0, 0, 60, 0, 245, 60, 244, 255, 0, 0, 0,
};
u8 s_TargetScript14[8] = {250, 0, 0, 0, 0, 0, 0, 255};
u8 s_CameraScript15[28] = {
    249, 77, 251, 245, 248, 196, 47, 245, 8, 244, 248, 25, 0, 220, 5, 0, 0, 0, 0, 60, 0, 245, 60, 244, 255, 0, 0, 0,
};
u8 s_TargetScript15[8] = {250, 0, 0, 0, 0, 0, 0, 255};
u8 s_CameraScript16[28] = {
    240, 0, 44, 1, 195, 252, 46, 244, 245, 6, 244, 228, 0, 55, 8, 67, 250, 58, 216, 32, 245, 32, 244, 245, 4, 244,
    255, 0,
};
u8 s_TargetScript16[28] = {
    232, 0, 0, 0, 0, 0, 0, 0, 7, 245, 7, 244, 229, 0, 0, 0, 0, 0, 0, 0, 32, 245, 32, 244, 245, 4, 244, 255,
};
u8 s_CameraScript17[36] = {
    240, 0, 0, 0, 36, 250, 160, 15, 245, 7, 244, 228, 0, 0, 0, 60, 246, 160, 15, 14, 245, 14, 244, 229, 0, 0, 0, 84,
    242, 148, 17, 20, 245, 20, 244, 255,
};
u8 s_TargetScript17[32] = {
    232, 0, 0, 0, 0, 0, 0, 0, 8, 245, 8, 244, 245, 14, 244, 229, 0, 0, 0, 100, 0, 244, 1, 20, 245, 20, 244, 245, 10,
    244, 255, 0,
};
u8 s_CameraScript18[28] = {
    249, 178, 37, 96, 240, 168, 22, 245, 6, 244, 248, 20, 0, 70, 5, 188, 2, 10, 0, 60, 0, 245, 60, 244, 255, 0, 0, 0,
};
u8 s_TargetScript18[8] = {250, 0, 0, 127, 0, 0, 0, 255};
u8 s_CameraScript19[28] = {
    240, 0, 0, 0, 219, 248, 58, 242, 245, 6, 244, 228, 0, 0, 0, 139, 238, 58, 216, 32, 245, 32, 244, 245, 4, 244,
    255, 0,
};
u8 s_TargetScript19[28] = {
    232, 0, 0, 0, 0, 0, 0, 0, 7, 245, 7, 244, 245, 32, 244, 229, 0, 0, 0, 100, 0, 0, 0, 4, 245, 4, 244, 255,
};
u8 s_CameraScript20[36] = {
    240, 0, 0, 0, 72, 244, 129, 31, 245, 10, 244, 228, 0, 0, 0, 16, 245, 177, 23, 22, 245, 22, 244, 229, 0, 0, 0, 60,
    246, 124, 21, 20, 245, 20, 244, 255,
};
u8 s_TargetScript20[28] = {
    232, 0, 0, 0, 0, 0, 0, 0, 7, 245, 7, 244, 245, 36, 244, 229, 10, 0, 0, 100, 0, 0, 0, 12, 245, 12, 244, 255,
};
u8 s_CameraScript21[28] = {
    249, 72, 23, 142, 244, 189, 222, 245, 4, 244, 248, 236, 255, 0, 5, 104, 6, 0, 0, 60, 0, 245, 60, 244, 255, 0, 0,
    0,
};
u8 s_TargetScript21[8] = {250, 0, 0, 0, 0, 0, 0, 255};
u8 s_CameraScript22[44] = {
    240, 0, 250, 0, 48, 248, 128, 243, 245, 4, 244, 248, 208, 255, 64, 1, 108, 7, 10, 0, 36, 0, 245, 36, 244, 245, 4,
    244, 229, 0, 250, 0, 128, 243, 148, 17, 6, 245, 6, 244, 255, 0, 0, 0,
};
u8 s_TargetScript22[28] = {
    232, 0, 0, 0, 246, 255, 0, 0, 9, 245, 9, 244, 245, 32, 244, 229, 0, 0, 0, 200, 0, 100, 0, 8, 245, 8, 244, 255,
};
u8 s_CameraScript23[28] = {
    240, 0, 0, 0, 195, 252, 46, 244, 245, 6, 244, 228, 0, 0, 0, 91, 246, 204, 222, 32, 245, 32, 244, 245, 4, 244,
    255, 0,
};
u8 s_TargetScript23[28] = {
    232, 0, 0, 0, 0, 0, 0, 0, 7, 245, 7, 244, 245, 32, 244, 229, 0, 0, 0, 0, 0, 0, 0, 8, 245, 8, 244, 255,
};
u8 s_CameraScript24[28] = {
    240, 0, 228, 12, 195, 252, 46, 244, 245, 6, 244, 228, 0, 40, 35, 91, 246, 216, 220, 32, 245, 32, 244, 245, 4,
    244, 255, 0,
};
u8 s_TargetScript24[100] = {
    232, 0, 0, 0, 0, 0, 0, 0, 7, 245, 7, 244, 245, 32, 244, 229, 0, 0, 0, 0, 0, 0, 0, 10, 245, 10, 244, 255, 249,
    133, 20, 53, 245, 101, 43, 245, 8, 244, 248, 20, 0, 220, 5, 200, 0, 0, 0, 60, 0, 245, 60, 244, 255, 0, 0, 0, 250,
    0, 0, 0, 0, 0, 0, 255, 249, 77, 251, 245, 248, 196, 47, 245, 8, 244, 248, 25, 0, 220, 5, 0, 0, 0, 0, 60, 0, 245,
    60, 244, 255, 0, 0, 0, 250, 0, 0, 0, 0, 0, 0, 255,
};
u8 s_CameraScript25[76] = {
    231, 0, 128, 12, 238, 243, 0, 0, 7, 245, 7, 244, 228, 0, 16, 14, 138, 243, 248, 248, 5, 245, 5, 244, 228, 0, 72,
    13, 38, 243, 140, 241, 7, 245, 7, 244, 228, 0, 108, 7, 94, 242, 232, 234, 8, 245, 8, 244, 228, 0, 0, 0, 50, 241,
    144, 232, 9, 245, 9, 244, 245, 5, 244, 229, 10, 14, 4, 128, 238, 144, 232, 16, 245, 16, 244, 255,
};
u8 s_TargetScript25[40] = {
    232, 0, 0, 0, 246, 255, 0, 0, 7, 245, 7, 244, 228, 0, 0, 0, 243, 255, 0, 0, 37, 245, 37, 244, 229, 0, 0, 0, 0, 0,
    0, 0, 8, 245, 8, 244, 255, 0, 0, 0,
};
u8 s_CameraScript26[60] = {
    240, 0, 0, 0, 0, 0, 136, 19, 245, 8, 244, 228, 0, 0, 0, 80, 251, 148, 17, 10, 245, 10, 244, 228, 0, 0, 0, 108,
    238, 184, 11, 24, 245, 24, 244, 229, 0, 0, 0, 120, 236, 112, 23, 16, 245, 16, 244, 229, 0, 0, 0, 144, 232, 100,
    25, 20, 245, 20, 244, 255,
};
u8 s_TargetScript26[52] = {
    232, 0, 0, 0, 100, 0, 0, 0, 9, 245, 9, 244, 228, 0, 0, 0, 0, 0, 0, 0, 10, 245, 10, 244, 228, 0, 0, 0, 156, 255,
    0, 0, 24, 245, 24, 244, 229, 0, 0, 0, 100, 0, 144, 1, 20, 245, 20, 244, 255, 0, 0, 0,
};
u8 s_CameraScript27[24] = {
    249, 77, 251, 37, 241, 60, 208, 248, 231, 255, 220, 5, 0, 8, 0, 0, 60, 0, 245, 60, 244, 255, 0, 0,
};
u8 s_TargetScript27[8] = {250, 0, 0, 0, 0, 0, 0, 255};
u8 s_CameraScript28[48] = {
    240, 0, 196, 9, 48, 248, 100, 25, 245, 7, 244, 228, 0, 52, 8, 12, 254, 148, 17, 28, 245, 28, 244, 229, 0, 172,
    13, 12, 254, 172, 13, 8, 245, 8, 244, 229, 0, 16, 39, 192, 224, 0, 0, 12, 245, 12, 244, 255,
};
u8 s_TargetScript28[28] = {
    232, 0, 0, 0, 0, 0, 0, 0, 8, 245, 8, 244, 245, 28, 244, 229, 0, 0, 0, 156, 255, 100, 0, 8, 245, 8, 244, 255,
};
u8 s_CameraScript29[36] = {
    240, 0, 0, 0, 36, 250, 84, 242, 245, 8, 244, 228, 0, 106, 255, 65, 241, 140, 241, 30, 245, 30, 244, 229, 0, 208,
    7, 128, 243, 32, 209, 8, 245, 8, 244, 255,
};
u8 s_TargetScript29[28] = {
    232, 0, 0, 0, 0, 0, 0, 0, 9, 245, 9, 244, 245, 30, 244, 229, 0, 0, 0, 0, 0, 0, 0, 8, 245, 8, 244, 255,
};
u8 s_CameraScript30[28] = {
    249, 77, 251, 245, 248, 196, 47, 245, 8, 244, 248, 25, 0, 200, 5, 230, 15, 5, 0, 60, 0, 245, 60, 244, 255, 0, 0,
    0,
};
u8 s_TargetScript30[24] = {
    250, 0, 0, 0, 0, 0, 0, 245, 30, 244, 229, 0, 0, 0, 0, 0, 0, 0, 40, 245, 40, 244, 255, 0,
};
u8 s_CameraScript31[40] = {
    240, 10, 0, 0, 204, 253, 96, 240, 245, 11, 244, 248, 70, 0, 224, 1, 0, 8, 10, 0, 32, 0, 245, 32, 244, 229, 10, 0,
    0, 234, 247, 36, 19, 16, 245, 16, 244, 255, 0, 0,
};
u8 s_TargetScript31[28] = {
    232, 10, 0, 0, 150, 0, 0, 0, 7, 245, 7, 244, 245, 37, 244, 229, 0, 0, 0, 44, 1, 0, 0, 8, 245, 8, 244, 255,
};
u8 s_CameraScript32[52] = {
    240, 0, 0, 0, 150, 0, 48, 20, 245, 9, 244, 228, 0, 0, 0, 100, 0, 184, 11, 10, 245, 10, 244, 228, 0, 0, 0, 236,
    250, 196, 9, 23, 245, 23, 244, 245, 2, 244, 229, 0, 14, 6, 24, 246, 100, 25, 12, 245, 12, 244, 255, 0,
};
u8 s_TargetScript32[28] = {
    232, 0, 0, 0, 0, 0, 0, 0, 7, 245, 7, 244, 245, 36, 244, 229, 0, 0, 0, 100, 0, 244, 1, 16, 245, 16, 244, 255,
};
u8 s_CameraScript33[28] = {
    249, 133, 20, 53, 245, 101, 43, 245, 8, 244, 248, 20, 0, 240, 5, 14, 1, 0, 0, 60, 0, 245, 60, 244, 255, 0, 0, 0,
};
u8 s_TargetScript33[8] = {250, 0, 0, 0, 0, 0, 0, 255};
u8 s_CameraScript34[48] = {
    240, 0, 176, 4, 216, 245, 208, 7, 245, 8, 244, 228, 0, 84, 11, 172, 244, 0, 0, 10, 245, 10, 244, 228, 0, 140, 10,
    140, 241, 72, 244, 13, 245, 13, 244, 229, 10, 44, 1, 196, 240, 180, 226, 16, 245, 16, 244, 255,
};
u8 s_TargetScript34[28] = {
    232, 0, 0, 0, 0, 0, 0, 0, 8, 245, 8, 244, 245, 30, 244, 229, 0, 0, 0, 0, 0, 0, 0, 10, 245, 10, 244, 255,
};
u8 s_CameraScript35[36] = {
    240, 0, 120, 5, 36, 250, 240, 245, 245, 9, 244, 228, 0, 16, 19, 60, 246, 28, 238, 33, 245, 33, 244, 229, 10, 136,
    19, 146, 245, 48, 232, 4, 245, 4, 244, 255,
};
u8 s_TargetScript35[28] = {
    232, 0, 0, 0, 0, 0, 0, 0, 7, 245, 7, 244, 245, 36, 244, 229, 0, 0, 0, 0, 0, 0, 0, 8, 245, 8, 244, 255,
};
u8 s_CameraScript36[28] = {
    249, 77, 251, 245, 248, 196, 47, 245, 8, 244, 248, 25, 0, 4, 6, 0, 0, 5, 0, 60, 0, 245, 60, 244, 255, 0, 0, 0,
};
u8 s_TargetScript36[104] = {
    250, 0, 0, 0, 0, 0, 0, 245, 30, 244, 229, 0, 0, 0, 0, 0, 0, 0, 40, 245, 40, 244, 255, 0, 249, 76, 20, 26, 242,
    195, 24, 255, 250, 0, 0, 208, 2, 0, 0, 255, 249, 76, 20, 26, 242, 195, 24, 255, 250, 0, 0, 208, 2, 0, 0, 255,
    249, 76, 20, 26, 242, 195, 24, 255, 250, 0, 0, 208, 2, 0, 0, 255, 249, 76, 20, 26, 242, 195, 24, 255, 250, 0, 0,
    208, 2, 0, 0, 255, 249, 76, 20, 26, 242, 195, 24, 255, 250, 0, 0, 208, 2, 0, 0, 255,
};
u8 s_CameraScript37[40] = {
    240, 0, 212, 254, 30, 251, 253, 9, 245, 6, 244, 248, 70, 0, 192, 1, 0, 0, 3, 0, 32, 0, 245, 32, 244, 245, 5, 244,
    230, 145, 46, 53, 245, 250, 220, 12, 245, 12, 244, 255,
};
u8 s_TargetScript37[36] = {
    232, 0, 0, 0, 236, 255, 0, 0, 7, 245, 7, 244, 228, 0, 0, 0, 136, 255, 0, 0, 37, 245, 37, 244, 230, 0, 0, 0, 0, 0,
    0, 12, 245, 12, 244, 255,
};
u8 s_CameraScript38[36] = {
    240, 10, 0, 0, 106, 255, 60, 246, 245, 11, 244, 228, 10, 0, 0, 0, 0, 144, 232, 26, 245, 26, 244, 230, 0, 0, 54,
    242, 0, 200, 20, 245, 20, 244, 255, 0,
};
u8 s_TargetScript38[28] = {
    232, 0, 0, 0, 0, 0, 0, 0, 7, 245, 7, 244, 245, 31, 244, 230, 0, 0, 0, 0, 0, 0, 26, 245, 26, 244, 255, 0,
};
u8 s_CameraScript39[28] = {
    249, 124, 47, 53, 243, 11, 7, 245, 8, 244, 248, 20, 0, 200, 5, 232, 3, 20, 0, 40, 0, 245, 40, 244, 255, 0, 0, 0,
};
u8 s_TargetScript39[252] = {
    250, 0, 0, 0, 0, 0, 0, 255, 240, 0, 50, 248, 182, 251, 101, 232, 245, 8, 244, 228, 0, 124, 11, 190, 251, 132,
    252, 16, 245, 16, 244, 228, 0, 136, 9, 74, 252, 218, 12, 6, 245, 6, 244, 228, 0, 239, 2, 126, 252, 177, 23, 8,
    245, 8, 244, 245, 4, 244, 247, 0, 0, 0, 48, 248, 16, 39, 229, 0, 0, 0, 60, 246, 224, 46, 10, 245, 10, 244, 255,
    0, 232, 0, 0, 0, 0, 0, 0, 0, 7, 245, 7, 244, 245, 36, 244, 248, 10, 0, 0, 0, 0, 0, 0, 255, 240, 0, 0, 0, 50, 0,
    48, 20, 245, 9, 244, 228, 0, 0, 0, 100, 0, 160, 15, 18, 245, 18, 244, 228, 0, 0, 0, 236, 250, 160, 15, 15, 245,
    15, 244, 245, 2, 244, 229, 0, 112, 254, 232, 253, 172, 13, 6, 245, 6, 244, 229, 0, 14, 6, 232, 253, 124, 21, 18,
    245, 18, 244, 255, 0, 232, 0, 0, 0, 0, 0, 0, 0, 7, 245, 7, 244, 245, 38, 244, 234, 0, 0, 0, 50, 0, 0, 0, 6, 245,
    6, 244, 255, 240, 0, 44, 1, 195, 252, 22, 248, 245, 6, 244, 228, 0, 160, 15, 79, 248, 216, 220, 32, 245, 32, 244,
    245, 4, 244, 255, 0, 232, 0, 0, 0, 0, 0, 0, 0, 7, 245, 7, 244, 245, 2, 244, 229, 0, 0, 0, 0, 0, 0, 0, 34, 245,
    34, 244, 255,
};
u8 s_CameraScript40[36] = {
    240, 0, 194, 1, 232, 249, 33, 244, 245, 4, 244, 228, 0, 194, 1, 24, 242, 33, 244, 19, 245, 19, 244, 229, 0, 105,
    255, 148, 238, 52, 236, 12, 245, 12, 244, 255,
};
u8 s_TargetScript40[28] = {
    232, 0, 0, 0, 0, 0, 0, 0, 7, 245, 7, 244, 245, 17, 244, 229, 0, 0, 0, 0, 0, 0, 0, 16, 245, 16, 244, 255,
};
u8 s_CameraScript41[36] = {
    240, 0, 160, 15, 48, 248, 208, 7, 245, 7, 244, 228, 0, 136, 19, 72, 244, 196, 9, 8, 245, 8, 244, 229, 0, 64, 31,
    144, 232, 136, 19, 16, 245, 16, 244, 255,
};
u8 s_TargetScript41[28] = {
    232, 0, 0, 0, 0, 0, 0, 0, 8, 245, 8, 244, 245, 16, 244, 229, 0, 0, 0, 0, 0, 0, 0, 16, 245, 16, 244, 255,
};
u8 s_CameraScript42[28] = {
    240, 0, 44, 1, 195, 252, 22, 248, 245, 6, 244, 228, 0, 215, 23, 67, 250, 58, 216, 32, 245, 32, 244, 245, 4, 244,
    255, 0,
};
u8 s_TargetScript42[28] = {
    232, 0, 0, 0, 0, 0, 0, 0, 7, 245, 7, 244, 245, 10, 244, 229, 0, 0, 0, 0, 0, 0, 0, 26, 245, 26, 244, 255,
};
u8 s_CameraScript43[36] = {
    240, 0, 143, 255, 239, 3, 2, 247, 245, 6, 244, 228, 0, 136, 255, 208, 7, 72, 244, 10, 245, 10, 244, 229, 0, 106,
    255, 184, 11, 96, 240, 30, 245, 30, 244, 255,
};
u8 s_TargetScript43[72] = {
    232, 0, 0, 0, 0, 0, 0, 0, 7, 245, 7, 244, 228, 0, 0, 0, 208, 252, 0, 0, 10, 245, 10, 244, 229, 0, 0, 0, 0, 0, 0,
    0, 30, 245, 30, 244, 255, 0, 0, 0, 249, 76, 20, 26, 242, 195, 24, 255, 250, 0, 0, 208, 2, 0, 0, 255, 249, 76, 20,
    26, 242, 195, 24, 255, 250, 0, 0, 208, 2, 0, 0, 255,
};
u8 s_CameraScript44[60] = {
    240, 0, 0, 0, 12, 254, 124, 252, 228, 0, 0, 0, 48, 248, 120, 236, 34, 245, 34, 244, 231, 0, 0, 0, 48, 248, 120,
    236, 20, 245, 20, 244, 231, 0, 0, 0, 48, 248, 192, 224, 20, 245, 20, 244, 229, 0, 0, 0, 48, 248, 84, 242, 12,
    245, 12, 244, 255, 0, 0, 0,
};
u8 s_TargetScript44[40] = {
    232, 0, 156, 255, 156, 255, 0, 0, 13, 245, 13, 244, 228, 0, 156, 255, 100, 0, 0, 0, 4, 245, 4, 244, 232, 0, 156,
    255, 100, 0, 0, 0, 64, 245, 64, 244, 255, 0, 0, 0,
};
u8 s_CameraScript45[60] = {
    240, 0, 0, 0, 12, 254, 124, 252, 228, 0, 0, 0, 48, 248, 120, 236, 34, 245, 34, 244, 231, 0, 0, 0, 48, 248, 120,
    236, 20, 245, 20, 244, 231, 0, 0, 0, 48, 248, 192, 224, 20, 245, 20, 244, 229, 0, 0, 0, 48, 248, 84, 242, 12,
    245, 12, 244, 255, 0, 0, 0,
};
u8 s_TargetScript45[40] = {
    232, 0, 156, 255, 156, 255, 0, 0, 13, 245, 13, 244, 228, 0, 156, 255, 100, 0, 0, 0, 4, 245, 4, 244, 232, 0, 156,
    255, 100, 0, 0, 0, 64, 245, 64, 244, 255, 0, 0, 0,
};
u8 s_CameraScript46[60] = {
    240, 0, 0, 0, 12, 254, 124, 252, 228, 0, 0, 0, 48, 248, 120, 236, 34, 245, 34, 244, 231, 0, 0, 0, 48, 248, 120,
    236, 20, 245, 20, 244, 231, 0, 0, 0, 48, 248, 192, 224, 20, 245, 20, 244, 229, 0, 0, 0, 48, 248, 84, 242, 12,
    245, 12, 244, 255, 0, 0, 0,
};
u8 s_TargetScript46[40] = {
    232, 0, 156, 255, 156, 255, 0, 0, 13, 245, 13, 244, 228, 0, 156, 255, 100, 0, 0, 0, 4, 245, 4, 244, 232, 0, 156,
    255, 100, 0, 0, 0, 64, 245, 64, 244, 255, 0, 0, 0,
};
u8 s_CameraScript47[28] = {
    231, 0, 0, 0, 48, 248, 120, 236, 64, 245, 64, 244, 229, 0, 0, 0, 24, 252, 216, 220, 12, 245, 12, 244, 255, 0, 0,
    0,
};
u8 s_TargetScript47[16] = {232, 0, 156, 255, 100, 0, 0, 0, 64, 245, 64, 244, 255, 0, 0, 0};
u8 s_CameraScript48[28] = {
    231, 0, 0, 0, 48, 248, 120, 236, 64, 245, 64, 244, 229, 0, 0, 0, 24, 252, 216, 220, 12, 245, 12, 244, 255, 0, 0,
    0,
};
u8 s_TargetScript48[16] = {232, 0, 156, 255, 100, 0, 0, 0, 64, 245, 64, 244, 255, 0, 0, 0};
u8 s_CameraScript49[28] = {
    231, 0, 0, 0, 48, 248, 120, 236, 64, 245, 64, 244, 229, 0, 0, 0, 24, 252, 216, 220, 12, 245, 12, 244, 255, 0, 0,
    0,
};
u8 s_TargetScript49[16] = {232, 0, 156, 255, 100, 0, 0, 0, 64, 245, 64, 244, 255, 0, 0, 0};
u8 s_CameraScript50[36] = {
    240, 0, 0, 0, 200, 0, 48, 248, 228, 0, 200, 0, 84, 242, 60, 246, 33, 245, 33, 244, 248, 216, 255, 250, 0, 208, 7,
    15, 0, 35, 0, 245, 35, 244, 255, 0,
};
u8 s_TargetScript50[44] = {
    249, 0, 0, 0, 12, 254, 12, 254, 228, 0, 0, 0, 0, 0, 12, 254, 16, 245, 16, 244, 249, 0, 0, 0, 0, 0, 12, 254, 245,
    53, 244, 229, 0, 0, 0, 200, 0, 0, 0, 4, 245, 4, 244, 255,
};
u8 s_CameraScript51[36] = {
    240, 0, 0, 0, 200, 0, 48, 248, 228, 0, 200, 0, 84, 242, 60, 246, 33, 245, 33, 244, 248, 216, 255, 250, 0, 208, 7,
    15, 0, 35, 0, 245, 35, 244, 255, 0,
};
u8 s_TargetScript51[44] = {
    249, 0, 0, 0, 12, 254, 12, 254, 228, 0, 0, 0, 0, 0, 12, 254, 16, 245, 16, 244, 249, 0, 0, 0, 0, 0, 12, 254, 245,
    53, 244, 229, 0, 0, 0, 200, 0, 0, 0, 4, 245, 4, 244, 255,
};
u8 s_CameraScript52[36] = {
    240, 0, 0, 0, 200, 0, 48, 248, 228, 0, 200, 0, 84, 242, 60, 246, 33, 245, 33, 244, 248, 216, 255, 250, 0, 208, 7,
    15, 0, 35, 0, 245, 35, 244, 255, 0,
};
u8 s_TargetScript52[44] = {
    249, 0, 0, 0, 12, 254, 12, 254, 228, 0, 0, 0, 0, 0, 12, 254, 16, 245, 16, 244, 249, 0, 0, 0, 0, 0, 12, 254, 245,
    53, 244, 229, 0, 0, 0, 200, 0, 0, 0, 4, 245, 4, 244, 255,
};
u8 s_CameraScript53[168] = {
    240, 10, 0, 0, 50, 0, 96, 240, 245, 4, 244, 228, 10, 0, 0, 50, 0, 80, 251, 28, 245, 28, 244, 245, 4, 244, 228,
    10, 188, 253, 24, 1, 100, 251, 5, 245, 5, 244, 228, 10, 24, 252, 94, 1, 24, 252, 5, 245, 5, 244, 228, 10, 186,
    250, 38, 2, 218, 253, 5, 245, 5, 244, 228, 10, 36, 250, 188, 2, 0, 0, 5, 245, 5, 244, 228, 10, 192, 249, 82, 3,
    88, 2, 5, 245, 5, 244, 228, 10, 196, 250, 232, 3, 20, 5, 5, 245, 5, 244, 228, 10, 174, 252, 70, 5, 152, 8, 5,
    245, 5, 244, 228, 10, 0, 0, 170, 5, 140, 10, 5, 245, 5, 244, 228, 10, 232, 3, 220, 5, 184, 11, 6, 245, 6, 244,
    228, 10, 208, 7, 64, 6, 246, 9, 6, 245, 6, 244, 245, 4, 244, 228, 10, 40, 42, 114, 240, 144, 225, 20, 245, 20,
    244, 245, 10, 244, 255, 0, 0, 0,
};
u8 s_TargetScript53[36] = {
    249, 10, 0, 0, 100, 0, 0, 0, 245, 39, 244, 228, 10, 0, 0, 30, 0, 0, 0, 58, 245, 58, 244, 228, 10, 0, 0, 150, 0,
    0, 0, 20, 245, 20, 244, 255,
};
u8 s_CameraScript54[168] = {
    240, 10, 0, 0, 50, 0, 96, 240, 245, 4, 244, 228, 10, 0, 0, 50, 0, 80, 251, 28, 245, 28, 244, 245, 4, 244, 228,
    10, 188, 253, 24, 1, 100, 251, 5, 245, 5, 244, 228, 10, 24, 252, 94, 1, 24, 252, 5, 245, 5, 244, 228, 10, 186,
    250, 38, 2, 218, 253, 5, 245, 5, 244, 228, 10, 36, 250, 188, 2, 0, 0, 5, 245, 5, 244, 228, 10, 192, 249, 82, 3,
    88, 2, 5, 245, 5, 244, 228, 10, 196, 250, 232, 3, 20, 5, 5, 245, 5, 244, 228, 10, 174, 252, 70, 5, 152, 8, 5,
    245, 5, 244, 228, 10, 0, 0, 170, 5, 140, 10, 5, 245, 5, 244, 228, 10, 232, 3, 220, 5, 184, 11, 6, 245, 6, 244,
    228, 10, 208, 7, 64, 6, 246, 9, 6, 245, 6, 244, 245, 4, 244, 228, 10, 40, 42, 114, 240, 144, 225, 20, 245, 20,
    244, 245, 10, 244, 255, 0, 0, 0,
};
u8 s_TargetScript54[36] = {
    249, 10, 0, 0, 100, 0, 0, 0, 245, 39, 244, 228, 10, 0, 0, 30, 0, 0, 0, 58, 245, 58, 244, 228, 10, 0, 0, 150, 0,
    0, 0, 20, 245, 20, 244, 255,
};
u8 s_CameraScript55[168] = {
    240, 10, 0, 0, 50, 0, 96, 240, 245, 4, 244, 228, 10, 0, 0, 50, 0, 80, 251, 28, 245, 28, 244, 245, 4, 244, 228,
    10, 188, 253, 24, 1, 100, 251, 5, 245, 5, 244, 228, 10, 24, 252, 94, 1, 24, 252, 5, 245, 5, 244, 228, 10, 186,
    250, 38, 2, 218, 253, 5, 245, 5, 244, 228, 10, 36, 250, 188, 2, 0, 0, 5, 245, 5, 244, 228, 10, 192, 249, 82, 3,
    88, 2, 5, 245, 5, 244, 228, 10, 196, 250, 232, 3, 20, 5, 5, 245, 5, 244, 228, 10, 174, 252, 70, 5, 152, 8, 5,
    245, 5, 244, 228, 10, 0, 0, 170, 5, 140, 10, 5, 245, 5, 244, 228, 10, 232, 3, 220, 5, 184, 11, 6, 245, 6, 244,
    228, 10, 208, 7, 64, 6, 246, 9, 6, 245, 6, 244, 245, 4, 244, 228, 10, 40, 42, 114, 240, 144, 225, 20, 245, 20,
    244, 245, 10, 244, 255, 0, 0, 0,
};
u8 s_TargetScript55[36] = {
    249, 10, 0, 0, 100, 0, 0, 0, 245, 39, 244, 228, 10, 0, 0, 30, 0, 0, 0, 58, 245, 58, 244, 228, 10, 0, 0, 150, 0,
    0, 0, 20, 245, 20, 244, 255,
};
u8 s_CameraScript56[44] = {
    240, 0, 212, 254, 30, 251, 253, 9, 245, 6, 244, 248, 65, 0, 192, 1, 0, 0, 3, 0, 32, 0, 245, 32, 244, 228, 0, 0,
    0, 12, 254, 80, 251, 10, 245, 10, 244, 245, 255, 244, 255, 0, 0, 0,
};
u8 s_TargetScript56[40] = {
    232, 0, 0, 0, 236, 255, 0, 0, 7, 245, 7, 244, 228, 0, 0, 0, 136, 255, 0, 0, 39, 245, 39, 244, 228, 0, 0, 0, 236,
    255, 0, 0, 10, 245, 10, 244, 255, 0, 0, 0,
};
u8 s_CameraScript57[44] = {
    240, 0, 212, 254, 30, 251, 253, 9, 245, 6, 244, 248, 65, 0, 192, 1, 0, 0, 3, 0, 32, 0, 245, 32, 244, 228, 0, 0,
    0, 12, 254, 80, 251, 10, 245, 10, 244, 245, 255, 244, 255, 0, 0, 0,
};
u8 s_TargetScript57[40] = {
    232, 0, 0, 0, 236, 255, 0, 0, 7, 245, 7, 244, 228, 0, 0, 0, 136, 255, 0, 0, 39, 245, 39, 244, 228, 0, 0, 0, 236,
    255, 0, 0, 10, 245, 10, 244, 255, 0, 0, 0,
};
u8 s_CameraScript58[44] = {
    240, 0, 212, 254, 30, 251, 253, 9, 245, 6, 244, 248, 65, 0, 192, 1, 0, 0, 3, 0, 32, 0, 245, 32, 244, 228, 0, 0,
    0, 12, 254, 80, 251, 10, 245, 10, 244, 245, 255, 244, 255, 0, 0, 0,
};
u8 s_TargetScript58[40] = {
    232, 0, 0, 0, 236, 255, 0, 0, 7, 245, 7, 244, 228, 0, 0, 0, 136, 255, 0, 0, 39, 245, 39, 244, 228, 0, 0, 0, 236,
    255, 0, 0, 10, 245, 10, 244, 255, 0, 0, 0,
};
u8 s_CameraScript59[36] = {
    240, 0, 0, 0, 228, 7, 1, 19, 228, 0, 0, 0, 240, 5, 1, 19, 12, 245, 12, 244, 229, 0, 100, 0, 190, 0, 161, 16, 30,
    245, 30, 244, 255, 0, 0, 0,
};
u8 s_TargetScript59[36] = {
    249, 0, 0, 0, 244, 1, 0, 0, 228, 0, 0, 0, 0, 0, 0, 0, 12, 245, 12, 244, 229, 0, 0, 0, 0, 0, 0, 0, 30, 245, 30,
    244, 255, 0, 0, 0,
};
u8 s_CameraScript60[36] = {
    240, 0, 124, 237, 231, 7, 230, 9, 228, 0, 176, 235, 54, 6, 240, 10, 20, 245, 20, 244, 229, 0, 188, 243, 180, 0,
    226, 14, 30, 245, 30, 244, 255, 0, 0, 0,
};
u8 s_TargetScript60[28] = {
    232, 0, 0, 0, 240, 1, 0, 0, 21, 245, 21, 244, 229, 0, 0, 0, 0, 0, 0, 0, 30, 245, 30, 244, 255, 0, 0, 0,
};
u8 s_CameraScript61[28] = {
    249, 115, 10, 163, 244, 140, 221, 245, 4, 244, 248, 216, 255, 226, 4, 108, 7, 10, 0, 42, 0, 245, 42, 244, 255, 0,
    0, 0,
};
u8 s_TargetScript61[60] = {
    250, 0, 0, 0, 0, 0, 0, 255, 249, 0, 0, 116, 254, 48, 252, 245, 8, 244, 230, 45, 24, 52, 244, 172, 26, 30, 245,
    30, 244, 255, 0, 0, 250, 0, 0, 24, 255, 48, 248, 245, 8, 244, 238, 0, 0, 24, 255, 48, 248, 0, 0, 0, 0, 0, 0, 30,
    245, 30, 244, 255,
};
u8* g_BattleCameraScripts[366][3] = {
    {s_CameraScript0, s_CameraScript1, s_CameraScript2},
    {s_CameraScript3, s_CameraScript4, s_CameraScript5},
    {s_CameraScript6, s_CameraScript7, s_CameraScript8},
    {s_CameraScript9, s_CameraScript10, s_CameraScript11},
    {s_CameraScript12, s_CameraScript13, s_CameraScript14},
    {s_CameraScript15, s_CameraScript15, s_CameraScript15},
    {s_CameraScript16, s_CameraScript17, s_CameraScript18},
    {s_CameraScript19, s_CameraScript20, s_CameraScript21},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript25, s_CameraScript26, s_CameraScript27},
    {s_CameraScript28, s_CameraScript29, s_CameraScript30},
    {s_CameraScript31, s_CameraScript32, s_CameraScript33},
    {s_CameraScript34, s_CameraScript35, s_CameraScript36},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript37, s_CameraScript38, s_CameraScript39},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript40, s_CameraScript41, s_CameraScript42},
    {s_CameraScript43, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript44, s_CameraScript45, s_CameraScript46},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript47, s_CameraScript48, s_CameraScript49},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript50, s_CameraScript51, s_CameraScript52},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript53, s_CameraScript54, s_CameraScript55},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript56, s_CameraScript57, s_CameraScript58},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript59, s_CameraScript60, s_CameraScript61},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
    {s_CameraScript22, s_CameraScript23, s_CameraScript24},
};
u8* g_BattleTargetScripts[366][3] = {
    {s_TargetScript0, s_TargetScript1, s_TargetScript2},
    {s_TargetScript3, s_TargetScript4, s_TargetScript5},
    {s_TargetScript6, s_TargetScript7, s_TargetScript8},
    {s_TargetScript9, s_TargetScript10, s_TargetScript11},
    {s_TargetScript12, s_TargetScript13, s_TargetScript14},
    // BUG: two scripts for the position stand here in place of scripts for the target
    {s_CameraScript15, s_CameraScript15, s_TargetScript15},
    {s_TargetScript16, s_TargetScript17, s_TargetScript18},
    {s_TargetScript19, s_TargetScript20, s_TargetScript21},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript25, s_TargetScript26, s_TargetScript27},
    {s_TargetScript28, s_TargetScript29, s_TargetScript30},
    {s_TargetScript31, s_TargetScript32, s_TargetScript33},
    {s_TargetScript34, s_TargetScript35, s_TargetScript36},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript37, s_TargetScript38, s_TargetScript39},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript40, s_TargetScript41, s_TargetScript42},
    {s_TargetScript43, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript44, s_TargetScript45, s_TargetScript46},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript47, s_TargetScript48, s_TargetScript49},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript50, s_TargetScript51, s_TargetScript52},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript53, s_TargetScript54, s_TargetScript55},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript56, s_TargetScript57, s_TargetScript58},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript59, s_TargetScript60, s_TargetScript61},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
    {s_TargetScript22, s_TargetScript23, s_TargetScript24},
};
u8 s_OpeningCamera0[72] = {
    249, 95, 21, 107, 238, 51, 45, 248, 216, 255, 20, 8, 0, 6, 226, 255, 30, 0, 245, 30, 244, 230, 36, 250, 48, 248,
    228, 12, 10, 245, 10, 244, 245, 2, 244, 230, 220, 5, 48, 248, 228, 12, 20, 245, 20, 244, 255, 0, 249, 0, 0, 97,
    249, 0, 88, 230, 0, 0, 185, 248, 0, 16, 45, 245, 45, 244, 245, 5, 244, 255, 0, 0,
};
u8 s_OpeningCamera1[44] = {
    249, 0, 0, 97, 249, 0, 88, 230, 0, 0, 185, 248, 0, 16, 50, 245, 50, 244, 245, 5, 244, 230, 63, 24, 173, 248, 18,
    6, 30, 245, 30, 244, 230, 0, 35, 237, 238, 0, 0, 30, 245, 30, 244, 255,
};
u8 s_OpeningCamera2[44] = {
    249, 0, 0, 185, 251, 0, 88, 230, 0, 0, 17, 251, 36, 10, 25, 245, 25, 244, 245, 3, 244, 230, 87, 20, 173, 248, 50,
    9, 10, 245, 10, 244, 230, 67, 37, 155, 247, 136, 8, 10, 245, 10, 244, 255,
};
u8 s_OpeningCamera3[44] = {
    249, 0, 0, 97, 249, 0, 88, 230, 0, 0, 185, 248, 0, 16, 25, 245, 25, 244, 245, 3, 244, 230, 111, 16, 29, 247, 232,
    19, 10, 245, 10, 244, 230, 7, 32, 17, 245, 211, 23, 10, 245, 10, 244, 255,
};
u8 s_OpeningCamera4[44] = {
    249, 0, 0, 97, 249, 0, 88, 230, 0, 0, 185, 248, 56, 15, 25, 245, 25, 244, 245, 3, 244, 230, 87, 20, 197, 244,
    160, 15, 10, 245, 10, 244, 230, 106, 43, 226, 237, 58, 16, 10, 245, 10, 244, 255,
};
u8 s_OpeningCamera5[60] = {
    249, 103, 48, 107, 238, 50, 213, 248, 176, 255, 20, 8, 0, 6, 226, 255, 15, 0, 245, 15, 244, 230, 224, 252, 48,
    248, 228, 12, 5, 245, 5, 244, 245, 2, 244, 230, 32, 3, 48, 248, 228, 12, 13, 245, 13, 244, 230, 29, 45, 29, 238,
    253, 8, 10, 245, 10, 244, 255, 0, 0,
};
u8 s_OpeningCamera6[44] = {
    249, 0, 0, 97, 249, 0, 88, 230, 0, 0, 205, 253, 0, 16, 25, 245, 25, 244, 245, 3, 244, 230, 87, 20, 5, 251, 250,
    9, 10, 245, 10, 244, 230, 150, 37, 158, 248, 242, 5, 10, 245, 10, 244, 255,
};
u8 s_OpeningCamera7[44] = {
    249, 176, 4, 73, 253, 0, 88, 230, 176, 4, 161, 252, 12, 14, 25, 245, 25, 244, 245, 3, 244, 230, 87, 20, 221, 240,
    58, 16, 10, 245, 10, 244, 230, 87, 44, 236, 227, 60, 18, 10, 245, 10, 244, 255,
};
u8 s_OpeningCamera8[44] = {
    249, 0, 0, 97, 249, 0, 88, 230, 0, 0, 185, 248, 232, 19, 25, 245, 25, 244, 245, 3, 244, 230, 87, 20, 9, 242, 134,
    20, 10, 245, 10, 244, 230, 4, 36, 250, 237, 151, 21, 10, 245, 10, 244, 255,
};
u8 s_OpeningCamera9[72] = {
    249, 103, 48, 107, 238, 50, 213, 248, 176, 255, 20, 8, 0, 6, 226, 255, 15, 0, 245, 15, 244, 230, 12, 254, 48,
    248, 172, 13, 5, 245, 5, 244, 245, 2, 244, 230, 244, 1, 48, 248, 172, 13, 10, 245, 10, 244, 230, 172, 13, 216,
    245, 112, 23, 8, 245, 8, 244, 230, 224, 28, 109, 243, 59, 32, 8, 245, 8, 244, 255, 0, 0, 0,
};
u8 s_OpeningCamera10[92] = {
    249, 0, 0, 164, 252, 72, 195, 230, 0, 0, 91, 252, 0, 235, 10, 245, 10, 244, 230, 0, 0, 91, 252, 0, 249, 3, 245,
    3, 244, 230, 0, 7, 91, 252, 0, 0, 4, 245, 4, 244, 230, 0, 0, 129, 252, 44, 4, 4, 245, 4, 244, 245, 2, 244, 230,
    0, 0, 199, 252, 208, 7, 17, 245, 17, 244, 245, 4, 244, 230, 0, 0, 189, 251, 16, 34, 12, 245, 12, 244, 230, 75,
    44, 227, 240, 145, 19, 8, 245, 8, 244, 255, 0,
};
u8 s_OpeningCamera11[52] = {
    249, 0, 0, 65, 246, 0, 88, 230, 0, 0, 97, 246, 24, 12, 20, 245, 20, 244, 230, 0, 0, 160, 246, 204, 7, 8, 245, 8,
    244, 230, 135, 12, 9, 242, 226, 13, 10, 245, 10, 244, 230, 102, 30, 172, 236, 102, 30, 10, 245, 10, 244, 255,
};
u8 s_OpeningCamera12[48] = {
    249, 103, 48, 107, 238, 50, 213, 248, 176, 255, 20, 8, 0, 6, 226, 255, 15, 0, 245, 15, 244, 230, 0, 0, 48, 248,
    228, 12, 5, 245, 5, 244, 245, 14, 244, 230, 15, 37, 174, 245, 135, 17, 10, 245, 10, 244, 255, 0,
};
u8 s_OpeningCamera13[44] = {
    249, 0, 0, 97, 249, 0, 88, 230, 0, 0, 185, 248, 0, 16, 25, 245, 25, 244, 245, 3, 244, 230, 155, 17, 13, 233, 194,
    10, 10, 245, 10, 244, 230, 62, 38, 175, 220, 92, 5, 10, 245, 10, 244, 255,
};
u8 s_OpeningTarget0[60] = {
    250, 0, 0, 0, 0, 0, 0, 245, 30, 244, 230, 36, 250, 224, 252, 0, 0, 10, 245, 10, 244, 245, 2, 244, 230, 220, 5,
    224, 252, 0, 0, 20, 245, 20, 244, 255, 250, 0, 0, 0, 0, 0, 0, 230, 0, 0, 176, 254, 0, 0, 45, 245, 45, 244, 245,
    5, 244, 255, 0, 0,
};
u8 s_OpeningTarget1[44] = {
    250, 0, 0, 0, 0, 0, 0, 230, 0, 0, 176, 254, 0, 0, 50, 245, 50, 244, 245, 5, 244, 230, 0, 0, 56, 255, 0, 0, 30,
    245, 30, 244, 230, 0, 0, 0, 0, 0, 0, 30, 245, 30, 244, 255,
};
u8 s_OpeningTarget2[44] = {
    250, 0, 0, 0, 0, 0, 0, 230, 0, 0, 132, 253, 0, 0, 25, 245, 25, 244, 245, 3, 244, 230, 0, 0, 212, 254, 100, 0, 10,
    245, 10, 244, 230, 0, 0, 95, 255, 31, 1, 10, 245, 10, 244, 255,
};
u8 s_OpeningTarget3[44] = {
    250, 0, 0, 0, 0, 0, 0, 230, 0, 0, 176, 254, 0, 0, 25, 245, 25, 244, 245, 3, 244, 230, 0, 0, 156, 255, 200, 0, 10,
    245, 10, 244, 230, 0, 0, 63, 0, 173, 1, 10, 245, 10, 244, 255,
};
u8 s_OpeningTarget4[44] = {
    250, 0, 0, 0, 0, 0, 0, 230, 0, 0, 176, 254, 0, 0, 25, 245, 25, 244, 245, 3, 244, 230, 0, 0, 206, 255, 31, 255,
    10, 245, 10, 244, 230, 0, 0, 255, 0, 65, 254, 10, 245, 10, 244, 255,
};
u8 s_OpeningTarget5[48] = {
    250, 0, 0, 0, 0, 0, 0, 245, 15, 244, 230, 224, 252, 224, 252, 0, 0, 5, 245, 5, 244, 245, 2, 244, 230, 32, 3, 224,
    252, 0, 0, 13, 245, 13, 244, 230, 1, 0, 239, 255, 213, 254, 10, 245, 10, 244, 255, 0,
};
u8 s_OpeningTarget6[44] = {
    250, 0, 0, 0, 0, 0, 0, 230, 0, 0, 176, 254, 0, 0, 25, 245, 25, 244, 245, 3, 244, 230, 0, 0, 197, 254, 47, 0, 10,
    245, 10, 244, 230, 0, 0, 209, 254, 95, 0, 10, 245, 10, 244, 255,
};
u8 s_OpeningTarget7[44] = {
    250, 32, 3, 212, 254, 0, 0, 230, 32, 3, 76, 254, 0, 0, 25, 245, 25, 244, 245, 3, 244, 230, 144, 1, 150, 0, 241,
    255, 10, 245, 10, 244, 230, 1, 0, 127, 2, 225, 255, 10, 245, 10, 244, 255,
};
u8 s_OpeningTarget8[44] = {
    250, 0, 0, 0, 0, 0, 0, 230, 0, 0, 168, 253, 0, 0, 25, 245, 25, 244, 245, 3, 244, 230, 0, 0, 156, 255, 0, 0, 10,
    245, 10, 244, 230, 0, 0, 127, 1, 0, 0, 10, 245, 10, 244, 255,
};
u8 s_OpeningTarget9[60] = {
    250, 0, 0, 0, 0, 0, 0, 245, 15, 244, 230, 12, 254, 24, 252, 0, 0, 5, 245, 5, 244, 245, 2, 244, 230, 244, 1, 24,
    252, 0, 0, 10, 245, 10, 244, 230, 250, 0, 62, 254, 50, 0, 8, 245, 8, 244, 230, 1, 0, 111, 0, 95, 0, 8, 245, 8,
    244, 255, 0, 0,
};
u8 s_OpeningTarget10[52] = {
    250, 0, 0, 7, 254, 0, 0, 245, 17, 244, 230, 0, 0, 7, 254, 16, 245, 4, 245, 4, 244, 245, 2, 244, 230, 0, 0, 24,
    252, 16, 245, 17, 245, 17, 244, 245, 13, 244, 230, 0, 0, 207, 255, 159, 254, 8, 245, 8, 244, 255, 0, 0,
};
u8 s_OpeningTarget11[44] = {
    250, 0, 0, 0, 0, 0, 0, 230, 0, 0, 176, 254, 12, 254, 25, 245, 25, 244, 245, 3, 244, 230, 0, 0, 200, 0, 6, 255,
    10, 245, 10, 244, 230, 0, 0, 111, 2, 255, 255, 10, 245, 10, 244, 255,
};
u8 s_OpeningTarget12[48] = {
    250, 0, 0, 0, 0, 0, 0, 245, 15, 244, 230, 244, 1, 224, 252, 0, 0, 5, 245, 5, 244, 245, 2, 244, 230, 56, 255, 224,
    252, 0, 0, 13, 245, 13, 244, 230, 1, 0, 207, 255, 0, 0, 10, 245, 10, 244, 255, 0,
};
u8 s_OpeningTarget13[44] = {
    250, 0, 0, 0, 0, 0, 0, 230, 0, 0, 176, 254, 0, 0, 25, 245, 25, 244, 245, 3, 244, 230, 0, 0, 44, 1, 16, 255, 10,
    245, 10, 244, 230, 0, 0, 46, 4, 13, 254, 10, 245, 10, 244, 255,
};
u8* g_BattleOpeningCameraScripts[16] = {
    s_OpeningCamera1, s_OpeningCamera0, s_OpeningCamera1, s_OpeningCamera0, s_OpeningCamera2, s_OpeningCamera3,
    s_OpeningCamera4, s_OpeningCamera5, s_OpeningCamera6, s_OpeningCamera7, s_OpeningCamera8, s_OpeningCamera9,
    s_OpeningCamera10, s_OpeningCamera11, s_OpeningCamera12, s_OpeningCamera13,
};
u8* g_BattleOpeningTargetScripts[16] = {
    s_OpeningTarget1, s_OpeningTarget0, s_OpeningTarget1, s_OpeningTarget0, s_OpeningTarget2, s_OpeningTarget3,
    s_OpeningTarget4, s_OpeningTarget5, s_OpeningTarget6, s_OpeningTarget7, s_OpeningTarget8, s_OpeningTarget9,
    s_OpeningTarget10, s_OpeningTarget11, s_OpeningTarget12, s_OpeningTarget13,
};
u8 s_VictoryCamera0[28] = {
    249, 7, 233, 162, 253, 141, 244, 245, 7, 244, 248, 228, 255, 252, 3, 0, 10, 251, 255, 45, 0, 245, 45, 244, 255,
    0, 0, 0,
};
u8 s_VictoryCamera1[24] = {
    249, 233, 14, 219, 237, 128, 240, 245, 7, 244, 230, 118, 17, 155, 254, 180, 253, 45, 245, 45, 244, 255, 0, 0,
};
u8 s_VictoryCamera2[24] = {
    249, 0, 0, 219, 239, 22, 233, 245, 7, 244, 230, 0, 0, 27, 253, 22, 233, 45, 245, 45, 244, 255, 0, 0,
};
u8 s_VictoryTarget0[8] = {250, 0, 0, 253, 253, 96, 9, 255};
u8 s_VictoryTarget1[24] = {
    250, 0, 0, 215, 1, 96, 9, 245, 7, 244, 230, 0, 0, 247, 253, 96, 9, 45, 245, 45, 244, 255, 0, 0,
};
u8 s_VictoryTarget2[8] = {250, 0, 0, 208, 254, 0, 0, 255};
u8* g_BattleVictoryCameraScripts[3] = {s_VictoryCamera0, s_VictoryCamera1, s_VictoryCamera2};
u8* g_BattleVictoryTargetScripts[3] = {s_VictoryTarget0, s_VictoryTarget1, s_VictoryTarget2};

static void BattleApplyCameraVariant(s16 variant);
static void BattleCameraReturnToDefault(void);
static void BattleExecuteCameraPositionScript(u8 variant, s16 unused, s16 scriptId);
static void BattleExecuteCameraTargetScript(u8 variant, s16 unused, s16 scriptId);

static void BattleUpdateReturnCamera(void) {
    BattleCameraReturnToDefault();
    BattleApplyCameraVariant(CAM_STATE_DEFAULT);
}

// The three variants of every script run side by side; one of them is shown.
void BattleRunCameraScripts(s16 scriptId, s16 attackEffectId) {
    s32 i;

    for (i = 0; i < 3; i++) {
        BattleExecuteCameraTargetScript(i, attackEffectId, scriptId);
        BattleExecuteCameraPositionScript(i, attackEffectId, scriptId);
    }
    if (g_BattleVictoryHandled == BATTLE_END_HANDLED) {
        g_BattleCameraReturning = 1;
        BattleApplyCameraVariant(g_BattleCameraVariant);
    } else if (g_BattleMenuModalWidgetId == WIDGET_STATUS) {
        BattleUpdateReturnCamera();
    } else {
        switch (scriptId) {
        case CAM_SCRIPT_IDLE:
            BattleUpdateReturnCamera();
            break;
        case CAM_SCRIPT_OPENING:
            g_BattleCameraReturning = 1;
            BattleApplyCameraVariant(g_BattleCameraVariant);
            break;
        default:
            if (g_BattleActorsReady == 1) {
                BattleUpdateReturnCamera();
            } else {
                g_BattleCameraReturning = 1;
                BattleApplyCameraVariant(g_BattleCameraVariant);
            }
            break;
        }
    }
}

static void BattleApplyCameraVariant(s16 variant) {
    g_BattleCameraPos.vx = g_BattleCameraPosStates[variant].x;
    g_BattleCameraPos.vy = g_BattleCameraPosStates[variant].y;
    g_BattleCameraPos.vz = g_BattleCameraPosStates[variant].z;
    g_BattleCameraTarget.vx = g_BattleCameraTargetStates[variant].x;
    g_BattleCameraTarget.vy = g_BattleCameraTargetStates[variant].y;
    g_BattleCameraTarget.vz = g_BattleCameraTargetStates[variant].z;
}

static void BattleCameraOrbitTick(void);
static void BattleCameraMoveToBone(s16 actor, u8 variant, u8* sequence);
static s16 BattleCameraReadS16(u8* sequence, u8 variant);
static void BattleCameraFollowTick(void);
static void BattleCameraSetToBone(s16 actor, s16 bone, s16 variant);
static void BattleCameraMoveTick(void);

static void BattleExecuteCameraPositionScript(u8 variant, s16 unused, s16 scriptId) {
    BattleCameraMoveSlot* slot;
    BattleCameraInterpreterScratch* scratch;
    s32 slotId;
    BattleCameraScriptState* state;

    scratch = (BattleCameraInterpreterScratch*)getScratchAddr(8);
    scratch->running = 1;
    scratch->sequence = g_BattleCameraScripts[scriptId][variant];
    if (scriptId == CAM_SCRIPT_VICTORY) {
        scratch->sequence = g_BattleVictoryCameraScripts[variant];
    }
    if (scriptId == CAM_SCRIPT_IDLE) {
        scratch->sequence = g_BattleIdleCameraScript;
    }
    if (scriptId == CAM_SCRIPT_OPENING) {
        if (g_BattleOpeningCamera == -1) {
            scratch->sequence = g_BattleOpeningCameraScripts[0];
        } else {
            scratch->sequence = g_BattleOpeningCameraScripts[g_BattleOpeningCamera];
        }
    }
    if (g_BattleCameraPosStates[variant].cursor == 0xFF) {
        g_BattleCameraPosStates[variant].cursor = 0;
        g_BattleCameraPosStates[variant].wait = 0;
    }
    while (scratch->running) {
        state = &g_BattleCameraPosStates[variant];
        scratch->opcode = NEXT_POS_BYTE;
        switch (scratch->opcode) {
        case CAM_POS_LOOP:
            if (g_BattleCameraPosStates[variant].wait == 0) {
                scratch->opcode = scratch->sequence[g_BattleCameraPosStates[variant].cursor];
                if (scratch->opcode == CAM_LOOP_RESTART) {
                    state->cursor = 0;
                    g_BattleCameraPosStates[variant].wait = 0;
                }
            }
            break;
        case CAM_POS_SET:
            g_BattleCameraPosStates[variant].x = BattleCameraReadS16(scratch->sequence, variant);
            g_BattleCameraPosStates[variant].y = BattleCameraReadS16(scratch->sequence, variant);
            g_BattleCameraPosStates[variant].z = BattleCameraReadS16(scratch->sequence, variant);
            break;
        case CAM_POS_ORBIT:
            slotId = BattleCameraRegister(BattleCameraOrbitTick);
            g_BattleCameraSlots[slotId].orbit.angleStep = BattleCameraReadS16(scratch->sequence, variant);
            g_BattleCameraSlots[slotId].orbit.radius = BattleCameraReadS16(scratch->sequence, variant);
            g_BattleCameraSlots[slotId].orbit.angle = BattleCameraReadS16(scratch->sequence, variant);
            g_BattleCameraSlots[slotId].orbit.radiusStep = BattleCameraReadS16(scratch->sequence, variant);
            g_BattleCameraSlots[slotId].orbit.framesLeft = BattleCameraReadS16(scratch->sequence, variant);
            g_BattleCameraSlots[slotId].orbit.variant = variant;
            break;
        case CAM_POS_SET_WAIT:
            g_BattleCameraPosStates[variant].wait = NEXT_POS_BYTE;
            break;
        case CAM_POS_WAIT:
            if (g_BattleCameraPosStates[variant].wait != 0) {
                g_BattleCameraPosStates[variant].wait--;
                g_BattleCameraPosStates[variant].cursor--;
                scratch->running = 0;
            }
            break;
        // Operands of this and the next one: the shift of the distance, an angle and the height over the target.
        // The angle counts from the front of the unit; 0x800 is behind it.
        case CAM_POS_AROUND_FOCUS:
            CAMERA_SCRATCH(argument) = NEXT_POS_BYTE;
            CAMERA_SCRATCH(z) = BattleCameraReadS16(scratch->sequence, variant);
            scratch->angle = CAMERA_SCRATCH_U16(z) + 0x800 - g_BattleModels[g_BattleCameraFocusSlot].rootRot.vy;
            scratch->value =
                ((g_BattleModels[g_BattleActingSlot].collisionRadius * g_BattleModels[g_BattleActingSlot].scale) >>
                 12) +
                ((g_BattleModels[g_BattleCameraFocusSlot].collisionRadius *
                  g_BattleModels[g_BattleCameraFocusSlot].scale) >>
                 12);
            g_BattleCameraPosStates[variant].x =
                g_BattleModels[g_BattleCameraFocusSlot].rootTrans.vx -
                ((rsin(scratch->angle) * scratch->value / 4096) << CAMERA_SCRATCH(argument));
            g_BattleCameraPosStates[variant].z =
                g_BattleModels[g_BattleCameraFocusSlot].rootTrans.vz +
                ((rcos(scratch->angle) * scratch->value / 4096) << CAMERA_SCRATCH(argument));
            g_BattleCameraPosStates[variant].y =
                g_BattleCameraTargetStates[variant].y - BattleCameraReadS16(scratch->sequence, variant);
            break;
        case CAM_POS_AROUND_ACTOR:
            CAMERA_SCRATCH(argument) = NEXT_POS_BYTE;
            CAMERA_SCRATCH(z) = BattleCameraReadS16(scratch->sequence, variant);
            scratch->angle = CAMERA_SCRATCH_U16(z) + 0x800 - g_BattleModels[g_BattleActingSlot].rootRot.vy;
            scratch->value =
                ((g_BattleModels[g_BattleActingSlot].collisionRadius * g_BattleModels[g_BattleActingSlot].scale) >>
                 12) +
                ((g_BattleModels[g_BattleCameraFocusSlot].collisionRadius *
                  g_BattleModels[g_BattleCameraFocusSlot].scale) >>
                 12);
            g_BattleCameraPosStates[variant].x =
                g_BattleModels[g_BattleActingSlot].rootTrans.vx -
                ((rsin(scratch->angle) * scratch->value / 4096) << CAMERA_SCRATCH(argument));
            g_BattleCameraPosStates[variant].z =
                g_BattleModels[g_BattleActingSlot].rootTrans.vz +
                ((rcos(scratch->angle) * scratch->value / 4096) << CAMERA_SCRATCH(argument));
            g_BattleCameraPosStates[variant].y =
                g_BattleCameraTargetStates[variant].y - BattleCameraReadS16(scratch->sequence, variant);
            break;
        case CAM_POS_SET_UNIT:
            CAMERA_SCRATCH(argument) = NEXT_POS_BYTE;
            CAMERA_SCRATCH(bone) = g_BattleModels[CAMERA_SCRATCH(argument)].boneIndices[NEXT_POS_BYTE];
            CAMERA_SCRATCH(x) = BattleCameraReadS16(scratch->sequence, variant);
            CAMERA_SCRATCH(y) = BattleCameraReadS16(scratch->sequence, variant);
            CAMERA_SCRATCH(z) = BattleCameraReadS16(scratch->sequence, variant);
            BattleCameraSetToBone(CAMERA_SCRATCH_S16(argument), CAMERA_SCRATCH_S16(bone), variant);
            scratch->running = 0;
            break;
        case CAM_POS_SET_FOCUS:
            CAMERA_SCRATCH(bone) = g_BattleModels[g_BattleCameraFocusSlot].boneIndices[NEXT_POS_BYTE];
            CAMERA_SCRATCH(x) = BattleCameraReadS16(scratch->sequence, variant);
            CAMERA_SCRATCH(y) = BattleCameraReadS16(scratch->sequence, variant);
            CAMERA_SCRATCH(z) = BattleCameraReadS16(scratch->sequence, variant);
            BattleCameraSetToBone(g_BattleCameraFocusSlot, CAMERA_SCRATCH_S16(bone), variant);
            scratch->running = 0;
            break;
        case CAM_POS_SET_ACTOR:
            CAMERA_SCRATCH(bone) = g_BattleModels[g_BattleActingSlot].boneIndices[NEXT_POS_BYTE];
            CAMERA_SCRATCH(x) = BattleCameraReadS16(scratch->sequence, variant);
            CAMERA_SCRATCH(y) = BattleCameraReadS16(scratch->sequence, variant);
            CAMERA_SCRATCH(z) = BattleCameraReadS16(scratch->sequence, variant);
            BattleCameraSetToBone(g_BattleActingSlot, CAMERA_SCRATCH_S16(bone), variant);
            scratch->running = 0;
            break;
        case CAM_POS_FOLLOW_UNIT:
            scratch->value = BattleCameraRegister(BattleCameraFollowTick);
            CAMERA_SCRATCH(argument) = g_BattleCameraSlots[scratch->value].follow.actor = NEXT_POS_BYTE;
            g_BattleCameraSlots[scratch->value].follow.bone =
                g_BattleModels[CAMERA_SCRATCH(argument)].boneIndices[NEXT_POS_BYTE];
            g_BattleCameraSlots[scratch->value].follow.x = BattleCameraReadS16(scratch->sequence, variant);
            g_BattleCameraSlots[scratch->value].follow.y = BattleCameraReadS16(scratch->sequence, variant);
            g_BattleCameraSlots[scratch->value].follow.z = BattleCameraReadS16(scratch->sequence, variant);
            g_BattleCameraSlots[scratch->value].follow.framesLeft = NEXT_POS_BYTE;
            g_BattleCameraSlots[scratch->value].follow.variant = variant;
            break;
        case CAM_POS_FOLLOW_FOCUS:
            scratch->value = BattleCameraRegister(BattleCameraFollowTick);
            g_BattleCameraSlots[scratch->value].follow.actor = g_BattleCameraFocusSlot;
            g_BattleCameraSlots[scratch->value].follow.bone =
                g_BattleModels[g_BattleCameraFocusSlot].boneIndices[NEXT_POS_BYTE];
            g_BattleCameraSlots[scratch->value].follow.x = BattleCameraReadS16(scratch->sequence, variant);
            g_BattleCameraSlots[scratch->value].follow.y = BattleCameraReadS16(scratch->sequence, variant);
            g_BattleCameraSlots[scratch->value].follow.z = BattleCameraReadS16(scratch->sequence, variant);
            g_BattleCameraSlots[scratch->value].follow.framesLeft = NEXT_POS_BYTE;
            g_BattleCameraSlots[scratch->value].follow.variant = variant;
            break;
        case CAM_POS_FOLLOW_ACTOR:
            scratch->value = BattleCameraRegister(BattleCameraFollowTick);
            g_BattleCameraSlots[scratch->value].follow.actor = g_BattleActingSlot;
            g_BattleCameraSlots[scratch->value].follow.bone =
                g_BattleModels[g_BattleActingSlot].boneIndices[NEXT_POS_BYTE];
            g_BattleCameraSlots[scratch->value].follow.x = BattleCameraReadS16(scratch->sequence, variant);
            g_BattleCameraSlots[scratch->value].follow.y = BattleCameraReadS16(scratch->sequence, variant);
            g_BattleCameraSlots[scratch->value].follow.z = BattleCameraReadS16(scratch->sequence, variant);
            g_BattleCameraSlots[scratch->value].follow.framesLeft = NEXT_POS_BYTE;
            g_BattleCameraSlots[scratch->value].follow.variant = variant;
            break;
        case CAM_POS_MOVE_TO:
            slot = &g_BattleCameraSlots[BattleCameraRegister(BattleCameraMoveTick)].move;
            slot->toX = BattleCameraReadS16(scratch->sequence, variant);
            slot->toY = BattleCameraReadS16(scratch->sequence, variant);
            slot->toZ = BattleCameraReadS16(scratch->sequence, variant);
            slot->framesLeft = NEXT_POS_BYTE;
            slot->fromX = g_BattleCameraPosStates[variant].x;
            slot->fromY = g_BattleCameraPosStates[variant].y;
            slot->fromZ = g_BattleCameraPosStates[variant].z;
            slot->variant = variant;
            break;
        case CAM_POS_MOVE_TO_FOCUS:
            CAMERA_SCRATCH(bone) = g_BattleModels[g_BattleCameraFocusSlot].boneIndices[NEXT_POS_BYTE];
            BattleCameraMoveToBone(g_BattleCameraFocusSlot, variant, scratch->sequence);
            break;
        case CAM_POS_MOVE_TO_ACTOR:
            CAMERA_SCRATCH(bone) = g_BattleModels[g_BattleActingSlot].boneIndices[NEXT_POS_BYTE];
            BattleCameraMoveToBone(g_BattleActingSlot, variant, scratch->sequence);
            break;
        case CAM_POS_MOVE_TO_UNIT:
            CAMERA_SCRATCH(unit) = NEXT_POS_BYTE;
            CAMERA_SCRATCH(bone) = g_BattleModels[CAMERA_SCRATCH(unit)].boneIndices[NEXT_POS_BYTE];
            BattleCameraMoveToBone(CAMERA_SCRATCH_S16(unit), variant, scratch->sequence);
            break;
        case CAM_POS_NOP:
            break;
        case CAM_POS_END:
            g_BattleCameraPosStates[variant].cursor--;
            scratch->running = 0;
            break;
        default:
            scratch->running = 0;
            break;
        }
    }
}

// Circles the point the camera looks at. The radius is in units of 8.
static void BattleCameraOrbitTick(void) {
    s32 slot = g_BattleCameraCursor;
    s32 variant = g_BattleCameraSlots[slot].orbit.variant;

    if (g_BattleCameraSlots[slot].orbit.framesLeft == 1) {
        g_BattleCameraSlots[slot].orbit.id = -1;
    }
    g_BattleCameraSlots[slot].orbit.angle += g_BattleCameraSlots[slot].orbit.angleStep;
    g_BattleCameraPosStates[variant].x =
        ((rsin(g_BattleCameraSlots[slot].orbit.angle) * g_BattleCameraSlots[slot].orbit.radius) >> 9) +
        g_BattleCameraTargetStates[variant].x;
    g_BattleCameraPosStates[variant].z =
        ((rcos(g_BattleCameraSlots[slot].orbit.angle) * g_BattleCameraSlots[slot].orbit.radius) >> 9) +
        g_BattleCameraTargetStates[variant].z;
    g_BattleCameraSlots[slot].orbit.radius += g_BattleCameraSlots[slot].orbit.radiusStep;
    g_BattleCameraSlots[slot].orbit.framesLeft--;
}

static void BattleCameraAddBonePosition(s16 actor, s16 bone);

static void BattleCameraMoveToBone(s16 actor, u8 variant, u8* sequence) {
    BattleCameraMoveSlot* slot;

    CAMERA_SCRATCH(x) = BattleCameraReadS16(sequence, variant);
    CAMERA_SCRATCH(y) = BattleCameraReadS16(sequence, variant);
    CAMERA_SCRATCH(z) = BattleCameraReadS16(sequence, variant);
    CAMERA_SCRATCH(argument) = sequence[g_BattleCameraPosStates[variant].cursor++];
    BattleCameraAddBonePosition(actor, CAMERA_SCRATCH_S16(bone));
    slot = &g_BattleCameraSlots[BattleCameraRegister(BattleCameraMoveTick)].move;
    slot->toX = CAMERA_SCRATCH(x);
    slot->toY = CAMERA_SCRATCH(y);
    slot->toZ = CAMERA_SCRATCH(z);
    slot->framesLeft = CAMERA_SCRATCH(argument);
    slot->fromX = g_BattleCameraPosStates[variant].x;
    slot->fromY = g_BattleCameraPosStates[variant].y;
    slot->fromZ = g_BattleCameraPosStates[variant].z;
    slot->variant = variant;
}

static s16 BattleCameraTargetReadS16(u8* sequence, u8 variant);
static void BattleCameraTargetMoveTick(void);
static void BattleCameraTargetFollowTick(void);
static void BattleCameraTargetSetToBone(s16 actor, s16 bone, s16 variant);

static void BattleCameraTargetMoveToBone(s16 actor, u8 variant, u8* sequence) {
    BattleCameraMoveSlot* slot;

    CAMERA_SCRATCH(x) = BattleCameraTargetReadS16(sequence, variant);
    CAMERA_SCRATCH(y) = BattleCameraTargetReadS16(sequence, variant);
    CAMERA_SCRATCH(z) = BattleCameraTargetReadS16(sequence, variant);
    CAMERA_SCRATCH(argument) = sequence[g_BattleCameraTargetStates[variant].cursor++];
    BattleCameraAddBonePosition(actor, CAMERA_SCRATCH_S16(bone));
    slot = &g_BattleCameraSlots[BattleCameraRegister(BattleCameraTargetMoveTick)].move;
    slot->toX = CAMERA_SCRATCH(x);
    slot->toY = CAMERA_SCRATCH(y);
    slot->toZ = CAMERA_SCRATCH(z);
    slot->framesLeft = CAMERA_SCRATCH(argument);
    slot->fromX = g_BattleCameraTargetStates[variant].x;
    slot->fromY = g_BattleCameraTargetStates[variant].y;
    slot->fromZ = g_BattleCameraTargetStates[variant].z;
    slot->variant = variant;
}

static void BattleExecuteCameraTargetScript(u8 variant, s16 unused, s16 scriptId) {
    BattleCameraMoveSlot* slot;
    BattleCameraInterpreterScratch* scratch;
    BattleCameraScriptState* state;

    scratch = (BattleCameraInterpreterScratch*)getScratchAddr(8);
    scratch->running = 1;
    scratch->sequence = g_BattleTargetScripts[scriptId][variant];
    if (scriptId == CAM_SCRIPT_VICTORY) {
        scratch->sequence = g_BattleVictoryTargetScripts[variant];
    }
    if (scriptId == CAM_SCRIPT_IDLE) {
        scratch->sequence = g_BattleIdleTargetScript;
    }
    if (scriptId == CAM_SCRIPT_OPENING) {
        if (g_BattleOpeningCamera == -1) {
            scratch->sequence = g_BattleOpeningTargetScripts[0];
        } else {
            scratch->sequence = g_BattleOpeningTargetScripts[g_BattleOpeningCamera];
        }
    }
    if (g_BattleCameraTargetStates[variant].cursor == 0xFF) {
        g_BattleCameraTargetStates[variant].cursor = 0;
        g_BattleCameraTargetStates[variant].wait = 0;
    }
    while (scratch->running) {
        state = &g_BattleCameraTargetStates[variant];
        scratch->opcode = NEXT_TARGET_BYTE;
        switch (scratch->opcode) {
        case CAM_TARGET_LOOP:
            if (g_BattleCameraTargetStates[variant].wait == 0) {
                scratch->opcode = scratch->sequence[g_BattleCameraTargetStates[variant].cursor];
                if (scratch->opcode == CAM_LOOP_RESTART) {
                    state->cursor = 0;
                    g_BattleCameraTargetStates[variant].wait = 0;
                }
            }
            break;
        case CAM_TARGET_SET:
            g_BattleCameraTargetStates[variant].x = BattleCameraTargetReadS16(scratch->sequence, variant);
            g_BattleCameraTargetStates[variant].y = BattleCameraTargetReadS16(scratch->sequence, variant);
            g_BattleCameraTargetStates[variant].z = BattleCameraTargetReadS16(scratch->sequence, variant);
            break;
        case CAM_TARGET_SET_WAIT:
            g_BattleCameraTargetStates[variant].wait = NEXT_TARGET_BYTE;
            break;
        case CAM_TARGET_WAIT:
            if (g_BattleCameraTargetStates[variant].wait != 0) {
                g_BattleCameraTargetStates[variant].wait--;
                g_BattleCameraTargetStates[variant].cursor--;
                scratch->running = 0;
            }
            break;
        case CAM_TARGET_SET_UNIT:
            CAMERA_SCRATCH(argument) = NEXT_TARGET_BYTE;
            CAMERA_SCRATCH(bone) = g_BattleModels[CAMERA_SCRATCH(argument)].boneIndices[NEXT_TARGET_BYTE];
            CAMERA_SCRATCH(x) = BattleCameraTargetReadS16(scratch->sequence, variant);
            CAMERA_SCRATCH(y) = BattleCameraTargetReadS16(scratch->sequence, variant);
            CAMERA_SCRATCH(z) = BattleCameraTargetReadS16(scratch->sequence, variant);
            BattleCameraTargetSetToBone(CAMERA_SCRATCH_S16(argument), CAMERA_SCRATCH_S16(bone), variant);
            scratch->running = 0;
            break;
        case CAM_TARGET_SET_FOCUS:
            CAMERA_SCRATCH(bone) = g_BattleModels[g_BattleCameraFocusSlot].boneIndices[NEXT_TARGET_BYTE];
            CAMERA_SCRATCH(x) = BattleCameraTargetReadS16(scratch->sequence, variant);
            CAMERA_SCRATCH(y) = BattleCameraTargetReadS16(scratch->sequence, variant);
            CAMERA_SCRATCH(z) = BattleCameraTargetReadS16(scratch->sequence, variant);
            BattleCameraTargetSetToBone(g_BattleCameraFocusSlot, CAMERA_SCRATCH_S16(bone), variant);
            scratch->running = 0;
            break;
        case CAM_TARGET_SET_ACTOR:
            CAMERA_SCRATCH(bone) = g_BattleModels[g_BattleActingSlot].boneIndices[NEXT_TARGET_BYTE];
            CAMERA_SCRATCH(x) = BattleCameraTargetReadS16(scratch->sequence, variant);
            CAMERA_SCRATCH(y) = BattleCameraTargetReadS16(scratch->sequence, variant);
            CAMERA_SCRATCH(z) = BattleCameraTargetReadS16(scratch->sequence, variant);
            BattleCameraTargetSetToBone(g_BattleActingSlot, CAMERA_SCRATCH_S16(bone), variant);
            scratch->running = 0;
            break;
        case CAM_TARGET_FOLLOW_UNIT:
            scratch->value = BattleCameraRegister(BattleCameraTargetFollowTick);
            CAMERA_SCRATCH(argument) = g_BattleCameraSlots[scratch->value].follow.actor = NEXT_TARGET_BYTE;
            g_BattleCameraSlots[scratch->value].follow.bone =
                g_BattleModels[CAMERA_SCRATCH(argument)].boneIndices[NEXT_TARGET_BYTE];
            g_BattleCameraSlots[scratch->value].follow.x = BattleCameraTargetReadS16(scratch->sequence, variant);
            g_BattleCameraSlots[scratch->value].follow.y = BattleCameraTargetReadS16(scratch->sequence, variant);
            g_BattleCameraSlots[scratch->value].follow.z = BattleCameraTargetReadS16(scratch->sequence, variant);
            g_BattleCameraSlots[scratch->value].follow.framesLeft = NEXT_TARGET_BYTE;
            g_BattleCameraSlots[scratch->value].follow.variant = variant;
            break;
        case CAM_TARGET_FOLLOW_FOCUS:
            scratch->value = BattleCameraRegister(BattleCameraTargetFollowTick);
            g_BattleCameraSlots[scratch->value].follow.actor = g_BattleCameraFocusSlot;
            g_BattleCameraSlots[scratch->value].follow.bone =
                g_BattleModels[g_BattleCameraFocusSlot].boneIndices[NEXT_TARGET_BYTE];
            g_BattleCameraSlots[scratch->value].follow.x = BattleCameraTargetReadS16(scratch->sequence, variant);
            g_BattleCameraSlots[scratch->value].follow.y = BattleCameraTargetReadS16(scratch->sequence, variant);
            g_BattleCameraSlots[scratch->value].follow.z = BattleCameraTargetReadS16(scratch->sequence, variant);
            g_BattleCameraSlots[scratch->value].follow.framesLeft = NEXT_TARGET_BYTE;
            g_BattleCameraSlots[scratch->value].follow.variant = variant;
            break;
        case CAM_TARGET_FOLLOW_ACTOR:
            scratch->value = BattleCameraRegister(BattleCameraTargetFollowTick);
            g_BattleCameraSlots[scratch->value].follow.actor = g_BattleActingSlot;
            g_BattleCameraSlots[scratch->value].follow.bone =
                g_BattleModels[g_BattleActingSlot].boneIndices[NEXT_TARGET_BYTE];
            g_BattleCameraSlots[scratch->value].follow.x = BattleCameraTargetReadS16(scratch->sequence, variant);
            g_BattleCameraSlots[scratch->value].follow.y = BattleCameraTargetReadS16(scratch->sequence, variant);
            g_BattleCameraSlots[scratch->value].follow.z = BattleCameraTargetReadS16(scratch->sequence, variant);
            g_BattleCameraSlots[scratch->value].follow.framesLeft = NEXT_TARGET_BYTE;
            g_BattleCameraSlots[scratch->value].follow.variant = variant;
            break;
        case CAM_TARGET_MOVE_TO:
            slot = &g_BattleCameraSlots[BattleCameraRegister(BattleCameraTargetMoveTick)].move;
            slot->toX = BattleCameraTargetReadS16(scratch->sequence, variant);
            slot->toY = BattleCameraTargetReadS16(scratch->sequence, variant);
            slot->toZ = BattleCameraTargetReadS16(scratch->sequence, variant);
            slot->framesLeft = NEXT_TARGET_BYTE;
            slot->fromX = g_BattleCameraTargetStates[variant].x;
            slot->fromY = g_BattleCameraTargetStates[variant].y;
            slot->fromZ = g_BattleCameraTargetStates[variant].z;
            slot->variant = variant;
            break;
        case CAM_TARGET_MOVE_TO_FOCUS:
            CAMERA_SCRATCH(bone) = g_BattleModels[g_BattleCameraFocusSlot].boneIndices[NEXT_TARGET_BYTE];
            BattleCameraTargetMoveToBone(g_BattleCameraFocusSlot, variant, scratch->sequence);
            break;
        case CAM_TARGET_MOVE_TO_ACTOR:
            CAMERA_SCRATCH(bone) = g_BattleModels[g_BattleActingSlot].boneIndices[NEXT_TARGET_BYTE];
            BattleCameraTargetMoveToBone(g_BattleActingSlot, variant, scratch->sequence);
            break;
        case CAM_TARGET_MOVE_TO_UNIT:
            CAMERA_SCRATCH(unit) = NEXT_TARGET_BYTE;
            CAMERA_SCRATCH(bone) = g_BattleModels[CAMERA_SCRATCH(unit)].boneIndices[NEXT_TARGET_BYTE];
            BattleCameraTargetMoveToBone(CAMERA_SCRATCH_S16(unit), variant, scratch->sequence);
            break;
        case CAM_TARGET_END:
            g_BattleCameraTargetStates[variant].cursor--;
            scratch->running = 0;
            break;
        default:
            scratch->running = 0;
            break;
        }
    }
}

// The next two-byte operand of a script
static s16 BattleCameraReadS16(u8* sequence, u8 variant) {
    u32 low = sequence[g_BattleCameraPosStates[variant].cursor++];
    u8 high = sequence[g_BattleCameraPosStates[variant].cursor++];

    return (high << 8) + low;
}

static s16 BattleCameraTargetReadS16(u8* sequence, u8 variant) {
    u32 low = sequence[g_BattleCameraTargetStates[variant].cursor++];
    u8 high = sequence[g_BattleCameraTargetStates[variant].cursor++];

    return (high << 8) + low;
}

static void BattleCameraFollowTick(void) {
    SVECTOR pos;
    s16 actor;
    s16 bone;

    if (g_BattleCameraSlots[g_BattleCameraCursor].follow.framesLeft == 1) {
        g_BattleCameraSlots[g_BattleCameraCursor].follow.id = -1;
    }
    CAMERA_SCRATCH(argument) = actor = g_BattleCameraSlots[g_BattleCameraCursor].follow.actor;
    CAMERA_SCRATCH(bone) = bone = g_BattleCameraSlots[g_BattleCameraCursor].follow.bone;
    CAMERA_SCRATCH(variant) = g_BattleCameraSlots[g_BattleCameraCursor].follow.variant;
    BattleGetPartPosition(actor, bone, &pos);
    g_BattleCameraPosStates[CAMERA_SCRATCH(variant)].x = pos.vx + g_BattleCameraSlots[g_BattleCameraCursor].follow.x;
    g_BattleCameraPosStates[CAMERA_SCRATCH(variant)].y = pos.vy + g_BattleCameraSlots[g_BattleCameraCursor].follow.y;
    g_BattleCameraPosStates[CAMERA_SCRATCH(variant)].z = pos.vz + g_BattleCameraSlots[g_BattleCameraCursor].follow.z;
    g_BattleCameraSlots[g_BattleCameraCursor].follow.framesLeft--;
}

static void BattleCameraTargetFollowTick(void) {
    SVECTOR pos;
    s16 actor;
    s16 bone;

    if (g_BattleCameraSlots[g_BattleCameraCursor].follow.framesLeft == 1) {
        g_BattleCameraSlots[g_BattleCameraCursor].follow.id = -1;
    }
    CAMERA_SCRATCH(argument) = actor = g_BattleCameraSlots[g_BattleCameraCursor].follow.actor;
    CAMERA_SCRATCH(bone) = bone = g_BattleCameraSlots[g_BattleCameraCursor].follow.bone;
    CAMERA_SCRATCH(variant) = g_BattleCameraSlots[g_BattleCameraCursor].follow.variant;
    BattleGetPartPosition(actor, bone, &pos);
    g_BattleCameraTargetStates[CAMERA_SCRATCH(variant)].x = pos.vx + g_BattleCameraSlots[g_BattleCameraCursor].follow.x;
    g_BattleCameraTargetStates[CAMERA_SCRATCH(variant)].y = pos.vy + g_BattleCameraSlots[g_BattleCameraCursor].follow.y;
    g_BattleCameraTargetStates[CAMERA_SCRATCH(variant)].z = pos.vz + g_BattleCameraSlots[g_BattleCameraCursor].follow.z;
    g_BattleCameraSlots[g_BattleCameraCursor].follow.framesLeft--;
}

static void BattleCameraSetToBone(s16 actor, s16 bone, s16 variant) {
    SVECTOR pos;

    BattleGetPartPosition(actor, bone, &pos);
    g_BattleCameraPosStates[variant].x = pos.vx + CAMERA_SCRATCH_U16(x);
    g_BattleCameraPosStates[variant].y = pos.vy + CAMERA_SCRATCH_U16(y);
    g_BattleCameraPosStates[variant].z = pos.vz + CAMERA_SCRATCH_U16(z);
}

static void BattleCameraTargetSetToBone(s16 actor, s16 bone, s16 variant) {
    SVECTOR pos;

    BattleGetPartPosition(actor, bone, &pos);
    g_BattleCameraTargetStates[variant].x = pos.vx + CAMERA_SCRATCH_U16(x);
    g_BattleCameraTargetStates[variant].y = pos.vy + CAMERA_SCRATCH_U16(y);
    g_BattleCameraTargetStates[variant].z = pos.vz + CAMERA_SCRATCH_U16(z);
}

static void BattleCameraAddBonePosition(s16 actor, s16 bone) {
    SVECTOR pos;

    BattleGetPartPosition(actor, bone, &pos);
    CAMERA_SCRATCH(x) += pos.vx;
    CAMERA_SCRATCH(y) += pos.vy;
    CAMERA_SCRATCH(z) += pos.vz;
}

// This and the next two functions are unused.
static void BattleCameraReadFollowArgs(u8* sequence, u8 variant) {
    CAMERA_SCRATCH(unit) = BattleCameraReadS16(sequence, variant);
    CAMERA_SCRATCH(bone) = BattleCameraReadS16(sequence, variant);
    CAMERA_SCRATCH(variant) = BattleCameraReadS16(sequence, variant);
    CAMERA_SCRATCH(x) = BattleCameraReadS16(sequence, variant);
    CAMERA_SCRATCH(y) = BattleCameraReadS16(sequence, variant);
    CAMERA_SCRATCH(z) = BattleCameraReadS16(sequence, variant);
    CAMERA_SCRATCH(argument) = sequence[g_BattleCameraPosStates[variant].cursor++];
}

static void BattleCameraTargetReadFollowArgs(u8* sequence, u8 variant) {
    CAMERA_SCRATCH(unit) = BattleCameraTargetReadS16(sequence, variant);
    CAMERA_SCRATCH(bone) = BattleCameraTargetReadS16(sequence, variant);
    CAMERA_SCRATCH(variant) = BattleCameraTargetReadS16(sequence, variant);
    CAMERA_SCRATCH(x) = BattleCameraTargetReadS16(sequence, variant);
    CAMERA_SCRATCH(y) = BattleCameraTargetReadS16(sequence, variant);
    CAMERA_SCRATCH(z) = BattleCameraTargetReadS16(sequence, variant);
    CAMERA_SCRATCH(argument) = sequence[g_BattleCameraTargetStates[variant].cursor++];
}

static void BattleCameraStoreFollowArgs(s32 slot, u8 variant) {
    g_BattleCameraSlots[slot].followArgs.variant = variant;
    g_BattleCameraSlots[slot].followArgs.framesLeft = CAMERA_SCRATCH(argument);
    g_BattleCameraSlots[slot].followArgs.x = CAMERA_SCRATCH(x);
    g_BattleCameraSlots[slot].followArgs.y = CAMERA_SCRATCH(y);
    g_BattleCameraSlots[slot].followArgs.z = CAMERA_SCRATCH(z);
    g_BattleCameraSlots[slot].followArgs.unit = CAMERA_SCRATCH(unit);
    g_BattleCameraSlots[slot].followArgs.bone = CAMERA_SCRATCH(bone);
    g_BattleCameraSlots[slot].followArgs.listedVariant = CAMERA_SCRATCH(variant);
}

static s16 BattleAbsDiff(s16 a, s16 b) {
    s32 delta = a - b;

    return SquareRoot0(delta * delta);
}

static s32 BattleApplySign(s32 sign, s32 value) { return sign < 0 ? -value : value; }

static inline void BattleCameraMoveSetSteps(BattleCameraMoveSlot* slot) {
    slot->stepX =
        ((BattleApplySign(slot->toX - slot->fromX, BattleAbsDiff(slot->toX, slot->fromX)) + 1) * 16) / slot->framesLeft;
    slot->stepY =
        ((BattleApplySign(slot->toY - slot->fromY, BattleAbsDiff(slot->toY, slot->fromY)) + 1) * 16) / slot->framesLeft;
    slot->stepZ =
        ((BattleApplySign(slot->toZ - slot->fromZ, BattleAbsDiff(slot->toZ, slot->fromZ)) + 1) * 16) / slot->framesLeft;
}

static void BattleCameraMoveStart(s16 slotIndex);
static void BattleCameraMoveStep(s16 slotIndex);

static void BattleCameraMoveTick(void) {
    switch (g_BattleCameraSlots[g_BattleCameraCursor].move.state) {
    case 0:
        BattleCameraMoveStart(g_BattleCameraCursor);
        BattleCameraMoveStep(g_BattleCameraCursor);
        return;
    case 1:
        BattleCameraMoveStep(g_BattleCameraCursor);
        return;
    }
}

static void BattleCameraMoveStart(s16 slotIndex) {
    BattleCameraMoveSlot* slot = &g_BattleCameraSlots[slotIndex].move;

    slot->state++;
    BattleCameraMoveSetSteps(slot);
}

static void BattleCameraMoveStep(s16 slotIndex) {
    BattleCameraMoveSlot* slot = &g_BattleCameraSlots[slotIndex].move;

    if (slot->framesLeft == 1) {
        slot->id = -1;
        g_BattleCameraPosStates[slot->variant].x = slot->toX;
        g_BattleCameraPosStates[slot->variant].y = slot->toY;
        g_BattleCameraPosStates[slot->variant].z = slot->toZ;
        return;
    }
    // BUG: the fraction of a step is lost in every frame. The last frame jumps to the end point.
    CAMERA_SCRATCH(x) = g_BattleCameraPosStates[slot->variant].x * 16;
    CAMERA_SCRATCH(y) = g_BattleCameraPosStates[slot->variant].y * 16;
    CAMERA_SCRATCH(z) = g_BattleCameraPosStates[slot->variant].z * 16;
    g_BattleCameraPosStates[slot->variant].x = (slot->stepX + CAMERA_SCRATCH(x)) >> 4;
    g_BattleCameraPosStates[slot->variant].y = (slot->stepY + CAMERA_SCRATCH(y)) >> 4;
    g_BattleCameraPosStates[slot->variant].z = (slot->stepZ + CAMERA_SCRATCH(z)) >> 4;
    slot->framesLeft--;
}

static void BattleCameraTargetMoveStart(s16 slotIndex);
static void BattleCameraTargetMoveStep(s16 slotIndex);

static void BattleCameraTargetMoveTick(void) {
    switch (g_BattleCameraSlots[g_BattleCameraCursor].move.state) {
    case 0:
        BattleCameraTargetMoveStart(g_BattleCameraCursor);
        BattleCameraTargetMoveStep(g_BattleCameraCursor);
        return;
    case 1:
        BattleCameraTargetMoveStep(g_BattleCameraCursor);
        return;
    }
}

static void BattleCameraTargetMoveStart(s16 slotIndex) {
    BattleCameraMoveSlot* slot = &g_BattleCameraSlots[slotIndex].move;

    slot->state++;
    BattleCameraMoveSetSteps(slot);
}

static void BattleCameraTargetMoveStep(s16 slotIndex) {
    BattleCameraMoveSlot* slot = &g_BattleCameraSlots[slotIndex].move;

    if (slot->framesLeft == 1) {
        slot->id = -1;
        g_BattleCameraTargetStates[slot->variant].x = slot->toX;
        g_BattleCameraTargetStates[slot->variant].y = slot->toY;
        g_BattleCameraTargetStates[slot->variant].z = slot->toZ;
        return;
    }
    // BUG: as in BattleCameraMoveStep
    CAMERA_SCRATCH(x) = g_BattleCameraTargetStates[slot->variant].x * 16;
    CAMERA_SCRATCH(y) = g_BattleCameraTargetStates[slot->variant].y * 16;
    CAMERA_SCRATCH(z) = g_BattleCameraTargetStates[slot->variant].z * 16;
    g_BattleCameraTargetStates[slot->variant].x = (slot->stepX + CAMERA_SCRATCH(x)) >> 4;
    g_BattleCameraTargetStates[slot->variant].y = (slot->stepY + CAMERA_SCRATCH(y)) >> 4;
    g_BattleCameraTargetStates[slot->variant].z = (slot->stepZ + CAMERA_SCRATCH(z)) >> 4;
    slot->framesLeft--;
}

static void BattleCameraReturnToDefault(void) {
    s32 dx;
    s32 dy;
    s32 dz;
    s32 targetDx;
    s32 targetDy;
    s32 targetDz;

    g_BattleCameraPosStates[CAM_STATE_DEFAULT].x = g_BattleCameraPos.vx;
    g_BattleCameraPosStates[CAM_STATE_DEFAULT].y = g_BattleCameraPos.vy;
    g_BattleCameraPosStates[CAM_STATE_DEFAULT].z = g_BattleCameraPos.vz;
    g_BattleCameraTargetStates[CAM_STATE_DEFAULT].x = g_BattleCameraTarget.vx;
    g_BattleCameraTargetStates[CAM_STATE_DEFAULT].y = g_BattleCameraTarget.vy;
    g_BattleCameraTargetStates[CAM_STATE_DEFAULT].z = g_BattleCameraTarget.vz;
    if (g_BattleCameraReturning != 0) {
        dx = (g_BattleData.activeEncounter.camera.pos.x - g_BattleCameraPos.vx) / 2;
        g_BattleCameraPosStates[CAM_STATE_DEFAULT].x = g_BattleCameraPos.vx + dx;
        dy = (g_BattleData.activeEncounter.camera.pos.y - g_BattleCameraPos.vy) / 2;
        g_BattleCameraPosStates[CAM_STATE_DEFAULT].y = g_BattleCameraPos.vy + dy;
        dz = (g_BattleData.activeEncounter.camera.pos.z - g_BattleCameraPos.vz) / 2;
        g_BattleCameraPosStates[CAM_STATE_DEFAULT].z = g_BattleCameraPos.vz + dz;
        targetDx = (g_BattleData.activeEncounter.camera.target.x - g_BattleCameraTarget.vx) / 2;
        g_BattleCameraTargetStates[CAM_STATE_DEFAULT].x = g_BattleCameraTarget.vx + targetDx;
        targetDy = (g_BattleData.activeEncounter.camera.target.y - g_BattleCameraTarget.vy) / 2;
        g_BattleCameraTargetStates[CAM_STATE_DEFAULT].y = g_BattleCameraTarget.vy + targetDy;
        targetDz = (g_BattleData.activeEncounter.camera.target.z - g_BattleCameraTarget.vz) / 2;
        g_BattleCameraTargetStates[CAM_STATE_DEFAULT].z = g_BattleCameraTarget.vz + targetDz;
        if (dx == 0 && dy == 0 && dz == 0 && targetDx == 0 && targetDy == 0 && targetDz == 0) {
            g_BattleCameraReturning = 0;
        }
    }
}
