//! PSYQ=3.3 CC1=2.6.3 COMM=true
// The camera scripts of the retail release. A move to the focus always follows one unit.
#include "battle/battle_private.h"
#include <libetc.h>

#define CAMERA_SCRATCH(field) (*(s32*)CAMERA_SCRATCH_PTR(field))
#define CAMERA_SCRATCH_S16(field) (*(s16*)CAMERA_SCRATCH_PTR(field))
#define CAMERA_SCRATCH_U16(field) (*(u16*)CAMERA_SCRATCH_PTR(field))
#define NEXT_POS_BYTE (scratch->sequence[g_BattleCameraPosStates[variant].cursor++])
#define NEXT_TARGET_BYTE (scratch->sequence[g_BattleCameraTargetStates[variant].cursor++])

void BattleApplyCameraVariant(s16 variant);
void BattleExecuteCameraPositionScript(u8 variant, s16 unused, s16 scriptId);
void BattleCameraOrbitTick(void);
void BattleCameraMoveToBone(s16 actor, u8 variant, u8* sequence, u8 focused);
void BattleExecuteCameraTargetScript(u8 variant, s16 unused, s16 scriptId);
s16 BattleCameraReadS16(u8* sequence, u8 variant);
s16 BattleCameraTargetReadS16(u8* sequence, u8 variant);
void BattleCameraFollowTick(void);
void BattleCameraTargetFollowTick(void);
void BattleCameraSetToBone(s16 actor, s16 bone, s16 variant, u8 focused);
void BattleCameraTargetSetToBone(s16 actor, s16 bone, s16 variant);
void BattleCameraAddBonePosition(s16 actor, s16 bone, u8 variant, u8 focused);
void BattleCameraTargetAddBonePosition(s16 actor, s16 bone);
s32 BattleCameraAdjustTargetHeight(s32 y, u8 actor);
void BattleCameraMoveTick(void);
void BattleCameraMoveStart(s16 slotIndex);
void BattleCameraMoveStep(s16 slotIndex);
void BattleCameraTargetMoveTick(void);
void BattleCameraTargetMoveStart(s16 slotIndex);
void BattleCameraTargetMoveStep(s16 slotIndex);
void BattleCameraScaleOffset(s16 actor, u8 variant, u8 focused);
void BattleCameraReturnToDefault(void);
s32 BattleEaseCosine(s32 from, s32 to, s32 duration, s32 elapsed);

#ifdef RETAIL_JP
#define FOCUS_ALL_TARGETS 0xFF
#else
#define FOCUS_ALL_TARGETS CAM_FOCUS_ALL_TARGETS
#endif

void BattleUpdateReturnCamera(void) {
    BattleCameraReturnToDefault();
    BattleApplyCameraVariant(3);
}

void CopyCameraStartEndFromBattleSetup(void) {
    g_BattleCameraPos.vx = g_BattleData.activeEncounter.camera[g_BattleCameraPlacement].start.x;
    g_BattleCameraPos.vy = g_BattleData.activeEncounter.camera[g_BattleCameraPlacement].start.y;
    g_BattleCameraPos.vz = g_BattleData.activeEncounter.camera[g_BattleCameraPlacement].start.z;
    g_BattleCameraTarget.vx = g_BattleData.activeEncounter.camera[g_BattleCameraPlacement].direction.x;
    g_BattleCameraTarget.vy = g_BattleData.activeEncounter.camera[g_BattleCameraPlacement].direction.y;
    g_BattleCameraTarget.vz = g_BattleData.activeEncounter.camera[g_BattleCameraPlacement].direction.z;
}

// The three variants of every script run side by side; one of them is shown.
void BattleRunCameraScripts(s16 scriptId, s16 attackEffectId) {
    s32 i;

    if (g_BattleCameraHeld == 0) {
        for (i = 0; i < 3; i++) {
            BattleExecuteCameraTargetScript(i, attackEffectId, scriptId);
            BattleExecuteCameraPositionScript(i, attackEffectId, scriptId);
        }
        BattleCameraUpdate();
    }
}

void BattleSelectCamera(s16 scriptId) {
    if (g_BattleData.activeEncounter.setup.stageID == STAGE_ID_FINAL) {
        Savemap.config &= (u16)~CONFIG_CAMERA_MASK;
    }
    if (g_BattleVictoryHandled == BATTLE_END_HANDLED) {
        if ((Savemap.config & CONFIG_CAMERA_MASK) == CONFIG_CAMERA_FIXED) {
            CopyCameraStartEndFromBattleSetup();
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
                CopyCameraStartEndFromBattleSetup();
            } else {
                BattleUpdateReturnCamera();
            }
        } else if ((Savemap.config & CONFIG_CAMERA_MASK) == CONFIG_CAMERA_FIXED) {
#ifdef RETAIL_JP
            if (scriptId == 59 || scriptId == 60 || scriptId == 69 || scriptId == 89 || scriptId == 109 ||
                scriptId == 119) {
#else
            if (scriptId == 59 || scriptId == 60 || scriptId == 69 || scriptId == 89 || scriptId == 109 ||
                scriptId == 119 || scriptId == 203) {
#endif
                if (g_BattleActorsReady == 1) {
                    BattleUpdateReturnCamera();
                } else {
                    g_BattleCameraReturning = 1;
                    BattleApplyCameraVariant(g_BattleCameraVariant);
                }
            } else {
                CopyCameraStartEndFromBattleSetup();
            }
        } else if (g_BattleActorsReady == 1 && g_BattleData.activeEncounter.setup.stageID != STAGE_ID_FINAL) {
            BattleUpdateReturnCamera();
        } else {
            g_BattleCameraReturning = 1;
            BattleApplyCameraVariant(g_BattleCameraVariant);
        }
    }
}

void BattleApplyCameraVariant(s16 variant) {
    g_BattleCameraPos.vx = g_BattleCameraPosStates[variant].x;
    g_BattleCameraPos.vy = g_BattleCameraPosStates[variant].y;
    g_BattleCameraPos.vz = g_BattleCameraPosStates[variant].z;
    g_BattleCameraTarget.vx = g_BattleCameraTargetStates[variant].x;
    g_BattleCameraTarget.vy = g_BattleCameraTargetStates[variant].y;
    g_BattleCameraTarget.vz = g_BattleCameraTargetStates[variant].z;
}

void BattleExecuteCameraPositionScript(u8 variant, s16 unused, s16 scriptId) {
    BattleCameraMoveSlot* slot;
    BattleCameraInterpreterScratch* scratch;
    u8** sequences;
    s32 slotId;
    BattleCameraPosState* state;

    scratch = (BattleCameraInterpreterScratch*)getScratchAddr(8);
    sequences = g_BattleCameraFile.positionScripts;
    scratch->running = 1;
    scratch->sequence = sequences[(scriptId * 3) + variant];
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
        case CAM_POS_SET_FLAG:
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
            g_BattleCameraPosStates[variant].x = g_BattleData.activeEncounter.camera[g_BattleCameraPlacement].start.x;
            g_BattleCameraPosStates[variant].y = g_BattleData.activeEncounter.camera[g_BattleCameraPlacement].start.y;
            g_BattleCameraPosStates[variant].z = g_BattleData.activeEncounter.camera[g_BattleCameraPlacement].start.z;
            break;
        case CAM_POS_SELECT_PLACEMENT:
            g_BattleCameraPlacement = NEXT_POS_BYTE;
            break;
        case CAM_POS_MOVE_TO_PLACEMENT:
            slot = &g_BattleCameraSlots[BattleCameraRegister(BattleCameraMoveTick)].move;
            slot->toX = g_BattleData.activeEncounter.camera[g_BattleCameraPlacement].start.x;
            slot->toY = g_BattleData.activeEncounter.camera[g_BattleCameraPlacement].start.y;
            slot->toZ = g_BattleData.activeEncounter.camera[g_BattleCameraPlacement].start.z;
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
            g_BattleCameraFocusSlot = FOCUS_ALL_TARGETS;
            break;
        case CAM_POS_BEHIND_FOCUS:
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
        case CAM_POS_BEHIND_ACTOR:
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
            g_BattleCameraSlots[scratch->value].follow.isTarget = 0;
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
            g_BattleCameraSlots[scratch->value].follow.isTarget = 1;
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
            g_BattleCameraSlots[scratch->value].follow.isTarget = 0;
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

void BattleCameraOrbitTick(void) {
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

void BattleCameraMoveToBone(s16 actor, u8 variant, u8* sequence, u8 focused) {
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

void BattleCameraTargetMoveToBone(s16 actor, u8 variant, u8* sequence) {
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

void BattleExecuteCameraTargetScript(u8 variant, s16 unused, s16 scriptId) {
    BattleCameraMoveSlot* slot;
    BattleCameraInterpreterScratch* scratch;
    u8** sequences;
    BattleCameraTargetState* state;

    scratch = (BattleCameraInterpreterScratch*)getScratchAddr(8);
    sequences = g_BattleCameraFile.targetScripts;
    scratch->running = 1;
    scratch->sequence = sequences[scriptId * 3 + variant];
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
            g_BattleCameraFocusSlot = FOCUS_ALL_TARGETS;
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
                g_BattleData.activeEncounter.camera[g_BattleCameraPlacement].direction.x;
            g_BattleCameraTargetStates[variant].y =
                g_BattleData.activeEncounter.camera[g_BattleCameraPlacement].direction.y;
            g_BattleCameraTargetStates[variant].z =
                g_BattleData.activeEncounter.camera[g_BattleCameraPlacement].direction.z;
            break;
        case CAM_TARGET_MOVE_TO_PLACEMENT:
            slot = &g_BattleCameraSlots[BattleCameraRegister(BattleCameraTargetMoveTick)].move;
            slot->toX = g_BattleData.activeEncounter.camera[g_BattleCameraPlacement].direction.x;
            slot->toY = g_BattleData.activeEncounter.camera[g_BattleCameraPlacement].direction.y;
            slot->toZ = g_BattleData.activeEncounter.camera[g_BattleCameraPlacement].direction.z;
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

// The next operand of a script
s16 BattleCameraReadS16(u8* sequence, u8 variant) {
    u32 low = sequence[g_BattleCameraPosStates[variant].cursor++];
    u8 high = sequence[g_BattleCameraPosStates[variant].cursor++];

    return (high << 8) + low;
}

s16 BattleCameraTargetReadS16(u8* sequence, u8 variant) {
    u32 low = sequence[g_BattleCameraTargetStates[variant].cursor++];
    u8 high = sequence[g_BattleCameraTargetStates[variant].cursor++];

    return (high << 8) + low;
}

void BattleCameraFollowTick(void) {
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
                            g_BattleCameraSlots[g_BattleCameraCursor].follow.isTarget);
    g_BattleCameraPosStates[CAMERA_SCRATCH(variant)].x = pos.vx + CAMERA_SCRATCH(x);
    g_BattleCameraPosStates[CAMERA_SCRATCH(variant)].y = pos.vy + CAMERA_SCRATCH(y);
    g_BattleCameraPosStates[CAMERA_SCRATCH(variant)].z = pos.vz + CAMERA_SCRATCH(z);
    g_BattleCameraSlots[g_BattleCameraCursor].follow.framesLeft--;
}

void BattleCameraTargetFollowTick(void) {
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
    CAMERA_SCRATCH(y) = BattleCameraAdjustTargetHeight(CAMERA_SCRATCH(y), (u8)CAMERA_SCRATCH(argument));
    CAMERA_SCRATCH(x) = g_BattleCameraSlots[g_BattleCameraCursor].follow.x;
    CAMERA_SCRATCH(y) = (s16)g_BattleCameraSlots[g_BattleCameraCursor].follow.y;
    CAMERA_SCRATCH(z) = g_BattleCameraSlots[g_BattleCameraCursor].follow.z;
    g_BattleCameraTargetStates[CAMERA_SCRATCH(variant)].x = pos.vx + CAMERA_SCRATCH(x);
    g_BattleCameraTargetStates[CAMERA_SCRATCH(variant)].y = pos.vy + CAMERA_SCRATCH(y);
    g_BattleCameraTargetStates[CAMERA_SCRATCH(variant)].z = pos.vz + CAMERA_SCRATCH(z);
    g_BattleCameraSlots[g_BattleCameraCursor].follow.framesLeft--;
}

void BattleCameraSetToBone(s16 actor, s16 bone, s16 variant, u8 focused) {
    SVECTOR pos;

    if (actor == FOCUS_ALL_TARGETS) {
        BattleEntityGetCenter(g_BattleCurrentTargetMask, &pos);
    } else {
        BattleGetPartPosition(actor, bone, &pos);
        BattleCameraScaleOffset(actor, variant, focused);
    }
    g_BattleCameraPosStates[variant].x = pos.vx + CAMERA_SCRATCH_U16(x);
    g_BattleCameraPosStates[variant].y = pos.vy + CAMERA_SCRATCH_U16(y);
    g_BattleCameraPosStates[variant].z = pos.vz + CAMERA_SCRATCH_U16(z);
}

void BattleCameraTargetSetToBone(s16 actor, s16 bone, s16 variant) {
    SVECTOR pos;

    if (actor == FOCUS_ALL_TARGETS) {
        BattleEntityGetCenter(g_BattleCurrentTargetMask, &pos);
    } else {
        BattleGetPartPosition(actor, bone, &pos);
        CAMERA_SCRATCH(y) = BattleCameraAdjustTargetHeight(CAMERA_SCRATCH(y), (u8)actor);
    }
    g_BattleCameraTargetStates[variant].x = pos.vx + CAMERA_SCRATCH_U16(x);
    g_BattleCameraTargetStates[variant].y = pos.vy + CAMERA_SCRATCH_U16(y);
    g_BattleCameraTargetStates[variant].z = pos.vz + CAMERA_SCRATCH_U16(z);
}

void BattleCameraAddBonePosition(s16 actor, s16 bone, u8 variant, u8 focused) {
    SVECTOR pos;

    if (actor == FOCUS_ALL_TARGETS) {
        BattleEntityGetCenter(g_BattleCurrentTargetMask, &pos);
    } else {
        BattleGetPartPosition(actor, bone, &pos);
        BattleCameraScaleOffset(actor, variant, focused);
    }
    CAMERA_SCRATCH(x) += pos.vx;
    CAMERA_SCRATCH(y) += pos.vy;
    CAMERA_SCRATCH(z) += pos.vz;
}

void BattleCameraTargetAddBonePosition(s16 actor, s16 bone) {
    SVECTOR pos;

    if (actor == FOCUS_ALL_TARGETS) {
        BattleEntityGetCenter(g_BattleCurrentTargetMask, &pos);
    } else {
        BattleGetPartPosition(actor, bone, &pos);
        CAMERA_SCRATCH(y) = BattleCameraAdjustTargetHeight(CAMERA_SCRATCH(y), (u8)actor);
    }
    CAMERA_SCRATCH(x) += pos.vx;
    CAMERA_SCRATCH(y) += pos.vy;
    CAMERA_SCRATCH(z) += pos.vz;
}

s32 BattleCameraAdjustTargetHeight(s32 y, u8 actor) {
    if (g_BattleModels[actor].animId == 1 && g_BattleActorStates[actor].cameraHeight > 0) {
        return y;
    }
    return y + g_BattleActorStates[actor].cameraHeight;
}

s16 BattleAbsDiff(s16 a, s16 b) {
    s32 delta = a - b;

    return SquareRoot0(delta * delta);
}

s32 BattleApplySign(s32 sign, s32 value) { return sign < 0 ? -value : value; }

void BattleCameraMoveTick(void) {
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

void BattleCameraMoveStart(s16 slotIndex) {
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

void BattleCameraMoveStep(s16 slotIndex) {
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
        CAMERA_SCRATCH(x) = g_BattleCameraPosStates[slot->variant].x * 16;
        CAMERA_SCRATCH(y) = g_BattleCameraPosStates[slot->variant].y * 16;
        CAMERA_SCRATCH(z) = g_BattleCameraPosStates[slot->variant].z * 16;
        g_BattleCameraPosStates[slot->variant].x = (slot->stepX + CAMERA_SCRATCH(x)) >> 4;
        g_BattleCameraPosStates[slot->variant].y = (slot->stepY + CAMERA_SCRATCH(y)) >> 4;
        g_BattleCameraPosStates[slot->variant].z = (slot->stepZ + CAMERA_SCRATCH(z)) >> 4;
    }
    slot->framesLeft--;
}

void BattleCameraTargetMoveTick(void) {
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

void BattleCameraTargetMoveStart(s16 slotIndex) {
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

void BattleCameraTargetMoveStep(s16 slotIndex) {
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

void BattleCameraScaleOffset(s16 actor, u8 variant, u8 focused) {
    s32 radius;
    s32 angle;
    u32 scale;

    scale = g_BattleActorStates[actor].cameraScale[0];
    if (g_BattleModels[actor].scale < 0x1000) {
        scale >>= 1;
        if ((s32)scale < 0x100) {
            scale = 0x100;
        }
    }
    CAMERA_SCRATCH(x) = (s32)(scale * CAMERA_SCRATCH(x)) >> 8;
    scale = g_BattleActorStates[actor].cameraScale[1];
    if (g_BattleModels[actor].scale < 0x1000) {
        scale >>= 1;
        if ((s32)scale < 0x100) {
            scale = 0x100;
        }
    }
    CAMERA_SCRATCH(y) = (s32)(scale * CAMERA_SCRATCH(y)) >> 8;
    scale = g_BattleActorStates[actor].cameraScale[2];
    if (g_BattleModels[actor].scale < 0x1000) {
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

void BattleCameraReturnToDefault(void) {
    s32 dx;
    s32 dy;
    s32 dz;
    s32 targetDx;
    s32 targetDy;
    s32 targetDz;

    g_BattleCameraPosStates[3].x = g_BattleCameraPos.vx;
    g_BattleCameraPosStates[3].y = g_BattleCameraPos.vy;
    g_BattleCameraPosStates[3].z = g_BattleCameraPos.vz;
    g_BattleCameraTargetStates[3].x = g_BattleCameraTarget.vx;
    g_BattleCameraTargetStates[3].y = g_BattleCameraTarget.vy;
    g_BattleCameraTargetStates[3].z = g_BattleCameraTarget.vz;
    if (g_BattleCameraReturning != 0) {
        dx = (g_BattleData.activeEncounter.camera[g_BattleCameraPlacement].start.x - g_BattleCameraPos.vx) / 2;
        g_BattleCameraPosStates[3].x = g_BattleCameraPos.vx + dx;
        dy = (g_BattleData.activeEncounter.camera[g_BattleCameraPlacement].start.y - g_BattleCameraPos.vy) / 2;
        g_BattleCameraPosStates[3].y = g_BattleCameraPos.vy + dy;
        dz = (g_BattleData.activeEncounter.camera[g_BattleCameraPlacement].start.z - g_BattleCameraPos.vz) / 2;
        g_BattleCameraPosStates[3].z = g_BattleCameraPos.vz + dz;
        targetDx =
            (g_BattleData.activeEncounter.camera[g_BattleCameraPlacement].direction.x - g_BattleCameraTarget.vx) / 2;
        g_BattleCameraTargetStates[3].x = g_BattleCameraTarget.vx + targetDx;
        targetDy =
            (g_BattleData.activeEncounter.camera[g_BattleCameraPlacement].direction.y - g_BattleCameraTarget.vy) / 2;
        g_BattleCameraTargetStates[3].y = g_BattleCameraTarget.vy + targetDy;
        targetDz =
            (g_BattleData.activeEncounter.camera[g_BattleCameraPlacement].direction.z - g_BattleCameraTarget.vz) / 2;
        g_BattleCameraTargetStates[3].z = g_BattleCameraTarget.vz + targetDz;
        if (dx == 0 && dy == 0 && dz == 0 && targetDx == 0 && targetDy == 0 && targetDz == 0) {
            g_BattleCameraReturning = 0;
        }
    }
}

// Moves from one value to another, starting and stopping smoothly.
s32 BattleEaseCosine(s32 from, s32 to, s32 duration, s32 elapsed) {
    s32 delta = to - from;

    return from + (rcos((s16)(elapsed * 0x800 / duration + 0x800)) + 0x1000) * delta / 0x2000;
}
