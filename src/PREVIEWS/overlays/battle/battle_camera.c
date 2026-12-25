//! PSYQ=3.3 CC1=2.6.3 COMM=true
#include "battle/battle_private.h"
#include <libetc.h>

#define CAMERA_SCRATCH(field) (*(s32*)CAMERA_SCRATCH_PTR(field))
#define CAMERA_SCRATCH_S16(field) (*(s16*)CAMERA_SCRATCH_PTR(field))
#define CAMERA_SCRATCH_U16(field) (*(u16*)CAMERA_SCRATCH_PTR(field))
// The next byte of the script that is running
#define NEXT_POS_BYTE (scratch->sequence[g_BattleCameraPosStates[variant].cursor++])
#define NEXT_TARGET_BYTE (scratch->sequence[g_BattleCameraTargetStates[variant].cursor++])

static void BattleApplyCameraVariant(s16 variant);
static void BattleExecuteCameraPositionScript(u8 variant, s16 attackEffectId, s16 scriptId);
static void BattleCameraOrbitTick(void);
static void BattleCameraMoveToBone(s16 actor, u8 variant, u8* sequence, u8 focused);
static void BattleExecuteCameraTargetScript(u8 variant, s16 attackEffectId, s16 scriptId);
static s16 BattleCameraReadS16(u8* sequence, u8 variant);
static s16 BattleCameraTargetReadS16(u8* sequence, u8 variant);
static void BattleCameraFollowTick(void);
static void BattleCameraTargetFollowTick(void);
static void BattleCameraSetToBone(s16 actor, s16 bone, s16 variant, u8 focused);
static void BattleCameraTargetSetToBone(s16 actor, s16 bone, s16 variant);
static void BattleCameraAddBonePosition(s16 actor, s16 bone, u8 variant, u8 focused);
static void BattleCameraTargetAddBonePosition(s16 actor, s16 bone);
static s32 BattleCameraAdjustTargetHeight(s32 y, u8 actor);
static void BattleCameraMoveTick(void);
static void BattleCameraMoveStart(s16 slotIndex);
static void BattleCameraMoveStep(s16 slotIndex);
static void BattleCameraTargetMoveTick(void);
static void BattleCameraTargetMoveStart(s16 slotIndex);
static void BattleCameraTargetMoveStep(s16 slotIndex);
static void BattleCameraScaleOffset(s16 actor, u8 variant, u8 focused);
static void BattleCameraReturnToDefault(void);
static s32 BattleEaseCosine(s32 from, s32 to, s32 duration, s32 elapsed);

u8** g_BattleOpeningCameraTable = g_BattleOpeningCameraScripts;
u8** g_BattleOpeningTargetTable = g_BattleOpeningTargetScripts;
// Scripts of BattleCameraPosOp and BattleCameraTargetOp for the opening of a battle; operands of two bytes are little
// endian. Most start at a point (249 or 250: SET x, y, z), move to the placement of the formation (226) and wait for as
// many frames (245 SET_WAIT, 244 WAIT, 255 END); the zeros behind are padding.
static u8 s_OpeningCamera0[] = {249, 232, 3, 0, 131, 232, 3, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget0[] = {250, 24, 252, 24, 252, 24, 252, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera1[] = {249, 136, 19, 156, 255, 64, 31, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget1[] = {250, 232, 3, 24, 252, 136, 19, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera2[] = {249, 136, 19, 156, 255, 160, 15, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget2[] = {250, 120, 236, 156, 255, 120, 236, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera3[] = {249, 136, 19, 156, 255, 96, 240, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget3[] = {250, 24, 252, 48, 248, 24, 252, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera4[] = {249, 136, 19, 156, 255, 192, 224, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget4[] = {250, 48, 248, 156, 255, 16, 39, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera5[] = {249, 136, 19, 120, 236, 64, 31, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget5[] = {250, 72, 244, 96, 240, 208, 7, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera6[] = {249, 136, 19, 120, 236, 160, 15, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget6[] = {250, 72, 244, 120, 236, 160, 15, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera7[] = {249, 136, 19, 120, 236, 96, 240, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget7[] = {250, 232, 3, 48, 248, 160, 15, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera8[] = {249, 136, 19, 120, 236, 192, 224, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget8[] = {250, 232, 3, 144, 232, 136, 19, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera9[] = {249, 136, 19, 32, 209, 64, 31, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget9[] = {250, 120, 236, 192, 224, 184, 11, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera10[] = {249, 136, 19, 32, 209, 160, 15, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget10[] = {250, 24, 252, 24, 252, 136, 19, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera11[] = {249, 136, 19, 32, 209, 96, 240, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget11[] = {250, 232, 3, 96, 240, 64, 31, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera12[] = {249, 136, 19, 32, 209, 192, 224, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget12[] = {250, 72, 244, 24, 252, 184, 11, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera13[] = {249, 136, 19, 224, 177, 64, 31, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget13[] = {250, 24, 252, 144, 232, 112, 23, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera14[] = {249, 136, 19, 224, 177, 160, 15, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget14[] = {250, 48, 248, 24, 252, 32, 209, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera15[] = {249, 136, 19, 224, 177, 96, 240, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget15[] = {250, 10, 0, 192, 224, 232, 3, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera16[] = {249, 136, 19, 224, 177, 192, 224, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget16[] = {250, 24, 252, 24, 252, 184, 11, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera17[] = {249, 208, 7, 156, 255, 64, 31, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget17[] = {250, 24, 252, 24, 252, 136, 19, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera18[] = {249, 208, 7, 156, 255, 160, 15, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget18[] = {250, 120, 236, 156, 255, 120, 236, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera19[] = {249, 208, 7, 156, 255, 96, 240, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget19[] = {250, 72, 244, 80, 251, 24, 252, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera20[] = {249, 208, 7, 156, 255, 192, 224, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget20[] = {250, 48, 248, 156, 255, 16, 39, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera21[] = {249, 208, 7, 120, 236, 64, 31, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget21[] = {250, 72, 244, 96, 240, 208, 7, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera22[] = {249, 208, 7, 120, 236, 160, 15, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget22[] = {250, 120, 236, 48, 248, 184, 11, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera23[] = {249, 208, 7, 120, 236, 96, 240, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget23[] = {250, 232, 3, 72, 244, 16, 39, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera24[] = {249, 208, 7, 120, 236, 192, 224, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget24[] = {250, 208, 7, 120, 236, 32, 78, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera25[] = {249, 208, 7, 32, 209, 64, 31, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget25[] = {250, 120, 236, 192, 224, 72, 244, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera26[] = {249, 208, 7, 32, 209, 160, 15, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget26[] = {250, 72, 244, 24, 252, 136, 19, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera27[] = {249, 208, 7, 32, 209, 96, 240, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget27[] = {250, 232, 3, 96, 240, 64, 31, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera28[] = {249, 208, 7, 32, 209, 192, 224, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget28[] = {250, 72, 244, 24, 252, 184, 11, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera29[] = {249, 208, 7, 224, 177, 64, 31, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget29[] = {250, 24, 252, 144, 232, 112, 23, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera30[] = {249, 208, 7, 224, 177, 160, 15, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget30[] = {250, 48, 248, 24, 252, 32, 209, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera31[] = {249, 208, 7, 224, 177, 96, 240, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget31[] = {250, 72, 244, 192, 224, 16, 39, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera32[] = {249, 208, 7, 224, 177, 192, 224, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget32[] = {250, 24, 252, 24, 252, 184, 11, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera33[] = {249, 48, 248, 156, 255, 64, 31, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget33[] = {250, 24, 252, 156, 255, 24, 252, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera34[] = {249, 48, 248, 156, 255, 160, 15, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget34[] = {250, 120, 236, 156, 255, 120, 236, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera35[] = {249, 48, 248, 156, 255, 96, 240, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget35[] = {250, 168, 228, 24, 252, 232, 3, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera36[] = {249, 48, 248, 156, 255, 192, 224, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget36[] = {250, 216, 220, 24, 252, 16, 39, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera37[] = {249, 48, 248, 120, 236, 64, 31, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget37[] = {250, 72, 244, 96, 240, 208, 7, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera38[] = {249, 48, 248, 120, 236, 160, 15, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget38[] = {250, 120, 236, 48, 248, 136, 19, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera39[] = {249, 48, 248, 120, 236, 96, 240, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget39[] = {250, 232, 3, 72, 244, 16, 39, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera40[] = {249, 48, 248, 120, 236, 192, 224, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget40[] = {250, 160, 15, 120, 236, 152, 58, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera41[] = {249, 48, 248, 32, 209, 64, 31, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget41[] = {250, 120, 236, 192, 224, 72, 244, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera42[] = {249, 48, 248, 32, 209, 160, 15, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget42[] = {250, 136, 19, 24, 252, 152, 58, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera43[] = {249, 48, 248, 32, 209, 96, 240, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget43[] = {250, 232, 3, 96, 240, 64, 31, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera44[] = {249, 48, 248, 32, 209, 192, 224, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget44[] = {250, 72, 244, 24, 252, 184, 11, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera45[] = {249, 48, 248, 224, 177, 64, 31, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget45[] = {250, 48, 248, 24, 252, 192, 224, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera46[] = {249, 48, 248, 224, 177, 160, 15, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget46[] = {250, 120, 236, 144, 232, 184, 11, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera47[] = {249, 48, 248, 224, 177, 96, 240, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget47[] = {250, 72, 244, 72, 244, 16, 39, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera48[] = {249, 48, 248, 224, 177, 192, 224, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget48[] = {250, 24, 252, 24, 252, 184, 11, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera49[] = {
    249, 0, 0, 160, 250, 128, 6, 245, 30, 244, 221, 1, 226, 120, 245, 120, 244, 255, 0, 0,
};
static u8 s_OpeningTarget49[] = {
    250, 0, 0, 240, 248, 128, 0, 245, 30, 244, 221, 1, 226, 120, 245, 120, 244, 255, 0, 0,
};
static u8 s_OpeningCamera50[] = {
    249, 0, 0, 96, 243, 248, 9, 245, 30, 244, 221, 2, 226, 120, 245, 120, 244, 255, 0, 0,
};
static u8 s_OpeningTarget50[] = {
    250, 0, 0, 79, 241, 248, 248, 245, 30, 244, 221, 2, 226, 120, 245, 120, 244, 255, 0, 0,
};
static u8 s_OpeningCamera51[] = {249, 161, 205, 28, 223, 241, 94, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget51[] = {250, 160, 236, 50, 253, 80, 8, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera52[] = {249, 39, 41, 163, 253, 158, 74, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget52[] = {250, 72, 247, 149, 252, 109, 247, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera53[] = {249, 161, 69, 120, 230, 218, 222, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget53[] = {250, 0, 0, 2, 243, 180, 236, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera54[] = {249, 0, 0, 252, 234, 255, 127, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget54[] = {250, 0, 0, 48, 248, 232, 3, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera55[] = {249, 166, 68, 56, 236, 100, 228, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget55[] = {250, 0, 0, 16, 249, 12, 242, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera56[] = {249, 222, 199, 198, 234, 42, 72, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget56[] = {250, 238, 227, 182, 243, 43, 30, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera57[] = {
    245, 25, 244, 230, 0, 0,   225, 246, 248, 254, 60,  245, 60, 244,
    245, 15, 244, 221, 1, 226, 80,  245, 80,  244, 255, 0,   0,  0,
};
static u8 s_OpeningTarget57[] = {
    245, 25, 244, 230, 0, 0,   1,  246, 248, 248, 60,  245, 60, 244,
    245, 15, 244, 221, 1, 226, 80, 245, 80,  244, 255, 0,   0,  0,
};
static u8 s_OpeningCamera58[] = {217, 245, 30, 244, 221, 1, 226, 100, 245, 100, 244, 255};
static u8 s_OpeningTarget58[] = {217, 245, 30, 244, 221, 1, 226, 100, 245, 100, 244, 255};
static u8 s_OpeningCamera59[] = {217, 221, 1, 226, 50, 245, 50, 244, 221, 2, 226, 50, 245, 50, 244, 255};
static u8 s_OpeningTarget59[] = {217, 221, 1, 226, 50, 245, 50, 244, 221, 2, 226, 50, 245, 50, 244, 255};
static u8 s_OpeningCamera60[] = {217, 221, 0, 226, 1, 245, 1, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget60[] = {217, 221, 0, 226, 1, 245, 1, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera61[] = {217, 221, 1, 226, 1, 245, 1, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget61[] = {217, 221, 1, 226, 1, 245, 1, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera62[] = {217, 221, 2, 226, 1, 245, 1, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget62[] = {217, 221, 2, 226, 1, 245, 1, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera63[] = {217, 221, 3, 226, 1, 245, 1, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget63[] = {217, 221, 3, 226, 1, 245, 1, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera64[] = {249, 48, 117, 184, 222, 59, 209, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget64[] = {250, 0, 0, 95, 12, 172, 0, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera65[] = {249, 104, 197, 208, 138, 48, 117, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget65[] = {250, 120, 236, 0, 0, 16, 39, 226, 49, 245, 49, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera66[] = {249, 0, 125, 232, 3, 240, 216, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget66[] = {250, 0, 0, 48, 248, 244, 1, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera67[] = {249, 0, 0, 88, 158, 96, 109, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget67[] = {250, 0, 0, 56, 205, 96, 240, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera68[] = {
    230, 0, 0, 56,  255, 160, 15,  28, 245, 28, 244, 230, 0, 0,   224, 252, 104, 197, 50,  245, 50, 244,
    230, 0, 0, 124, 252, 120, 236, 40, 245, 40, 244, 221, 2, 226, 30,  245, 30,  244, 255, 0,   0,  0,
};
static u8 s_OpeningTarget68[] = {
    230, 0,  0,   112, 254, 64, 31,  23, 245, 23,  244, 230, 0,   0,   68, 253, 192, 224, 55, 245, 55,  244, 230, 0,
    0,   24, 252, 232, 3,   40, 245, 40, 244, 245, 20,  244, 220, 221, 2,  226, 10,  245, 10, 244, 219, 255, 0,   0,
};
static u8 s_OpeningCamera69[] = {
    230, 108, 8, 141, 248, 122, 224, 37,  245, 37,  244, 230, 0,  0,   249, 249, 164, 237,
    1,   245, 1, 244, 245, 20,  244, 221, 1,   226, 40,  245, 40, 244, 215, 0,   0,   255,
};
static u8 s_OpeningTarget69[] = {
    230, 0,   0, 137, 252, 5,  248, 37,  245, 37,  244, 230, 0,  0,   8,   255, 164, 6,
    1,   245, 1, 244, 245, 20, 244, 221, 1,   226, 40,  245, 40, 244, 255, 0,   0,   0,
};
static u8 s_OpeningCamera70[] = {217, 221, 0, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget70[] = {217, 221, 0, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera71[] = {217, 221, 1, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget71[] = {217, 221, 1, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera72[] = {217, 221, 2, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget72[] = {217, 221, 2, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera73[] = {217, 221, 3, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget73[] = {217, 221, 3, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera74[] = {249, 24, 252, 208, 138, 232, 3, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget74[] = {250, 232, 3, 0, 0, 240, 216, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera75[] = {217, 221, 1, 226, 30, 245, 30, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget75[] = {217, 221, 1, 226, 30, 245, 30, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera76[] = {249, 192, 224, 80, 201, 0, 0, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget76[] = {250, 88, 158, 216, 220, 0, 0, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera77[] = {
    217, 221, 1, 226, 1, 245, 1, 244, 245, 53, 244, 221, 2, 226, 100, 245, 100, 244, 255, 0,
};
static u8 s_OpeningTarget77[] = {
    217, 221, 1, 226, 1, 245, 1, 244, 245, 50, 244, 221, 2, 226, 100, 245, 100, 244, 255, 0,
};
static u8 s_OpeningCamera78[] = {249, 0, 0, 24, 252, 240, 216, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget78[] = {250, 0, 0, 96, 240, 224, 177, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera79[] = {249, 0, 0, 120, 236, 48, 117, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget79[] = {250, 0, 0, 212, 254, 152, 58, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera80[] = {217, 221, 0, 226, 30, 245, 30, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget80[] = {217, 221, 0, 226, 30, 245, 30, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera81[] = {217, 221, 1, 226, 30, 245, 30, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget81[] = {217, 221, 1, 226, 30, 245, 30, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera82[] = {217, 221, 2, 226, 30, 245, 30, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget82[] = {217, 221, 2, 226, 30, 245, 30, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera83[] = {217, 221, 3, 226, 30, 245, 30, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget83[] = {217, 221, 3, 226, 30, 245, 30, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera84[] = {217, 221, 0, 226, 30, 245, 30, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget84[] = {217, 221, 0, 226, 30, 245, 30, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera85[] = {249, 0, 0, 160, 146, 144, 101, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget85[] = {250, 0, 0, 96, 240, 64, 31, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera86[] = {249, 24, 121, 208, 138, 0, 0, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget86[] = {250, 0, 0, 208, 7, 0, 0, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera87[] = {249, 0, 0, 168, 228, 168, 97, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget87[] = {250, 0, 0, 24, 252, 232, 3, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera88[] = {
    215, 0,   88,  219, 249, 255, 127, 184, 34,  192, 2,   230, 46,  98,  184, 25,  213, 2,   59,  245, 59,  244,
    230, 21,  3,   56,  0,   126, 1,   1,   245, 1,   244, 214, 245, 6,   244, 230, 46,  98,  184, 25,  213, 2,
    1,   245, 1,   244, 230, 93,  68,  184, 16,  234, 2,   40,  245, 40,  244, 230, 104, 4,   56,  254, 11,  254,
    1,   245, 1,   244, 214, 245, 5,   244, 230, 93,  68,  184, 16,  234, 2,   1,   245, 1,   244, 230, 139, 38,
    184, 7,   254, 2,   30,  245, 30,  244, 230, 123, 1,   248, 253, 106, 5,   1,   245, 1,   244, 214, 245, 4,
    244, 230, 247, 2,   120, 252, 255, 250, 1,   245, 1,   244, 214, 245, 4,   244, 230, 206, 255, 56,  253, 6,
    4,   1,   245, 1,   244, 214, 245, 4,   244, 230, 139, 38,  184, 7,   254, 2,   1,   245, 1,   244, 230, 186,
    8,   184, 254, 19,  3,   20,  245, 20,  244, 230, 82,  0,   120, 252, 13,  253, 1,   245, 1,   244, 214, 245,
    3,   244, 230, 0,   0,   120, 253, 36,  5,   1,   245, 1,   244, 214, 245, 3,   244, 230, 57,  0,   120, 252,
    175, 252, 1,   245, 1,   244, 214, 245, 3,   244, 218, 226, 30,  245, 30,  244, 215, 0,   0,   255, 0,   0,
};
static u8 s_OpeningTarget88[] = {
    220, 250, 0,   0,   48,  254, 224, 0,   230, 0,   0,   48,  254, 224, 0,   59,  245, 59,  244, 230, 0,   0,   224,
    253, 164, 6,   1,   245, 1,   244, 245, 6,   244, 230, 0,   0,   48,  254, 224, 0,   1,   245, 1,   244, 230, 0,
    0,   48,  254, 224, 0,   40,  245, 40,  244, 230, 0,   0,   238, 252, 176, 251, 1,   245, 1,   244, 245, 5,   244,
    230, 0,   0,   48,  254, 224, 0,   1,   245, 1,   244, 230, 0,   0,   48,  254, 224, 0,   30,  245, 30,  244, 230,
    0,   0,   104, 253, 144, 6,   1,   245, 1,   244, 245, 4,   244, 230, 0,   0,   152, 252, 112, 251, 1,   245, 1,
    244, 245, 4,   244, 230, 0,   0,   110, 253, 4,   6,   1,   245, 1,   244, 245, 4,   244, 230, 0,   0,   48,  254,
    224, 0,   1,   245, 1,   244, 230, 0,   0,   48,  254, 224, 0,   20,  245, 20,  244, 230, 32,  0,   93,  252, 16,
    251, 1,   245, 1,   244, 245, 3,   244, 230, 0,   0,   12,  253, 36,  8,   1,   245, 1,   244, 245, 3,   244, 230,
    32,  0,   78,  252, 176, 250, 1,   245, 1,   244, 245, 3,   244, 219, 226, 30,  245, 30,  244, 255,
};
static u8 s_OpeningCamera89[] = {249, 0, 0, 213, 245, 168, 97, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget89[] = {250, 0, 0, 38, 248, 2, 251, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera90[] = {217, 221, 0, 226, 45, 245, 45, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget90[] = {217, 221, 0, 226, 45, 245, 45, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera91[] = {217, 221, 1, 226, 45, 245, 45, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget91[] = {217, 221, 1, 226, 45, 245, 45, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera92[] = {217, 221, 2, 226, 45, 245, 45, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget92[] = {217, 221, 2, 226, 45, 245, 45, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera93[] = {217, 221, 3, 226, 45, 245, 45, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget93[] = {217, 221, 3, 226, 45, 245, 45, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera94[] = {249, 208, 138, 112, 254, 128, 62, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget94[] = {250, 0, 0, 100, 25, 208, 7, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera95[] = {249, 32, 102, 16, 230, 124, 252, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget95[] = {250, 120, 236, 72, 244, 144, 1, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera96[] = {249, 96, 240, 0, 131, 0, 125, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget96[] = {250, 0, 0, 0, 0, 160, 15, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera97[] = {249, 96, 240, 64, 162, 0, 131, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget97[] = {250, 0, 0, 192, 224, 0, 0, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera98[] = {249, 80, 201, 208, 138, 40, 35, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget98[] = {250, 0, 0, 208, 7, 0, 0, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera99[] = {249, 48, 248, 0, 131, 32, 209, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget99[] = {250, 24, 252, 72, 244, 72, 244, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera100[] = {249, 0, 0, 104, 197, 48, 117, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget100[] = {250, 0, 0, 120, 236, 16, 39, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera101[] = {249, 172, 14, 248, 250, 121, 99, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget101[] = {250, 0, 0, 80, 251, 140, 0, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningCamera102[] = {249, 60, 33, 185, 239, 115, 30, 226, 60, 245, 60, 244, 255, 0, 0, 0};
static u8 s_OpeningTarget102[] = {250, 0, 0, 191, 251, 45, 3, 226, 60, 245, 60, 244, 255, 0, 0, 0};
u8* g_BattleOpeningCameraScripts[103] = {
    s_OpeningCamera0,   s_OpeningCamera1,  s_OpeningCamera2,  s_OpeningCamera3,  s_OpeningCamera4,   s_OpeningCamera5,
    s_OpeningCamera6,   s_OpeningCamera7,  s_OpeningCamera8,  s_OpeningCamera9,  s_OpeningCamera10,  s_OpeningCamera11,
    s_OpeningCamera12,  s_OpeningCamera13, s_OpeningCamera14, s_OpeningCamera15, s_OpeningCamera16,  s_OpeningCamera17,
    s_OpeningCamera18,  s_OpeningCamera19, s_OpeningCamera20, s_OpeningCamera21, s_OpeningCamera22,  s_OpeningCamera23,
    s_OpeningCamera24,  s_OpeningCamera25, s_OpeningCamera26, s_OpeningCamera27, s_OpeningCamera28,  s_OpeningCamera29,
    s_OpeningCamera30,  s_OpeningCamera31, s_OpeningCamera32, s_OpeningCamera33, s_OpeningCamera34,  s_OpeningCamera35,
    s_OpeningCamera36,  s_OpeningCamera37, s_OpeningCamera38, s_OpeningCamera39, s_OpeningCamera40,  s_OpeningCamera41,
    s_OpeningCamera42,  s_OpeningCamera43, s_OpeningCamera44, s_OpeningCamera45, s_OpeningCamera46,  s_OpeningCamera47,
    s_OpeningCamera48,  s_OpeningCamera49, s_OpeningCamera50, s_OpeningCamera51, s_OpeningCamera52,  s_OpeningCamera53,
    s_OpeningCamera54,  s_OpeningCamera55, s_OpeningCamera56, s_OpeningCamera57, s_OpeningCamera58,  s_OpeningCamera59,
    s_OpeningCamera60,  s_OpeningCamera61, s_OpeningCamera62, s_OpeningCamera63, s_OpeningCamera64,  s_OpeningCamera65,
    s_OpeningCamera66,  s_OpeningCamera67, s_OpeningCamera68, s_OpeningCamera69, s_OpeningCamera70,  s_OpeningCamera71,
    s_OpeningCamera72,  s_OpeningCamera73, s_OpeningCamera74, s_OpeningCamera75, s_OpeningCamera76,  s_OpeningCamera77,
    s_OpeningCamera78,  s_OpeningCamera79, s_OpeningCamera80, s_OpeningCamera81, s_OpeningCamera82,  s_OpeningCamera83,
    s_OpeningCamera84,  s_OpeningCamera85, s_OpeningCamera86, s_OpeningCamera87, s_OpeningCamera88,  s_OpeningCamera89,
    s_OpeningCamera90,  s_OpeningCamera91, s_OpeningCamera92, s_OpeningCamera93, s_OpeningCamera94,  s_OpeningCamera95,
    s_OpeningCamera96,  s_OpeningCamera97, s_OpeningCamera98, s_OpeningCamera99, s_OpeningCamera100, s_OpeningCamera101,
    s_OpeningCamera102,
};
u8* g_BattleOpeningTargetScripts[103] = {
    s_OpeningTarget0,   s_OpeningTarget1,  s_OpeningTarget2,  s_OpeningTarget3,  s_OpeningTarget4,   s_OpeningTarget5,
    s_OpeningTarget6,   s_OpeningTarget7,  s_OpeningTarget8,  s_OpeningTarget9,  s_OpeningTarget10,  s_OpeningTarget11,
    s_OpeningTarget12,  s_OpeningTarget13, s_OpeningTarget14, s_OpeningTarget15, s_OpeningTarget16,  s_OpeningTarget17,
    s_OpeningTarget18,  s_OpeningTarget19, s_OpeningTarget20, s_OpeningTarget21, s_OpeningTarget22,  s_OpeningTarget23,
    s_OpeningTarget24,  s_OpeningTarget25, s_OpeningTarget26, s_OpeningTarget27, s_OpeningTarget28,  s_OpeningTarget29,
    s_OpeningTarget30,  s_OpeningTarget31, s_OpeningTarget32, s_OpeningTarget33, s_OpeningTarget34,  s_OpeningTarget35,
    s_OpeningTarget36,  s_OpeningTarget37, s_OpeningTarget38, s_OpeningTarget39, s_OpeningTarget40,  s_OpeningTarget41,
    s_OpeningTarget42,  s_OpeningTarget43, s_OpeningTarget44, s_OpeningTarget45, s_OpeningTarget46,  s_OpeningTarget47,
    s_OpeningTarget48,  s_OpeningTarget49, s_OpeningTarget50, s_OpeningTarget51, s_OpeningTarget52,  s_OpeningTarget53,
    s_OpeningTarget54,  s_OpeningTarget55, s_OpeningTarget56, s_OpeningTarget57, s_OpeningTarget58,  s_OpeningTarget59,
    s_OpeningTarget60,  s_OpeningTarget61, s_OpeningTarget62, s_OpeningTarget63, s_OpeningTarget64,  s_OpeningTarget65,
    s_OpeningTarget66,  s_OpeningTarget67, s_OpeningTarget68, s_OpeningTarget69, s_OpeningTarget70,  s_OpeningTarget71,
    s_OpeningTarget72,  s_OpeningTarget73, s_OpeningTarget74, s_OpeningTarget75, s_OpeningTarget76,  s_OpeningTarget77,
    s_OpeningTarget78,  s_OpeningTarget79, s_OpeningTarget80, s_OpeningTarget81, s_OpeningTarget82,  s_OpeningTarget83,
    s_OpeningTarget84,  s_OpeningTarget85, s_OpeningTarget86, s_OpeningTarget87, s_OpeningTarget88,  s_OpeningTarget89,
    s_OpeningTarget90,  s_OpeningTarget91, s_OpeningTarget92, s_OpeningTarget93, s_OpeningTarget94,  s_OpeningTarget95,
    s_OpeningTarget96,  s_OpeningTarget97, s_OpeningTarget98, s_OpeningTarget99, s_OpeningTarget100, s_OpeningTarget101,
    s_OpeningTarget102,
};
u8 g_BattleIdleCameraScript[4] = {CAM_POS_END, 0, 0, 0};
u8 g_BattleIdleTargetScript[4] = {CAM_TARGET_END, 68, 68, 68};
u8 g_BattleCameraTargetOnGround;
BattleCameraSlot g_BattleCameraSlots[16];
s16 g_BattleCameraCursor;
u8 g_BattleCameraVariant;
u8 g_BattleCameraReturning;
SVECTOR g_BattleCameraTarget;
BattleCameraPosState g_BattleCameraPosStates[NUM_CAMERA_VARIANTS + 1];
BattleCameraTargetState g_BattleCameraTargetStates[NUM_CAMERA_VARIANTS + 1];
SVECTOR g_BattleCameraPos;
u8 g_BattleCameraFocusSlot;
u8 g_BattleCameraPlacement;
BattleCameraFile g_BattleCameraFile;

static void BattleUpdateReturnCamera(void) {
    BattleCameraReturnToDefault();
    BattleApplyCameraVariant(CAMERA_VARIANT_RETURN);
}

static void BattleSetPlacementCamera(void) {
    g_BattleCameraPos.vx = g_BattleData.activeEncounter.camera[g_BattleCameraPlacement].pos.x;
    g_BattleCameraPos.vy = g_BattleData.activeEncounter.camera[g_BattleCameraPlacement].pos.y;
    g_BattleCameraPos.vz = g_BattleData.activeEncounter.camera[g_BattleCameraPlacement].pos.z;
    g_BattleCameraTarget.vx = g_BattleData.activeEncounter.camera[g_BattleCameraPlacement].target.x;
    g_BattleCameraTarget.vy = g_BattleData.activeEncounter.camera[g_BattleCameraPlacement].target.y;
    g_BattleCameraTarget.vz = g_BattleData.activeEncounter.camera[g_BattleCameraPlacement].target.z;
}

// The three variants of every script run side by side; one of them is shown.
void BattleRunCameraScripts(s16 scriptId, s16 attackEffectId) {
    s32 i;

    if (g_BattleCameraHeld == 0) {
        for (i = 0; i < NUM_CAMERA_VARIANTS; i++) {
            BattleExecuteCameraTargetScript(i, attackEffectId, scriptId);
            BattleExecuteCameraPositionScript(i, attackEffectId, scriptId);
        }
        BattleCameraUpdate();
    }
}

void BattleSelectCamera(s16 scriptId) {
    if (g_BattleData.activeEncounter.setup.stageID == STAGE_ID_FINAL) {
        Savemap.config &= ~CONFIG_CAMERA_MASK;
    }
    if (g_BattleVictoryHandled == BATTLE_END_HANDLED) {
        if ((Savemap.config & CONFIG_CAMERA_MASK) == CONFIG_CAMERA_FIXED) {
            BattleSetPlacementCamera();
        } else {
            g_BattleCameraReturning = 1;
            BattleApplyCameraVariant(g_BattleCameraVariant);
        }
    } else if (g_BattleMenuModalWidgetId == 0 && g_BattleMenuLocked == 0) {
        BattleUpdateReturnCamera();
    } else {
        if (scriptId == CAM_SCRIPT_OPENING) {
            g_BattleCameraReturning = 1;
            BattleApplyCameraVariant(g_BattleCameraVariant);
        } else if (scriptId == CAM_SCRIPT_IDLE) {
            if ((Savemap.config & CONFIG_CAMERA_MASK) == CONFIG_CAMERA_FIXED) {
                BattleSetPlacementCamera();
            } else {
                BattleUpdateReturnCamera();
            }
        } else if ((Savemap.config & CONFIG_CAMERA_MASK) == CONFIG_CAMERA_FIXED) {
            // These scripts are shown with a fixed camera too.
#ifdef RETAIL
            if (scriptId == 59 || scriptId == 60 || scriptId == 69 || scriptId == 89 || scriptId == 109 ||
                scriptId == 119 || scriptId == 203) {
#else
            if (scriptId == 59 || scriptId == 60 || scriptId == 69 || scriptId == 89 || scriptId == 109 ||
                scriptId == 119) {
#endif
                if (g_BattleActorsReady == 1) {
                    BattleUpdateReturnCamera();
                } else {
                    g_BattleCameraReturning = 1;
                    BattleApplyCameraVariant(g_BattleCameraVariant);
                }
            } else {
                BattleSetPlacementCamera();
            }
        } else if (g_BattleActorsReady == 1 && g_BattleData.activeEncounter.setup.stageID != STAGE_ID_FINAL) {
            BattleUpdateReturnCamera();
        } else {
            g_BattleCameraReturning = 1;
            BattleApplyCameraVariant(g_BattleCameraVariant);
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

static void BattleExecuteCameraPositionScript(u8 variant, s16 attackEffectId, s16 scriptId) {
    BattleCameraMoveSlot* slot;
    BattleCameraInterpreterScratch* scratch;
    u8** sequences;
    s32 slotId;
    BattleCameraPosState* state;

    scratch = (BattleCameraInterpreterScratch*)getScratchAddr(8);
    sequences = g_BattleCameraFile.positionScripts;
    scratch->running = 1;
    scratch->sequence = sequences[(scriptId * NUM_CAMERA_VARIANTS) + variant];
    if (scriptId == CAM_SCRIPT_VICTORY) {
        sequences = g_BattleCameraFile.victoryPositionScripts;
        scratch->sequence = sequences[variant];
    }
    if (scriptId == CAM_SCRIPT_IDLE) {
        scratch->sequence = g_BattleIdleCameraScript;
    }
    if (scriptId == CAM_SCRIPT_OPENING) {
        scratch->sequence = g_BattleOpeningCameraScripts[g_BattleOpeningCamera];
    }

    if (g_BattleCameraPosStates[variant].cursor == 0xFF) {
        g_BattleCameraPosStates[variant].followFacing = 0;
        g_BattleCameraPosStates[variant].cursor = 0;
        g_BattleCameraPosStates[variant].wait = 0;
        g_BattleCameraPosStates[variant].linear = 0;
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
        case CAM_POS_SET_TOGGLE:
            CAMERA_SCRATCH(x) = NEXT_POS_BYTE;
            CAMERA_SCRATCH(y) = NEXT_POS_BYTE;
            g_BattleEffectToggles[CAMERA_SCRATCH(x)] = CAMERA_SCRATCH(y);
            BattleApplyToggleFlag();
            break;
        case CAM_POS_PLAY_SOUND:
            CAMERA_SCRATCH(x) = BattleCameraReadS16(scratch->sequence, variant);
            BattlePlaySoundAtActor(CAMERA_SCRATCH(x), -1, AKAO_PAN_CENTER);
            break;
        case CAM_POS_FLASH:
            BattlePlaySoundAtActor(SFX_10C, -1, AKAO_PAN_CENTER);
            g_BattlePrim = BattleAddScreenFlash(250, 250, 250);
            break;
        case CAM_POS_SET_CURRENT:
            g_BattleCameraPosStates[variant].x = g_BattleCameraPos.vx;
            g_BattleCameraPosStates[variant].y = g_BattleCameraPos.vy;
            g_BattleCameraPosStates[variant].z = g_BattleCameraPos.vz;
            break;
        case CAM_POS_SET_PLACEMENT:
            g_BattleCameraPosStates[variant].x = g_BattleData.activeEncounter.camera[g_BattleCameraPlacement].pos.x;
            g_BattleCameraPosStates[variant].y = g_BattleData.activeEncounter.camera[g_BattleCameraPlacement].pos.y;
            g_BattleCameraPosStates[variant].z = g_BattleData.activeEncounter.camera[g_BattleCameraPlacement].pos.z;
            break;
        case CAM_POS_SELECT_PLACEMENT:
            g_BattleCameraPlacement = NEXT_POS_BYTE;
            break;
        case CAM_POS_MOVE_TO_PLACEMENT:
            slot = &g_BattleCameraSlots[BattleCameraRegister(BattleCameraMoveTick)].move;
            slot->toX = g_BattleData.activeEncounter.camera[g_BattleCameraPlacement].pos.x;
            slot->toY = g_BattleData.activeEncounter.camera[g_BattleCameraPlacement].pos.y;
            slot->toZ = g_BattleData.activeEncounter.camera[g_BattleCameraPlacement].pos.z;
            slot->framesLeft = NEXT_POS_BYTE;
            slot->fromX = g_BattleCameraPosStates[variant].x;
            slot->fromY = g_BattleCameraPosStates[variant].y;
            slot->fromZ = g_BattleCameraPosStates[variant].z;
            slot->variant = variant;
            break;
        case CAM_POS_EASED:
            g_BattleCameraPosStates[variant].linear = 0;
            break;
        case CAM_POS_LINEAR:
            g_BattleCameraPosStates[variant].linear = 1;
            break;
        case CAM_POS_FOCUS_EFFECT_MODEL:
            if (NEXT_POS_BYTE != 0) {
                g_BattleCameraFocusSlot = EFFECT_MODEL_SLOT;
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
            g_BattleCameraSlots[slotId].orbit.heightStep = BattleCameraReadS16(scratch->sequence, variant);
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
        case CAM_POS_FOLLOW_FACING:
            g_BattleCameraPosStates[variant].followFacing = 1;
            break;
        case CAM_POS_IGNORE_FACING:
            g_BattleCameraPosStates[variant].followFacing = 0;
            break;
        case CAM_POS_FOCUS_ALL_TARGETS:
            g_BattleCameraFocusSlot = CAM_FOCUS_ALL_TARGETS;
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
                (((slotId = rsin(scratch->angle) * scratch->value) / 4096) << CAMERA_SCRATCH(argument));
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
            BattleCameraSetToBone(CAMERA_SCRATCH_S16(argument), CAMERA_SCRATCH_S16(bone), variant, 0);
            scratch->running = 0;
            break;
        case CAM_POS_SET_FOCUS:
            CAMERA_SCRATCH(bone) = g_BattleModels[g_BattleCameraFocusSlot].boneIndices[NEXT_POS_BYTE];
            CAMERA_SCRATCH(x) = BattleCameraReadS16(scratch->sequence, variant);
            CAMERA_SCRATCH(y) = BattleCameraReadS16(scratch->sequence, variant);
            CAMERA_SCRATCH(z) = BattleCameraReadS16(scratch->sequence, variant);
            BattleCameraSetToBone(g_BattleCameraFocusSlot, CAMERA_SCRATCH_S16(bone), variant, 1);
            scratch->running = 0;
            break;
        case CAM_POS_SET_ACTOR:
            CAMERA_SCRATCH(bone) = g_BattleModels[g_BattleActingSlot].boneIndices[NEXT_POS_BYTE];
            CAMERA_SCRATCH(x) = BattleCameraReadS16(scratch->sequence, variant);
            CAMERA_SCRATCH(y) = BattleCameraReadS16(scratch->sequence, variant);
            CAMERA_SCRATCH(z) = BattleCameraReadS16(scratch->sequence, variant);
            BattleCameraSetToBone(g_BattleActingSlot, CAMERA_SCRATCH_S16(bone), variant, 0);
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
            g_BattleCameraSlots[scratch->value].follow.focused = 0;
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
            g_BattleCameraSlots[scratch->value].follow.focused = 1;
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
            g_BattleCameraSlots[scratch->value].follow.focused = 0;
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
        case CAM_POS_MOVE_TO_VIEW:
            // `bone` holds the number of the view here
            CAMERA_SCRATCH(bone) = NEXT_POS_BYTE;
            CAMERA_SCRATCH(argument) = NEXT_POS_BYTE;
            CAMERA_SCRATCH(x) = g_BattleActorStates[g_BattleCameraFocusSlot].cameraViews[CAMERA_SCRATCH(bone)][0] +
                                g_BattleModels[g_BattleCameraFocusSlot].rootTrans.vx;
            CAMERA_SCRATCH(z) = g_BattleActorStates[g_BattleCameraFocusSlot].cameraViews[CAMERA_SCRATCH(bone)][2] +
                                g_BattleModels[g_BattleCameraFocusSlot].rootTrans.vz;
            if (CAMERA_SCRATCH(bone) == 0) {
                CAMERA_SCRATCH(y) = g_BattleActorStates[g_BattleCameraFocusSlot].cameraViews[CAMERA_SCRATCH(bone)][1];
            } else {
                CAMERA_SCRATCH(y) = g_BattleActorStates[g_BattleCameraFocusSlot].cameraViews[CAMERA_SCRATCH(bone)][1] +
                                    g_BattleModels[g_BattleCameraFocusSlot].rootTrans.vy;
            }
            slot = &g_BattleCameraSlots[BattleCameraRegister(BattleCameraMoveTick)].move;
            slot->toX = CAMERA_SCRATCH(x);
            slot->toY = CAMERA_SCRATCH(y);
            slot->toZ = CAMERA_SCRATCH(z);
            slot->framesLeft = CAMERA_SCRATCH(argument);
            slot->fromX = g_BattleCameraPosStates[variant].x;
            slot->fromY = g_BattleCameraPosStates[variant].y;
            slot->fromZ = g_BattleCameraPosStates[variant].z;
            slot->variant = variant;
            break;
        case CAM_POS_MOVE_TO_LISTED_TARGET:
            CAMERA_SCRATCH(listedUnit) = g_BattleTargetSlots[NEXT_POS_BYTE];
            CAMERA_SCRATCH(bone) = g_BattleModels[CAMERA_SCRATCH(listedUnit)].boneIndices[NEXT_POS_BYTE];
            BattleCameraMoveToBone(CAMERA_SCRATCH_S16(listedUnit), variant, scratch->sequence, 1);
            break;
        case CAM_POS_MOVE_TO_FOCUS:
#if !defined(RETAIL) && !defined(RETAIL_JP)
            if (g_BattleCameraFocusSlot == CAM_FOCUS_ALL_TARGETS) {
                // Not a unit, so it has no bone. The releases read one from behind the models, but do not use it.
                g_BattleCameraPosStates[variant].cursor++;
                CAMERA_SCRATCH(bone) = 0;
                BattleCameraMoveToBone(g_BattleCameraFocusSlot, variant, scratch->sequence, 1);
                break;
            }
#endif
            CAMERA_SCRATCH(bone) = g_BattleModels[g_BattleCameraFocusSlot].boneIndices[NEXT_POS_BYTE];
            BattleCameraMoveToBone(g_BattleCameraFocusSlot, variant, scratch->sequence, 1);
            break;
        case CAM_POS_MOVE_TO_ACTOR:
            CAMERA_SCRATCH(bone) = g_BattleModels[g_BattleActingSlot].boneIndices[NEXT_POS_BYTE];
            BattleCameraMoveToBone(g_BattleActingSlot, variant, scratch->sequence, 0);
            break;
        case CAM_POS_MOVE_TO_UNIT:
            CAMERA_SCRATCH(unit) = NEXT_POS_BYTE;
            CAMERA_SCRATCH(bone) = g_BattleModels[CAMERA_SCRATCH(unit)].boneIndices[NEXT_POS_BYTE];
            BattleCameraMoveToBone(CAMERA_SCRATCH_S16(unit), variant, scratch->sequence, 0);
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
    g_BattleCameraPosStates[variant].y += g_BattleCameraSlots[slot].orbit.heightStep;
    g_BattleCameraSlots[slot].orbit.radius += g_BattleCameraSlots[slot].orbit.radiusStep;
    g_BattleCameraSlots[slot].orbit.framesLeft--;
}

static void BattleCameraMoveToBone(s16 actor, u8 variant, u8* sequence, u8 focused) {
    BattleCameraMoveSlot* slot;

    CAMERA_SCRATCH(x) = BattleCameraReadS16(sequence, variant);
    CAMERA_SCRATCH(y) = BattleCameraReadS16(sequence, variant);
    CAMERA_SCRATCH(z) = BattleCameraReadS16(sequence, variant);
    CAMERA_SCRATCH(argument) = sequence[g_BattleCameraPosStates[variant].cursor++];
    BattleCameraAddBonePosition(actor, CAMERA_SCRATCH_S16(bone), variant, focused);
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

static void BattleCameraTargetMoveToBone(s16 actor, u8 variant, u8* sequence) {
    BattleCameraMoveSlot* slot;

    CAMERA_SCRATCH(x) = BattleCameraTargetReadS16(sequence, variant);
    CAMERA_SCRATCH(y) = BattleCameraTargetReadS16(sequence, variant);
    CAMERA_SCRATCH(z) = BattleCameraTargetReadS16(sequence, variant);
    CAMERA_SCRATCH(argument) = sequence[g_BattleCameraTargetStates[variant].cursor++];
    BattleCameraTargetAddBonePosition(actor, CAMERA_SCRATCH_S16(bone));
    slot = &g_BattleCameraSlots[BattleCameraRegister(BattleCameraTargetMoveTick)].move;
    slot->toX = CAMERA_SCRATCH(x);
    if (g_BattleCameraTargetOnGround != 0) {
        slot->toY = 0;
    } else {
        slot->toY = CAMERA_SCRATCH(y);
    }
    slot->toZ = CAMERA_SCRATCH(z);
    slot->framesLeft = CAMERA_SCRATCH(argument);
    slot->fromX = g_BattleCameraTargetStates[variant].x;
    slot->fromY = g_BattleCameraTargetStates[variant].y;
    slot->fromZ = g_BattleCameraTargetStates[variant].z;
    slot->variant = variant;
}

static void BattleExecuteCameraTargetScript(u8 variant, s16 attackEffectId, s16 scriptId) {
    BattleCameraMoveSlot* slot;
    BattleCameraInterpreterScratch* scratch;
    u8** sequences;
    BattleCameraTargetState* state;

    scratch = (BattleCameraInterpreterScratch*)getScratchAddr(8);
    sequences = g_BattleCameraFile.targetScripts;
    scratch->running = 1;
    scratch->sequence = sequences[scriptId * NUM_CAMERA_VARIANTS + variant];
    if (scriptId == CAM_SCRIPT_VICTORY) {
        sequences = g_BattleCameraFile.victoryTargetScripts;
        scratch->sequence = sequences[variant];
    }
    if (scriptId == CAM_SCRIPT_IDLE) {
        scratch->sequence = g_BattleIdleTargetScript;
    }
    if (scriptId == CAM_SCRIPT_OPENING) {
        scratch->sequence = g_BattleOpeningTargetScripts[g_BattleOpeningCamera];
    }
    if (g_BattleCameraTargetStates[variant].cursor == 0xFF) {
        g_BattleCameraTargetStates[variant].cursor = 0;
        g_BattleCameraTargetStates[variant].wait = 0;
        g_BattleCameraTargetStates[variant].linear = 0;
        g_BattleCameraTargetOnGround = 0;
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
        case CAM_TARGET_EASED:
            g_BattleCameraTargetStates[variant].linear = 0;
            break;
        case CAM_TARGET_LINEAR:
            g_BattleCameraTargetStates[variant].linear = 1;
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
        case CAM_TARGET_FOCUS_EFFECT_MODEL:
            if (NEXT_TARGET_BYTE != 0) {
                g_BattleCameraFocusSlot = EFFECT_MODEL_SLOT;
            }
            break;
        case CAM_TARGET_FOCUS_ALL_TARGETS:
            g_BattleCameraFocusSlot = CAM_FOCUS_ALL_TARGETS;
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
        case CAM_TARGET_SET_CURRENT:
            g_BattleCameraTargetStates[variant].x = g_BattleCameraTarget.vx;
            g_BattleCameraTargetStates[variant].y = g_BattleCameraTarget.vy;
            g_BattleCameraTargetStates[variant].z = g_BattleCameraTarget.vz;
            break;
        case CAM_TARGET_SELECT_PLACEMENT:
            g_BattleCameraPlacement = NEXT_TARGET_BYTE;
            break;
        case CAM_TARGET_SET_PLACEMENT:
            g_BattleCameraTargetStates[variant].x =
                g_BattleData.activeEncounter.camera[g_BattleCameraPlacement].target.x;
            g_BattleCameraTargetStates[variant].y =
                g_BattleData.activeEncounter.camera[g_BattleCameraPlacement].target.y;
            g_BattleCameraTargetStates[variant].z =
                g_BattleData.activeEncounter.camera[g_BattleCameraPlacement].target.z;
            break;
        case CAM_TARGET_MOVE_TO_PLACEMENT:
            slot = &g_BattleCameraSlots[BattleCameraRegister(BattleCameraTargetMoveTick)].move;
            slot->toX = g_BattleData.activeEncounter.camera[g_BattleCameraPlacement].target.x;
            slot->toY = g_BattleData.activeEncounter.camera[g_BattleCameraPlacement].target.y;
            slot->toZ = g_BattleData.activeEncounter.camera[g_BattleCameraPlacement].target.z;
            slot->framesLeft = NEXT_TARGET_BYTE;
            slot->fromX = g_BattleCameraTargetStates[variant].x;
            slot->fromY = g_BattleCameraTargetStates[variant].y;
            slot->fromZ = g_BattleCameraTargetStates[variant].z;
            slot->variant = variant;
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
        case CAM_TARGET_MOVE_TO_VIEW:
            // `bone` holds the number of the view here
            CAMERA_SCRATCH(bone) = NEXT_TARGET_BYTE;
            CAMERA_SCRATCH(argument) = NEXT_TARGET_BYTE;
            CAMERA_SCRATCH(x) = g_BattleActorStates[g_BattleCameraFocusSlot].cameraViews[CAMERA_SCRATCH(bone)][3] +
                                g_BattleModels[g_BattleCameraFocusSlot].rootTrans.vx;
            CAMERA_SCRATCH(z) = g_BattleActorStates[g_BattleCameraFocusSlot].cameraViews[CAMERA_SCRATCH(bone)][5] +
                                g_BattleModels[g_BattleCameraFocusSlot].rootTrans.vz;
            if (CAMERA_SCRATCH(bone) == 0) {
                CAMERA_SCRATCH(y) = g_BattleActorStates[g_BattleCameraFocusSlot].cameraViews[CAMERA_SCRATCH(bone)][4];
            } else {
                CAMERA_SCRATCH(y) = g_BattleActorStates[g_BattleCameraFocusSlot].cameraViews[CAMERA_SCRATCH(bone)][4] +
                                    g_BattleModels[g_BattleCameraFocusSlot].rootTrans.vy;
            }
            slot = &g_BattleCameraSlots[BattleCameraRegister(BattleCameraTargetMoveTick)].move;
            slot->toX = CAMERA_SCRATCH(x);
            slot->toY = CAMERA_SCRATCH(y);
            slot->toZ = CAMERA_SCRATCH(z);
            slot->framesLeft = CAMERA_SCRATCH(argument);
            slot->fromX = g_BattleCameraTargetStates[variant].x;
            slot->fromY = g_BattleCameraTargetStates[variant].y;
            slot->fromZ = g_BattleCameraTargetStates[variant].z;
            slot->variant = variant;
            break;
        case CAM_TARGET_MOVE_TO_LISTED_TARGET:
            g_BattleCameraTargetOnGround = 1;
            CAMERA_SCRATCH(listedUnit) = g_BattleTargetSlots[NEXT_TARGET_BYTE];
            CAMERA_SCRATCH(bone) = g_BattleModels[CAMERA_SCRATCH(listedUnit)].boneIndices[NEXT_TARGET_BYTE];
            BattleCameraTargetMoveToBone(CAMERA_SCRATCH_S16(listedUnit), variant, scratch->sequence);
            break;
        case CAM_TARGET_MOVE_TO_FOCUS:
#if !defined(RETAIL) && !defined(RETAIL_JP)
            if (g_BattleCameraFocusSlot == CAM_FOCUS_ALL_TARGETS) {
                g_BattleCameraTargetStates[variant].cursor++;
                CAMERA_SCRATCH(bone) = 0;
                // BUG: looks at unit 0, not at the middle of the targets
                BattleCameraTargetMoveToBone(0, variant, scratch->sequence);
                break;
            }
#endif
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
    CAMERA_SCRATCH(x) = g_BattleCameraSlots[g_BattleCameraCursor].follow.x;
    CAMERA_SCRATCH(y) = (s16)g_BattleCameraSlots[g_BattleCameraCursor].follow.y;
    CAMERA_SCRATCH(z) = g_BattleCameraSlots[g_BattleCameraCursor].follow.z;
    BattleCameraScaleOffset(CAMERA_SCRATCH(argument), g_BattleCameraSlots[g_BattleCameraCursor].follow.variant,
                            g_BattleCameraSlots[g_BattleCameraCursor].follow.focused);
    g_BattleCameraPosStates[CAMERA_SCRATCH(variant)].x = pos.vx + CAMERA_SCRATCH(x);
    g_BattleCameraPosStates[CAMERA_SCRATCH(variant)].y = pos.vy + CAMERA_SCRATCH(y);
    g_BattleCameraPosStates[CAMERA_SCRATCH(variant)].z = pos.vz + CAMERA_SCRATCH(z);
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
    // BUG: comes before the offset is loaded, so the cameraHeight of the unit is lost
    CAMERA_SCRATCH(y) = BattleCameraAdjustTargetHeight(CAMERA_SCRATCH(y), CAMERA_SCRATCH(argument));
    CAMERA_SCRATCH(x) = g_BattleCameraSlots[g_BattleCameraCursor].follow.x;
    CAMERA_SCRATCH(y) = (s16)g_BattleCameraSlots[g_BattleCameraCursor].follow.y;
    CAMERA_SCRATCH(z) = g_BattleCameraSlots[g_BattleCameraCursor].follow.z;
    g_BattleCameraTargetStates[CAMERA_SCRATCH(variant)].x = pos.vx + CAMERA_SCRATCH(x);
    g_BattleCameraTargetStates[CAMERA_SCRATCH(variant)].y = pos.vy + CAMERA_SCRATCH(y);
    g_BattleCameraTargetStates[CAMERA_SCRATCH(variant)].z = pos.vz + CAMERA_SCRATCH(z);
    g_BattleCameraSlots[g_BattleCameraCursor].follow.framesLeft--;
}

static void BattleCameraSetToBone(s16 actor, s16 bone, s16 variant, u8 focused) {
    SVECTOR pos;

    if (actor == CAM_FOCUS_ALL_TARGETS) {
        BattleEntityGetCenter(g_BattleCurrentTargetMask, &pos);
    } else {
        BattleGetPartPosition(actor, bone, &pos);
        BattleCameraScaleOffset(actor, variant, focused);
    }
    g_BattleCameraPosStates[variant].x = pos.vx + CAMERA_SCRATCH_U16(x);
    g_BattleCameraPosStates[variant].y = pos.vy + CAMERA_SCRATCH_U16(y);
    g_BattleCameraPosStates[variant].z = pos.vz + CAMERA_SCRATCH_U16(z);
}

static void BattleCameraTargetSetToBone(s16 actor, s16 bone, s16 variant) {
    SVECTOR pos;

    if (actor == CAM_FOCUS_ALL_TARGETS) {
        BattleEntityGetCenter(g_BattleCurrentTargetMask, &pos);
    } else {
        BattleGetPartPosition(actor, bone, &pos);
        CAMERA_SCRATCH(y) = BattleCameraAdjustTargetHeight(CAMERA_SCRATCH(y), actor);
    }
    g_BattleCameraTargetStates[variant].x = pos.vx + CAMERA_SCRATCH_U16(x);
    g_BattleCameraTargetStates[variant].y = pos.vy + CAMERA_SCRATCH_U16(y);
    g_BattleCameraTargetStates[variant].z = pos.vz + CAMERA_SCRATCH_U16(z);
}

static void BattleCameraAddBonePosition(s16 actor, s16 bone, u8 variant, u8 focused) {
    SVECTOR pos;

    if (actor == CAM_FOCUS_ALL_TARGETS) {
        BattleEntityGetCenter(g_BattleCurrentTargetMask, &pos);
    } else {
        BattleGetPartPosition(actor, bone, &pos);
        BattleCameraScaleOffset(actor, variant, focused);
    }
    CAMERA_SCRATCH(x) += pos.vx;
    CAMERA_SCRATCH(y) += pos.vy;
    CAMERA_SCRATCH(z) += pos.vz;
}

static void BattleCameraTargetAddBonePosition(s16 actor, s16 bone) {
    SVECTOR pos;

    if (actor == CAM_FOCUS_ALL_TARGETS) {
        BattleEntityGetCenter(g_BattleCurrentTargetMask, &pos);
    } else {
        BattleGetPartPosition(actor, bone, &pos);
        CAMERA_SCRATCH(y) = BattleCameraAdjustTargetHeight(CAMERA_SCRATCH(y), actor);
    }
    CAMERA_SCRATCH(x) += pos.vx;
    CAMERA_SCRATCH(y) += pos.vy;
    CAMERA_SCRATCH(z) += pos.vz;
}

static s32 BattleCameraAdjustTargetHeight(s32 y, u8 actor) {
    if (g_BattleModels[actor].animId == 1 && g_BattleActorStates[actor].cameraHeight > 0) {
        return y;
    }
    return y + g_BattleActorStates[actor].cameraHeight;
}

static s16 BattleAbsDiff(s16 a, s16 b) {
    s32 delta = a - b;

    return SquareRoot0(delta * delta);
}

static s32 BattleApplySign(s32 sign, s32 value) { return sign < 0 ? -value : value; }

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
    if (g_BattleCameraPosStates[slot->variant].linear == 0) {
        slot->elapsed = 0;
        slot->duration = slot->framesLeft;
        return;
    }
    slot->stepX =
        ((BattleApplySign(slot->toX - slot->fromX, BattleAbsDiff(slot->toX, slot->fromX)) + 1) * 16) / slot->framesLeft;
    slot->stepY =
        ((BattleApplySign(slot->toY - slot->fromY, BattleAbsDiff(slot->toY, slot->fromY)) + 1) * 16) / slot->framesLeft;
    slot->stepZ =
        ((BattleApplySign(slot->toZ - slot->fromZ, BattleAbsDiff(slot->toZ, slot->fromZ)) + 1) * 16) / slot->framesLeft;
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
    if (g_BattleCameraPosStates[slot->variant].linear == 0) {
        g_BattleCameraPosStates[slot->variant].x =
            BattleEaseCosine(slot->fromX, slot->toX, slot->duration, slot->elapsed);
        g_BattleCameraPosStates[slot->variant].y =
            BattleEaseCosine(slot->fromY, slot->toY, slot->duration, slot->elapsed);
        g_BattleCameraPosStates[slot->variant].z =
            BattleEaseCosine(slot->fromZ, slot->toZ, slot->duration, slot->elapsed);
        slot->elapsed++;
    } else {
        // BUG: the fraction of a step is lost in every frame. The last frame jumps to the end point.
        CAMERA_SCRATCH(x) = g_BattleCameraPosStates[slot->variant].x * 16;
        CAMERA_SCRATCH(y) = g_BattleCameraPosStates[slot->variant].y * 16;
        CAMERA_SCRATCH(z) = g_BattleCameraPosStates[slot->variant].z * 16;
        g_BattleCameraPosStates[slot->variant].x = (slot->stepX + CAMERA_SCRATCH(x)) >> 4;
        g_BattleCameraPosStates[slot->variant].y = (slot->stepY + CAMERA_SCRATCH(y)) >> 4;
        g_BattleCameraPosStates[slot->variant].z = (slot->stepZ + CAMERA_SCRATCH(z)) >> 4;
    }
    slot->framesLeft--;
}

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
    if (g_BattleCameraTargetStates[slot->variant].linear == 0) {
        slot->elapsed = 0;
        slot->duration = slot->framesLeft;
        return;
    }
    slot->stepX =
        ((BattleApplySign(slot->toX - slot->fromX, BattleAbsDiff(slot->toX, slot->fromX)) + 1) * 16) / slot->framesLeft;
    slot->stepY =
        ((BattleApplySign(slot->toY - slot->fromY, BattleAbsDiff(slot->toY, slot->fromY)) + 1) * 16) / slot->framesLeft;
    slot->stepZ =
        ((BattleApplySign(slot->toZ - slot->fromZ, BattleAbsDiff(slot->toZ, slot->fromZ)) + 1) * 16) / slot->framesLeft;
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
    if (g_BattleCameraTargetStates[slot->variant].linear == 0) {
        g_BattleCameraTargetStates[slot->variant].x =
            BattleEaseCosine(slot->fromX, slot->toX, slot->duration, slot->elapsed);
        g_BattleCameraTargetStates[slot->variant].y =
            BattleEaseCosine(slot->fromY, slot->toY, slot->duration, slot->elapsed);
        g_BattleCameraTargetStates[slot->variant].z =
            BattleEaseCosine(slot->fromZ, slot->toZ, slot->duration, slot->elapsed);
    } else {
        // BUG: as in BattleCameraMoveStep
        CAMERA_SCRATCH(x) = g_BattleCameraTargetStates[slot->variant].x * 16;
        CAMERA_SCRATCH(y) = g_BattleCameraTargetStates[slot->variant].y * 16;
        CAMERA_SCRATCH(z) = g_BattleCameraTargetStates[slot->variant].z * 16;
        g_BattleCameraTargetStates[slot->variant].x = (slot->stepX + CAMERA_SCRATCH(x)) >> 4;
        g_BattleCameraTargetStates[slot->variant].y = (slot->stepY + CAMERA_SCRATCH(y)) >> 4;
        g_BattleCameraTargetStates[slot->variant].z = (slot->stepZ + CAMERA_SCRATCH(z)) >> 4;
    }
    slot->elapsed++;
    slot->framesLeft--;
}

static void BattleCameraScaleOffset(s16 actor, u8 variant, u8 focused) {
    s32 radius;
    s32 angle;
    u32 scale;

    scale = g_BattleActorStates[actor].cameraScale[0];
    if (g_BattleModels[actor].scale < FP12_ONE) {
        scale >>= 1;
        if ((s32)scale < 0x100) {
            scale = 0x100;
        }
    }
    CAMERA_SCRATCH(x) = (s32)(scale * CAMERA_SCRATCH(x)) >> 8;
    scale = g_BattleActorStates[actor].cameraScale[1];
    if (g_BattleModels[actor].scale < FP12_ONE) {
        scale >>= 1;
        if ((s32)scale < 0x100) {
            scale = 0x100;
        }
    }
    CAMERA_SCRATCH(y) = (s32)(scale * CAMERA_SCRATCH(y)) >> 8;
    scale = g_BattleActorStates[actor].cameraScale[2];
    if (g_BattleModels[actor].scale < FP12_ONE) {
        scale >>= 1;
        if ((s32)scale < 0x100) {
            scale = 0x100;
        }
    }
    CAMERA_SCRATCH(z) = (s32)(scale * CAMERA_SCRATCH(z)) >> 8;
    if (g_BattleCameraPosStates[variant].followFacing != 0) {
        radius = SquareRoot0(CAMERA_SCRATCH(x) * CAMERA_SCRATCH(x) + CAMERA_SCRATCH(z) * CAMERA_SCRATCH(z));
        if (focused) {
            angle = ratan2(CAMERA_SCRATCH(x), CAMERA_SCRATCH(z)) + g_BattleActorStates[actor].attackedAngle;
        } else {
            angle = ratan2(CAMERA_SCRATCH(x), CAMERA_SCRATCH(z)) + g_BattleModels[actor].rootRot.vy;
        }
        CAMERA_SCRATCH(x) = (rsin(angle) * radius) >> 12;
        CAMERA_SCRATCH(z) = (rcos(angle) * radius) >> 12;
    }
}

// Goes half of the way that is left to the placement of the formation.
static void BattleCameraReturnToDefault(void) {
    s32 dx;
    s32 dy;
    s32 dz;
    s32 targetDx;
    s32 targetDy;
    s32 targetDz;

    g_BattleCameraPosStates[CAMERA_VARIANT_RETURN].x = g_BattleCameraPos.vx;
    g_BattleCameraPosStates[CAMERA_VARIANT_RETURN].y = g_BattleCameraPos.vy;
    g_BattleCameraPosStates[CAMERA_VARIANT_RETURN].z = g_BattleCameraPos.vz;
    g_BattleCameraTargetStates[CAMERA_VARIANT_RETURN].x = g_BattleCameraTarget.vx;
    g_BattleCameraTargetStates[CAMERA_VARIANT_RETURN].y = g_BattleCameraTarget.vy;
    g_BattleCameraTargetStates[CAMERA_VARIANT_RETURN].z = g_BattleCameraTarget.vz;
    if (g_BattleCameraReturning != 0) {
        dx = (g_BattleData.activeEncounter.camera[g_BattleCameraPlacement].pos.x - g_BattleCameraPos.vx) / 2;
        g_BattleCameraPosStates[CAMERA_VARIANT_RETURN].x = g_BattleCameraPos.vx + dx;
        dy = (g_BattleData.activeEncounter.camera[g_BattleCameraPlacement].pos.y - g_BattleCameraPos.vy) / 2;
        g_BattleCameraPosStates[CAMERA_VARIANT_RETURN].y = g_BattleCameraPos.vy + dy;
        dz = (g_BattleData.activeEncounter.camera[g_BattleCameraPlacement].pos.z - g_BattleCameraPos.vz) / 2;
        g_BattleCameraPosStates[CAMERA_VARIANT_RETURN].z = g_BattleCameraPos.vz + dz;
        targetDx =
            (g_BattleData.activeEncounter.camera[g_BattleCameraPlacement].target.x - g_BattleCameraTarget.vx) / 2;
        g_BattleCameraTargetStates[CAMERA_VARIANT_RETURN].x = g_BattleCameraTarget.vx + targetDx;
        targetDy =
            (g_BattleData.activeEncounter.camera[g_BattleCameraPlacement].target.y - g_BattleCameraTarget.vy) / 2;
        g_BattleCameraTargetStates[CAMERA_VARIANT_RETURN].y = g_BattleCameraTarget.vy + targetDy;
        targetDz =
            (g_BattleData.activeEncounter.camera[g_BattleCameraPlacement].target.z - g_BattleCameraTarget.vz) / 2;
        g_BattleCameraTargetStates[CAMERA_VARIANT_RETURN].z = g_BattleCameraTarget.vz + targetDz;
        if (dx == 0 && dy == 0 && dz == 0 && targetDx == 0 && targetDy == 0 && targetDz == 0) {
            g_BattleCameraReturning = 0;
        }
    }
}

// Moves from one value to another, starting and stopping smoothly.
static s32 BattleEaseCosine(s32 from, s32 to, s32 duration, s32 elapsed) {
    s32 delta = to - from;

    return from + (rcos((s16)(elapsed * 0x800 / duration + 0x800)) + 0x1000) * delta / 0x2000;
}
