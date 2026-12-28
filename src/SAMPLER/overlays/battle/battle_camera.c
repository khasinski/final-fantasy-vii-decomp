//! PSYQ=3.3 CC1=2.6.3 COMM=true
#include "battle/battle_menu.h"
#include "battle_camera_script.h"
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

#include "camera_actions.inc"
#include "camera_variants.inc"
#include "camera_opening.inc"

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
