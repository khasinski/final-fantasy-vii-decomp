//! PSYQ=3.3 CC1=2.6.3 COMM=true
// The retail unit animation scripts: the demo's interpreter and three more opcodes.
#include "battle/battle_private.h"
#include <libetc.h>
#include "magic/magic_files.h"

// Longs kept in the scratchpad
#define SCRATCH(n) (*(s32*)getScratchAddr(n))
#define MUL_FP12(a, b) (((a) * (b)) >> 12)

// Opcodes of the unit animation scripts; anything below them is an animation to play
enum UnitAnimOp {
    ANIM_OP_HIDE_ENEMY_MARKER = 0x8E,
    ANIM_OP_SHOW_ENEMY_MARKER = 0x8F,
    ANIM_OP_SET_CLUT_COLOR = 0x90,
    ANIM_OP_FADE_TO_GREY = 0x91,
    ANIM_OP_HOLD_CAMERA = 0x92,
    ANIM_OP_FADE_TO_WHITE = 0x93,
    ANIM_OP_TURN = 0x94,
    ANIM_OP_FACE_FRONT_PARTY = 0x95,
    ANIM_OP_GUN_FIRE_WEAPON = 0x96,
    ANIM_OP_DEATH_EFFECT = 0x97,
    ANIM_OP_ACTION_NAME = 0x98,
    ANIM_OP_APPROACH_DELAYED = 0x99,
    ANIM_OP_WARP_TO_TARGET_2 = 0x9A,
    ANIM_OP_KEEP_FACING = 0x9B,
    ANIM_OP_SOUND_FULL_VOLUME = 0x9C,
    ANIM_OP_EFFECT_STEP = 0x9D,
    ANIM_OP_END_AFTER_EFFECTS = 0x9E,
    ANIM_OP_KEEP_FACING_OFF = 0x9F,
    ANIM_OP_GRAB_UPSIDE_DOWN = 0xA0,
    ANIM_OP_IMPACT_SEQUENCE = 0xA1,
    ANIM_OP_TRANSFORM = 0xA2,
    ANIM_OP_SOUND_CHANNEL = 0xA3,
    ANIM_OP_PILLAR_SHRINK = 0xA4,
    ANIM_OP_PILLAR_SPARKS = 0xA5,
    ANIM_OP_COVERED_GO_HOME = 0xA6,
    ANIM_OP_RESUME_ANIM = 0xA7,
    ANIM_OP_RETURN_HOME = 0xA8,
    ANIM_OP_PLAY_RANDOM_START = 0xA9,
    ANIM_OP_RESUME_CAMERA = 0xAA,
    ANIM_OP_COVER = 0xAB,
    ANIM_OP_LOAD_TRANSFORM = 0xAC,
    ANIM_OP_GUN_FIRE_BONE = 0xAD,
    ANIM_OP_RELEASE = 0xAE,
    ANIM_OP_GRAB = 0xAF,
    ANIM_OP_HALF_STEP_BACK = 0xB0,
    ANIM_OP_HALF_STEP_FORWARD = 0xB1,
    ANIM_OP_NOT_SMALL_END = 0xB2,
    ANIM_OP_NOT_SMALL = 0xB3,
    ANIM_OP_FACE_FRONT = 0xB4,
    ANIM_OP_SPARKLE = 0xB5,
    ANIM_OP_RESUME_ANIM_CAMERA = 0xB6,
    ANIM_OP_DIE = 0xB7,
    ANIM_OP_HIDE_DEAD = 0xB8,
    ANIM_OP_CAMERA_SCRIPT = 0xB9,
    ANIM_OP_TURN_FROM_DEFAULT = 0xBA,
    ANIM_OP_CAMERA_PLACEMENT = 0xBC,
    ANIM_OP_PLACE_IN_FRONT = 0xBD,
    ANIM_OP_IMPACT_NO_DAMAGE = 0xBE,
    ANIM_OP_SET_TOGGLE = 0xBF,
    ANIM_OP_IDLE = 0xC0,
    ANIM_OP_GOTO_LABEL = 0xC1,
    ANIM_OP_IMPACT_ACTING = 0xC2,
    ANIM_OP_COLLAPSE = 0xC3,
    ANIM_OP_ESCAPE = 0xC4,
    ANIM_OP_SET_WAIT_FADE = 0xC5,
    ANIM_OP_SET_FADE_FRAMES = 0xC6,
    ANIM_OP_SCRIPT_ON_UNIT = 0xC7,
    ANIM_OP_SLIDE = 0xC8,
    ANIM_OP_LABEL = 0xC9,
    ANIM_OP_GOTO_LABEL_LOADING = 0xCA,
    ANIM_OP_TRAIL = 0xCB,
    ANIM_OP_APPROACH_PAST = 0xCC,
    ANIM_OP_PARTY_ONLY_END = 0xCD,
    ANIM_OP_PARTY_ONLY = 0xCE,
    ANIM_OP_JUMP_ACROSS = 0xCF,
    ANIM_OP_HOP = 0xD0,
    ANIM_OP_APPROACH = 0xD1,
    ANIM_OP_RISE = 0xD4,
    ANIM_OP_JUMP = 0xD5,
    ANIM_OP_RUN_MAGIC_DELAYED = 0xD6,
    ANIM_OP_ICON_DELAYED = 0xD7,
    ANIM_OP_SOUND_DELAYED = 0xD8,
    ANIM_OP_SET_MAGIC_EFFECT = 0xDA,
    ANIM_OP_GUN_FIRE_WEAPON_DEPTH = 0xDB,
    ANIM_OP_MUZZLE_DEPTH = 0xDC,
    ANIM_OP_GUN_FIRE_LEFT = 0xDD,
    ANIM_OP_GUN_FIRE_RIGHT = 0xDE,
    ANIM_OP_FACE_TARGETS = 0xDF,
    ANIM_OP_PILLAR_BURST = 0xE0,
    ANIM_OP_FADE_IN = 0xE1,
    ANIM_OP_FADE_OUT = 0xE2,
    ANIM_OP_SET_HOME = 0xE3,
    ANIM_OP_STEP_BACK = 0xE4,
    ANIM_OP_FACE_ENEMY = 0xE5,
    ANIM_OP_PILLAR_GROW = 0xE6,
    ANIM_OP_SET_VISIBLE = 0xE7,
    ANIM_OP_LOAD_EFFECT = 0xE8,
    ANIM_OP_APPROACH_TARGET = 0xE9,
    ANIM_OP_ACTION_NAME_NOW = 0xEA,
    ANIM_OP_RUN_ITEM = 0xEB,
    ANIM_OP_RUN_MAGIC = 0xEC,
    ANIM_OP_STEP_FORWARD = 0xED,
    ANIM_OP_END = 0xEE,
    ANIM_OP_FOOT_DUST = 0xF0,
    ANIM_OP_FINISH_HOLD = 0xF1,
    ANIM_OP_NOP = 0xF2,
    ANIM_OP_WAIT = 0xF3,
    ANIM_OP_SET_WAIT = 0xF4,
    ANIM_OP_CHANGE_ENEMY_MODEL = 0xF5,
    ANIM_OP_DIE_IF_KILLED = 0xF6,
    ANIM_OP_IMPACT = 0xF7,
    ANIM_OP_TEXTURE_SCRIPT = 0xF8,
    ANIM_OP_FACE_DEFAULT = 0xF9,
    ANIM_OP_GO_HOME = 0xFA,
    ANIM_OP_WARP_TO_TARGET = 0xFB,
    ANIM_OP_FACE_TARGET = 0xFC,
    ANIM_OP_SET_POSITION = 0xFD,
    ANIM_OP_CHECK_IDLE = 0xFE,
    ANIM_OP_END_2 = 0xFF,
};

// Lives in the scratchpad, behind the words of SCRATCH()
typedef struct {
    u8 run;
    u8 op;
    u8* script;
    s16 angle;
    s16 arg1; // also a slot or the distance between two models
    s16 arg2;
    s16 arg3;
    s16 frames;
    s16 distance;
    u8 slot;
    u8 color; // index into the clut of the unit
    SVECTOR pos;
} RetailAnimScriptWork;

extern u8 g_BattleEnemyMarkerHidden;
extern u8 g_BattleEnemyMarkerHiddenOnce; // the marker is hidden only once in a battle
extern s32 g_BattleTransformFiles[];
extern s16 g_BattleGunMuzzleDepths[];
extern u8 g_BattleHurtScript[];
extern u8 g_BattleKilledScript[];
extern u8 g_BattleHurtTurnScript[];
extern u8 g_BattleNoAnimScript[];
extern u8 g_BattleIdleScript[];
extern u8 g_BattleAppearScript[];
extern u8 g_BattleMagicScript[];
extern u8 g_BattleStepUpScript[];
extern u8 g_BattleStepBackScript[];
extern u8 g_BattleCastPillarScript[];
extern u8 g_BattleSummonPillarScript[];
extern u8 g_BattleSkillPillarScript[];
extern u8 g_BattleEffectWaitScript[];

s16 BattleUnitAnimScriptReadU16(s16 actor, u8* script);
void BattleModelRestoreVelocity(u8 actor);
void BattleClearEffectAndFlag(void);
void BattleResetUnitAnimScript(s16 actor);
void BattleSpawnPartEffectTick(void);
void BattleFadeToGreyTick(void);
void BattleResetModelScale(s16 actor);
void BattleSpawnEffectByType(s16 actor, u8 type, u8 playSound);
void BattleReapplyEffectFromState(s16 actor, u8 playSound);
void BattleEffectScriptTick(void);
void BattleFixedPointRampSpawnChildEffects(void);
void BattleShakeModelYTick(void);
void BattleShakeModelAltYTick(void);
void BattleShakeModelXZTick(void);
void BattleSyncModelPositionTick(void);
void BattleInitModelMoveEffect(s16 actor, s16 frames, s16 delay);
void BattleModelCurveMoveTick(void);
void BattleModelBounceTick(void);
void BattleModelSettleTick(void);
void BattleApplyDelayedFlagTick(void);
void BattleApplyDelayedActionTick(void);
void BattleApplyGatedDelayedTick(void);
void BattleFixedPointRampRepeatTick(void);
void BattleDispatchModelRunScript(u8 actor);
void BattleDispatchModelLoadImage(u8 actor);

#define UNIT_FILE(index) ((BattleUnitFile*)g_BattleModelFiles[index])

#define READ_U8() (work->script[g_BattleModels[actor].scriptPc++])

#define READ_S16() BattleUnitAnimScriptReadU16(actor, work->script)

// Runs the script of a unit up to its next animation or wait, then reads the next animation frame.
void BattleExecuteUnitAnimScript(actor, scripts, anims, data) s16 actor;
u8** scripts;
s32* anims;
u8* data;
{
    RetailAnimScriptWork* work = (RetailAnimScriptWork*)getScratchAddr(8);
    s32 i;

    work->run = 1;
    work->script = scripts[g_BattleModels[actor].animId];
    switch (g_BattleModels[actor].animId) {
    case 0x2E:
        work->script = g_BattleHurtScript;
        break;
    case 0x2F:
        work->script = g_BattleKilledScript;
        break;
    case 0x30:
        work->script = g_BattleHurtTurnScript;
        break;
    case 0x31:
        work->script = g_BattleStepUpScript;
        break;
    case 0x32:
        work->script = g_BattleStepBackScript;
        break;
    case 0x34:
        work->script = g_BattleMagicScript;
        break;
    case 0x35:
        work->script = g_BattleEffectWaitScript;
        break;
    case 0x36:
        work->script = g_BattleSkillPillarScript;
        break;
    case 0x37:
        work->script = g_BattleSummonPillarScript;
        break;
    case 0x38:
        work->script = g_BattleCastPillarScript;
        break;
    case 0x39:
        g_BattleModels[actor].specialFlags |= 0x80;
        work->script = g_BattleAppearScript;
        break;
    case 0x3A:
        work->script = g_BattleNoAnimScript;
        break;
    case 0x3B:
        work->script = g_BattleIdleScript;
        break;
    }
    if (g_BattleModels[actor].animControlFlags & 1) {
        BattleResetUnitAnimScript(actor);
        g_BattleModels[actor].animControlFlags &= 0xFE;
    }
    if (g_BattleModels[actor].scriptEnabled != 0) {
        while (work->run != 0) {
            work->op = READ_U8();
            switch (work->op) {
            case ANIM_OP_CHECK_IDLE:
                if (g_BattleModels[actor].scriptWaitFrames == 0) {
                    work->op = work->script[g_BattleModels[actor].scriptPc];
                    if (work->op == ANIM_OP_IDLE) {
                        g_BattleModels[actor].scriptPc = 0;
                        g_BattleWeaponModels[actor].animInProgress = 0;
                        g_BattleModels[actor].scriptWaitFrames = g_BattleModels[actor].animInProgress =
                            g_BattleActorStates[actor].animFrames = 0;
                        g_BattleModels[actor].nextAnimId = work->script[0];
                        g_BattleModels[actor].animId = g_BattleIdleAnimIds[actor];
                        work->script = scripts[g_BattleModels[actor].animId];
                        BattleResetUnitAnimScript(actor);
                    }
                }
                break;
            case ANIM_OP_FADE_TO_GREY:
                SCRATCH(0) = READ_U8();
                work->slot = BattleDetachedRegister(BattleFadeToGreyTick);
                g_BattleDetachedSlots[work->slot].delay.framesLeft = SCRATCH(0);
                break;
            case ANIM_OP_SOUND_FULL_VOLUME:
                BattleResetSlot2Volume();
                break;
            case ANIM_OP_TEXTURE_SCRIPT: {
                BattleUnitScripts* unitScripts;
                SCRATCH(0) = READ_U8();
                work->arg1 = BattleDetachedRegister(BattleEffectScriptTick);
                if (actor < START_ENEMY) {
                    SCRATCH(2) = actor;
                    unitScripts = UNIT_FILE(SCRATCH(2))->scripts;
                } else {
                    SCRATCH(2) = g_BattleEnemyModelFiles.enemies[actor - START_ENEMY].modelIndex;
                    unitScripts = UNIT_FILE(SCRATCH(2))->scripts;
                }
                g_BattleDetachedSlots[work->arg1].effectScript.script = unitScripts->textureScripts[SCRATCH(0)];
                g_BattleDetachedSlots[work->arg1].effectScript.actor = actor;
                g_BattleDetachedSlots[work->arg1].effectScript.scriptPos = 0;
                g_BattleDetachedSlots[work->arg1].effectScript.framesLeft = 0;
                g_BattleActorStates[actor].textureScriptId++;
                g_BattleDetachedSlots[work->arg1].effectScript.scriptId = g_BattleActorStates[actor].textureScriptId;
                break;
            }
            case ANIM_OP_PLAY_RANDOM_START:
                g_BattleModels[actor].scriptPc++;
                g_BattleModels[actor].nextAnimId = READ_U8();
                g_BattleModels[actor].animInProgress = 0;
                g_BattleActorStates[actor].animFrames = 0;
                g_BattleWeaponModels[actor].animInProgress = 0;
                g_BattleRandomAnimStart += 3;
                SCRATCH(0) = g_BattleRandomAnimStart & 0xF;
                for (i = 0; i < SCRATCH(0); i++) {
                    g_BattleActorStates[actor].animFrames++;
                    BattleReadUnitAnimFrame(actor, anims, data);
                }
                work->run = 0;
                break;
            case ANIM_OP_SHOW_ENEMY_MARKER:
                g_BattleEnemyMarkerHidden = 0;
                break;
            case ANIM_OP_HIDE_ENEMY_MARKER:
                if (g_BattleEnemyMarkerHiddenOnce == 0) {
                    g_BattleEnemyMarkerHidden = 1;
                    g_BattleEnemyMarkerHiddenOnce = 1;
                }
                break;
            case ANIM_OP_HOLD_CAMERA:
                g_BattleMenuLocked = 1;
                break;
            case ANIM_OP_FADE_TO_WHITE:
                BattleDetachedRegister(BattleFadeToBlackTick);
                break;
            case ANIM_OP_CAMERA_SCRIPT:
                g_BattleOpeningCamera = READ_U8();
                g_BattleActionQueue[g_BattleQueue1Index].cameraId = -2;
                BattleQueue1CameraInit();
                break;
            case ANIM_OP_CAMERA_PLACEMENT:
                g_BattleCameraPlacement = READ_U8();
                break;
            case ANIM_OP_SET_POSITION:
                g_BattleModels[actor].rootTrans.vx = READ_S16();
                g_BattleModels[actor].rootTrans.vy = READ_S16();
                g_BattleModels[actor].rootTrans.vz = READ_S16();
                break;
            case ANIM_OP_TURN:
                SCRATCH(0) = READ_S16();
                SCRATCH(1) = READ_S16();
                SCRATCH(2) = READ_U8();
                work->slot = BattleMovementRegister(BattleShakeModelAltYTick);
                g_BattleMovementSlots[work->slot].turn.actor = actor;
                g_BattleMovementSlots[work->slot].turn.startAngle = SCRATCH(0);
                g_BattleMovementSlots[work->slot].turn.endAngle = SCRATCH(1);
                g_BattleMovementSlots[work->slot].turn.step = (SCRATCH(1) - SCRATCH(0)) / SCRATCH(2);
                g_BattleMovementSlots[work->slot].turn.framesLeft = SCRATCH(2);
                break;
            case ANIM_OP_TURN_FROM_DEFAULT:
                g_BattleModels[actor].rootRot.vy = g_BattleModels[actor].defaultRotY;
                g_BattleModels[actor].rootRot.vy += READ_S16();
            case ANIM_OP_FACE_FRONT:
                switch (g_BattleSetupType) {
                case 2:
                    g_BattleModels[actor].defaultRotY = 0x800;
                    break;
                case 4:
                    g_BattleModels[actor].defaultRotY = 0;
                    break;
                }
                g_BattleModels[actor].rootRot.vy = g_BattleModels[actor].defaultRotY;
                break;
            case ANIM_OP_FACE_FRONT_PARTY:
                if (g_BattleSetupType == 2) {
                    if (actor < START_ENEMY) {
                        g_BattleModels[actor].defaultRotY = 0x800;
                    }
                }
                g_BattleModels[actor].rootRot.vy = g_BattleModels[actor].defaultRotY;
                break;
            case ANIM_OP_FACE_ENEMY:
                switch (g_BattleSetupType) {
                case 4:
                    if (actor < START_ENEMY) {
                        if (actor != g_BattleHitActor || actor != g_BattleActingSlot) {
                            if (g_BattleMultiTarget == 0) {
                                if (actor == g_BattleActingSlot) {
                                    if (g_BattleModels[g_BattleHitActor].defaultRotY == 0) {
                                        g_BattleModels[actor].defaultRotY = 0x800;
                                    } else {
                                        g_BattleModels[actor].defaultRotY = 0;
                                    }
                                } else {
                                    if (g_BattleModels[g_BattleActingSlot].defaultRotY == 0) {
                                        g_BattleModels[actor].defaultRotY = 0x800;
                                    } else {
                                        g_BattleModels[actor].defaultRotY = 0;
                                    }
                                }
                            }
                        }
                    }
                    break;
                case 3:
                case 5:
                case 6:
                    if (actor >= START_ENEMY) {
                        if (actor == g_BattleActingSlot) {
                            if (g_BattleModels[g_BattleHitActor].defaultRotY == 0) {
                                g_BattleModels[actor].defaultRotY = 0x800;
                            } else {
                                g_BattleModels[actor].defaultRotY = 0;
                            }
                        } else {
                            if (g_BattleModels[g_BattleActingSlot].defaultRotY == 0) {
                                g_BattleModels[actor].defaultRotY = 0x800;
                            } else {
                                g_BattleModels[actor].defaultRotY = 0;
                            }
                        }
                    }
                    break;
                case 1:
                    if (actor >= START_ENEMY) {
                        g_BattleModels[actor].defaultRotY = 0x800;
                    }
                    break;
                case 2:
                    if (actor < START_ENEMY) {
                        g_BattleModels[actor].defaultRotY = 0x800;
                    }
                    break;
                }
                g_BattleModels[actor].rootRot.vy = g_BattleModels[actor].defaultRotY;
                break;
            case ANIM_OP_SCRIPT_ON_UNIT:
                work->arg3 = actor + READ_S16();
                work->frames = READ_U8();
                if (work->arg3 >= 4 && work->arg3 < 10) {
                    if (!(g_BattleActorStates[actor].flags & 4)) {
                        if (g_BattleModels[work->arg3].specialFlags & 0x80) {
                            g_BattleModels[work->arg3].rootRot.vy = g_BattleModels[work->arg3].defaultRotY =
                                g_BattleModels[actor].defaultRotY;
                            g_BattleModels[work->arg3].animId = work->frames;
                            g_BattleModels[work->arg3].animControlFlags |= 1;
                            g_BattleModels[work->arg3].ready = 0;
                            g_BattleActorStates[work->arg3].flags |= 4;
                        }
                    } else if (g_BattleActorStates[actor].flags & 8) {
                        if (g_BattleMultiTarget == 0 || g_BattleLastHitActor == actor) {
                            if (g_BattleModels[work->arg3].specialFlags & 0x80) {
                                g_BattleModels[work->arg3].animId = work->frames;
                                g_BattleModels[work->arg3].animControlFlags |= 1;
                                g_BattleModels[work->arg3].ready = 0;
                                g_BattleActorStates[work->arg3].flags |= 4;
                            }
                        }
                    }
                }
                break;
            case ANIM_OP_FACE_DEFAULT:
                g_BattleModels[actor].rootRot.vy = g_BattleModels[actor].defaultRotY;
                break;
            case ANIM_OP_SET_HOME:
                g_BattleHomePositions[g_BattleActingSlot].vx = g_BattleModels[g_BattleActingSlot].rootTrans.vx;
                g_BattleHomePositions[g_BattleActingSlot].vz = g_BattleModels[g_BattleActingSlot].rootTrans.vz;
                break;
            case ANIM_OP_RISE:
                work->distance = READ_S16();
                work->frames = READ_U8();
                SCRATCH(0) = work->distance / work->frames;
                work->slot = BattleMovementRegister(BattleShakeModelYTick);
                g_BattleMovementSlots[work->slot].rise.actor = actor;
                g_BattleMovementSlots[work->slot].rise.stepY = SCRATCH(0);
                g_BattleMovementSlots[work->slot].rise.framesLeft = work->frames;
                break;
            case ANIM_OP_FACE_TARGETS:
                BattleEntityGetCenter(g_BattleCurrentTargetMask, &work->pos);
                g_BattleModels[actor].rootRot.vy = ratan2(work->pos.vx - g_BattleModels[actor].rootTrans.vx,
                                                          work->pos.vz - g_BattleModels[actor].rootTrans.vz) +
                                                   0x800;
                break;
            case ANIM_OP_FACE_TARGET:
                if (g_BattleMultiTarget != 0) {
                    switch (g_BattleSetupType) {
                    case 3:
                    case 5:
                    case 6:
                    case 7:
                        for (i = 4; i < 10; i++) {
                            if (g_BattleModels[actor].defaultRotY == 0) {
                                g_BattleModels[i].defaultRotY = 0x800;
                            } else {
                                g_BattleModels[i].defaultRotY = 0;
                            }
                        }
                        break;
                    case 4:
                        if (g_BattleData.unitZoneMask[0] & g_BattleCurrentTargetMask) {
                            g_BattleModels[actor].rootRot.vy = 0;
                        }
                        if (g_BattleData.unitZoneMask[2] & g_BattleCurrentTargetMask) {
                            g_BattleModels[actor].rootRot.vy = 0x800;
                        }
                        break;
                    }
                } else {
                    if (g_BattleModels[actor].attackEffectId == 0x15 && g_BattleModels[actor].currentActionId == 0xD) {
                        break;
                    }
                    if (g_BattleActingSlot != g_BattleTargetActor) {
                        g_BattleModels[actor].rootRot.vy =
                            ratan2(
                                g_BattleModels[g_BattleTargetActor].rootTrans.vx - g_BattleModels[actor].rootTrans.vx,
                                g_BattleModels[g_BattleTargetActor].rootTrans.vz - g_BattleModels[actor].rootTrans.vz) +
                            0x800;
                        g_BattleActorStates[g_BattleTargetActor].attackedAngle = ratan2(
                            g_BattleModels[g_BattleTargetActor].rootTrans.vx - g_BattleModels[actor].rootTrans.vx,
                            g_BattleModels[g_BattleTargetActor].rootTrans.vz - g_BattleModels[actor].rootTrans.vz);
                    }
                }
                break;
            case ANIM_OP_WARP_TO_TARGET_2:
            case ANIM_OP_WARP_TO_TARGET:
                work->distance = READ_S16();
                work->arg2 = READ_S16();
                work->angle = 0x800 - g_BattleActorStates[g_BattleTargetActor].attackedAngle;
                work->arg1 = ((work->distance * g_BattleModels[actor].scale) >> 12) +
                             ((g_BattleModels[g_BattleTargetActor].collisionRadius *
                               g_BattleModels[g_BattleTargetActor].scale) >>
                              12);
                g_BattleModels[actor].rootTrans.vx =
                    g_BattleModels[g_BattleTargetActor].rootTrans.vx - ((rsin(work->angle) * work->arg1) >> 12);
                g_BattleModels[actor].rootTrans.vz =
                    g_BattleModels[g_BattleTargetActor].rootTrans.vz + ((rcos(work->angle) * work->arg1) >> 12);
                g_BattleModels[actor].rootTrans.vy = work->arg2;
                break;
            case ANIM_OP_RETURN_HOME:
                SCRATCH(0) = READ_U8();
                SCRATCH(1) = READ_U8();
                BattleInitModelMoveEffect(actor, SCRATCH(1), SCRATCH(0));
                break;
            case ANIM_OP_APPROACH_TARGET:
                work->distance = READ_S16();
                work->frames = READ_U8();
                SCRATCH(0) = g_BattleActorStates[actor].approachRange;
                BattleStartModelApproach(actor, work->script, work->distance, BattleSyncModelPositionTick, work->frames,
                                         &g_BattleModels[g_BattleTargetActor].rootTrans);
                break;
            case ANIM_OP_APPROACH_DELAYED:
                g_BattleMoveDelay = READ_U8();
                work->distance = READ_S16();
                SCRATCH(0) = READ_S16();
                work->frames = READ_U8();
                if (g_BattleMultiTarget == 0) {
                    BattleStartModelApproach(actor, work->script, work->distance, BattleSyncModelPositionTick,
                                             work->frames, &g_BattleModels[g_BattleTargetActor].rootTrans);
                } else {
                    BattleEntityGetCenter(g_BattleCurrentTargetMask, &work->pos);
                    BattleStartModelApproach(actor, work->script, work->distance, BattleSyncModelPositionTick,
                                             work->frames, &work->pos);
                }
                break;
            case ANIM_OP_APPROACH:
                work->distance = READ_S16();
                SCRATCH(0) = READ_S16();
                work->frames = READ_U8();
                if (g_BattleMultiTarget == 0) {
                    BattleStartModelApproach(actor, work->script, work->distance, BattleSyncModelPositionTick,
                                             work->frames, &g_BattleModels[g_BattleTargetActor].rootTrans);
                } else {
                    BattleEntityGetCenter(g_BattleCurrentTargetMask, &work->pos);
                    BattleStartModelApproach(actor, work->script, work->distance, BattleSyncModelPositionTick,
                                             work->frames, &work->pos);
                }
                break;
            case ANIM_OP_SLIDE:
                SCRATCH(0) = READ_S16();
                SCRATCH(1) = READ_S16();
                SCRATCH(2) = READ_U8();
                SCRATCH(3) = BattleMovementRegister(BattleShakeModelXZTick);
                g_BattleMovementSlots[SCRATCH(3)].slide.actor = actor;
                g_BattleMovementSlots[SCRATCH(3)].slide.stepX = SCRATCH(0);
                g_BattleMovementSlots[SCRATCH(3)].slide.stepZ = SCRATCH(1);
                g_BattleMovementSlots[SCRATCH(3)].slide.framesLeft = SCRATCH(2);
                break;
            case ANIM_OP_COLLAPSE:
                g_BattleModels[actor].ready = 1;
                BattleResetModelScale(actor);
                work->slot = BattleMovementRegister(BattleDeathBreakApartTick);
                g_BattleMovementSlots[work->slot].death.actor = actor;
                g_BattleMovementSlots[work->slot].death.red = 0;
                g_BattleMovementSlots[work->slot].death.playSound = 1;
                break;
            case ANIM_OP_HIDE_DEAD:
                g_BattleModels[actor].specialFlags = (g_BattleModels[actor].specialFlags & 0x7F) | 4;
                break;
            case ANIM_OP_DIE:
                BattleReapplyEffectFromState(actor, 1);
                break;
            case ANIM_OP_ESCAPE:
                if (g_BattleEscapeSoundPlayed == 0) {
                    BattlePlaySoundAtActor(SFX_185, -1, 0x40);
                    g_BattleEscapeSoundPlayed = 1;
                }
                SCRATCH(1) = READ_S16();
                SCRATCH(2) = READ_U8();
                SCRATCH(3) = BattleMovementRegister(BattleShakeModelXZTick);
                g_BattleMovementSlots[SCRATCH(3)].slide.actor = actor;
                g_BattleMovementSlots[SCRATCH(3)].slide.stepX = 0;
                g_BattleMovementSlots[SCRATCH(3)].slide.framesLeft = SCRATCH(2);
                switch (g_BattleSetupType) {
                case 3:
                case 5:
                case 6:
                case 7:
                    if (g_BattleModels[actor].defaultRotY == 0) {
                        SCRATCH(4) = SCRATCH(1);
                    } else {
                        SCRATCH(4) = -SCRATCH(1);
                    }
                    break;
                case 0:
                case 1:
                case 8:
                    SCRATCH(4) = SCRATCH(1);
                    break;
                case 2:
                    SCRATCH(4) = -SCRATCH(1);
                    break;
                case 4:
                    if (g_BattleData.pincerClearedSide != 0) {
                        g_BattleModels[actor].rootRot.vy = 0;
                        SCRATCH(4) = SCRATCH(1);
                    } else {
                        g_BattleModels[actor].rootRot.vy = 0x800;
                        SCRATCH(4) = -SCRATCH(1);
                    }
                    break;
                }
                g_BattleMovementSlots[SCRATCH(3)].slide.stepZ = SCRATCH(4);
                break;
            case ANIM_OP_PLACE_IN_FRONT:
                g_BattleKeepTargetFacing = 1;
                work->distance = READ_S16();
                work->arg2 = READ_S16();
                BattlePlaceModelInFront(actor, g_BattleTargetActor, work->distance, work->arg2);
                break;
            case ANIM_OP_COVERED_GO_HOME:
                g_BattleModels[g_BattleCoveredActor].rootTrans.vx = g_BattleHomePositions[g_BattleCoveredActor].vx;
                g_BattleModels[g_BattleCoveredActor].rootTrans.vy = g_BattleHomePositions[g_BattleCoveredActor].vy;
                g_BattleModels[g_BattleCoveredActor].rootTrans.vz = g_BattleHomePositions[g_BattleCoveredActor].vz;
                break;
            case ANIM_OP_COVER:
                SCRATCH(0) = READ_S16();
                work->distance = 0;
                work->arg2 = READ_S16();
                g_BattleModels[actor].rootTrans.vx = g_BattleHomePositions[g_BattleCoveredActor].vx;
                g_BattleModels[actor].rootTrans.vy = g_BattleHomePositions[g_BattleCoveredActor].vy;
                g_BattleModels[actor].rootTrans.vz = g_BattleHomePositions[g_BattleCoveredActor].vz;
                g_BattleModels[actor].rootRot.vy = g_BattleModels[g_BattleCoveredActor].defaultRotY;
                work->distance = SCRATCH(0);
                work->arg2 = 0;
                work->angle = 0x800 - g_BattleModels[g_BattleActingSlot].rootRot.vy;
                work->arg1 = ((work->distance * g_BattleModels[g_BattleCoveredActor].scale) >> 12) +
                             ((g_BattleModels[actor].collisionRadius * g_BattleModels[actor].scale) >> 12);
                g_BattleModels[g_BattleCoveredActor].rootTrans.vx =
                    g_BattleModels[actor].rootTrans.vx - ((rsin(work->angle) * work->arg1) >> 12);
                g_BattleModels[g_BattleCoveredActor].rootTrans.vz =
                    g_BattleModels[actor].rootTrans.vz + ((rcos(work->angle) * work->arg1) >> 12);
                g_BattleModels[g_BattleCoveredActor].rootTrans.vy = work->arg2;
                break;
            case ANIM_OP_APPROACH_PAST:
                work->distance = 0;
                SCRATCH(0) = 0;
                work->frames = READ_U8();
                BattleEntityGetCenter(g_BattleCurrentTargetMask, &work->pos);
                work->pos.vx = work->pos.vx * 2;
                work->pos.vz = work->pos.vz * 2;
                BattleStartModelApproach(actor, work->script, work->distance, BattleSyncModelPositionTick, work->frames,
                                         &work->pos);
                break;
            case ANIM_OP_SOUND_CHANNEL:
                g_AkaoCmd.params[0] = READ_U8();
                g_AkaoCmd.opcode = 0xA4;
                g_AkaoCmd.params[1] = 0;
                AkaoExec();
                break;
            case ANIM_OP_TRAIL:
                SCRATCH(0) = READ_U8();
                SCRATCH(1) = READ_S16();
                SCRATCH(2) = READ_U8();
                SCRATCH(6) = READ_U8();
                SCRATCH(7) = READ_U8();
                SCRATCH(3) = READ_U8();
                SCRATCH(4) = READ_U8();
                SCRATCH(5) = ((u8)SCRATCH(2) << 10) | ((u8)SCRATCH(6) << 5) | (u8)SCRATCH(7);
                if (SCRATCH(0) == 0xFF) {
                    BattleSpawnBlinkEffect((BattleModelSub*)&g_BattleModels[actor].stageMatrix, SCRATCH(1), SCRATCH(5),
                                           SCRATCH(3), SCRATCH(4));
                } else {
                    BattleSpawnBlinkEffect(&g_BattleModels[actor].boneTransforms[SCRATCH(0)], SCRATCH(1), SCRATCH(5),
                                           SCRATCH(3), SCRATCH(4));
                }
                break;
            case ANIM_OP_JUMP:
                work->distance = READ_S16();
                SCRATCH(1) = READ_S16();
                SCRATCH(0) = READ_S16();
                SCRATCH(2) = READ_U8();
                SCRATCH(3) = READ_U8();
                work->frames = SCRATCH(3);
                BattleStartModelApproach(actor, work->script, work->distance, BattleModelBounceTick, work->frames,
                                         &g_BattleModels[g_BattleTargetActor].rootTrans);
                break;
            case ANIM_OP_JUMP_ACROSS:
                work->distance = READ_S16();
                SCRATCH(1) = READ_S16();
                SCRATCH(0) = READ_S16();
                SCRATCH(2) = READ_U8();
                SCRATCH(3) = READ_U8();
                work->frames = SCRATCH(3);
                BattleStartModelApproach(actor, work->script, work->distance, BattleModelSettleTick, work->frames,
                                         &g_BattleModels[g_BattleTargetActor].rootTrans);
                break;
            case ANIM_OP_SET_VISIBLE:
                SCRATCH(2) = READ_U8();
                if (SCRATCH(2) == 0) {
                    g_BattleModels[actor].specialFlags |= 4;
                } else {
                    g_BattleModels[actor].specialFlags &= 0xFB;
                }
                break;
            case ANIM_OP_CHANGE_ENEMY_MODEL:
                SCRATCH(3) = READ_U8();
                g_BattleEnemyMappings[actor - START_ENEMY].modelIndex = SCRATCH(3) + 3;
                BattleEnemyInitModelWithSettings(actor);
                g_BattleModels[actor].animControlFlags |= 1;
                break;
            case ANIM_OP_HOP:
                work->distance = READ_S16();
                SCRATCH(0) = READ_U8();
                switch (SCRATCH(0)) {
                case 0:
                case 1:
                case 2:
                case 3:
                    work->frames = 5;
                    break;
                case 4:
                case 5:
                case 6:
                case 7:
                    work->frames = 8;
                    break;
                }
                if (g_BattleMultiTarget == 0) {
                    BattleStartModelApproach(actor, work->script, work->distance, BattleModelCurveMoveTick,
                                             work->frames, &g_BattleModels[g_BattleTargetActor].rootTrans);
                } else {
                    BattleEntityGetCenter(g_BattleCurrentTargetMask, &work->pos);
                    BattleStartModelApproach(actor, work->script, work->distance, BattleModelCurveMoveTick,
                                             work->frames, &work->pos);
                }
                break;
            case ANIM_OP_WAIT:
                if (g_BattleModels[actor].scriptWaitFrames != 0) {
                    g_BattleModels[actor].scriptWaitFrames--;
                    g_BattleModels[actor].scriptPc--;
                    work->run = 0;
                    return;
                }
                break;
            case ANIM_OP_SET_WAIT:
                g_BattleModels[actor].scriptWaitFrames = READ_U8();
                break;
            case ANIM_OP_SET_WAIT_FADE:
                g_BattleModels[actor].scriptWaitFrames = g_BattleModelFadeFrames;
                break;
            case ANIM_OP_GO_HOME:
                BattleModelRestoreVelocity(actor);
                break;
            case ANIM_OP_IMPACT_ACTING:
                SCRATCH(0) = READ_U8();
                SCRATCH(1) = BattleEffectRegister(BattleFixedPointRampSpawnChildEffects);
                g_BattleEffectSlots[SCRATCH(1)].impact.target = g_BattleHitActor;
                i = BattleFindTargetIndex(g_BattleHitActor);
                g_BattleEffectSlots[SCRATCH(1)].impact.damage = g_BattleTargetEffects[i].damage;
                g_BattleEffectSlots[SCRATCH(1)].impact.damageFlags = g_BattleTargetEffects[i].damageFlags;
                g_BattleEffectSlots[SCRATCH(1)].impact.extraDataIndex = g_BattleTargetEffects[i].extraDataIndex;
                g_BattleEffectSlots[SCRATCH(1)].impact.targetIndex = g_BattleTargetEffects[i].targetIndex;
                g_BattleEffectSlots[SCRATCH(1)].impact.framesLeft = SCRATCH(0);
                break;
            case ANIM_OP_IMPACT:
                g_BattleImpactNoDamage = 0;
                SCRATCH(0) = READ_U8();
                BattleSpawnActorRampEffect(g_BattleCurrentTargetMask, SCRATCH(0), 1);
                break;
            case ANIM_OP_IMPACT_SEQUENCE:
                g_BattleImpactNoDamage = 0;
                SCRATCH(0) = READ_U8();
                SCRATCH(1) = READ_U8();
                BattleSpawnGlobalRampEffect(SCRATCH(0), SCRATCH(1));
                break;
            case ANIM_OP_IMPACT_NO_DAMAGE:
                g_BattleImpactNoDamage = 1;
                SCRATCH(0) = READ_U8();
                if (g_BattleData.actors[g_BattleActingSlot].charId == CHAR_TIFA && SCRATCH(0) == 8 &&
                    (g_BattleData.actors[g_BattleHitActor].status & STATUS_FROG)) {
                    break;
                }
                BattleSpawnActorRampEffect(g_BattleCurrentTargetMask, SCRATCH(0), 1);
                break;
            case ANIM_OP_DIE_IF_KILLED:
                if (g_BattleSequenceImpact == 0) {
                    if ((g_BattleKilledTargetMask >> actor) & 1) {
                        BattleReapplyEffectFromState(actor, 1);
                    }
                } else {
                    if (g_BattleActorStates[actor].flags & 0x10) {
                        BattleReapplyEffectFromState(actor, 1);
                    }
                }
                break;
            case ANIM_OP_PARTY_ONLY:
                if (actor >= START_ENEMY) {
                    while (READ_U8() != ANIM_OP_PARTY_ONLY_END) {
                    }
                }
                break;
            case ANIM_OP_NOT_SMALL:
                if (g_BattleActorStates[actor].status & STATUS_SMALL) {
                    while (READ_U8() != ANIM_OP_NOT_SMALL_END) {
                    }
                }
                break;
            case ANIM_OP_SET_TOGGLE:
                SCRATCH(0) = READ_U8();
                SCRATCH(1) = READ_U8();
                g_BattleEffectToggles[SCRATCH(0)] = SCRATCH(1);
                BattleApplyToggleFlag();
                break;
            case ANIM_OP_GOTO_LABEL:
                g_BattleModels[actor].scriptPc = 0;
                while (READ_U8() != ANIM_OP_LABEL) {
                }
                break;
            case ANIM_OP_GOTO_LABEL_LOADING:
                if (g_BattleCdromBusy != 0) {
                    g_BattleModels[actor].scriptPc = 0;
                    while (READ_U8() != ANIM_OP_LABEL) {
                    }
                }
                break;
            case ANIM_OP_STEP_FORWARD:
                SCRATCH(0) = g_BattleModels[actor].rootRot.vy;
                g_BattleModels[actor].rootTrans.vx -= (rsin(SCRATCH(0)) * 516) >> 12;
                g_BattleModels[actor].rootTrans.vz -= (rcos(SCRATCH(0)) * 516) >> 12;
                break;
            case ANIM_OP_STEP_BACK:
                SCRATCH(0) = g_BattleModels[actor].rootRot.vy + 0x800;
                g_BattleModels[actor].rootTrans.vx -= (rsin(SCRATCH(0)) * 516) >> 12;
                g_BattleModels[actor].rootTrans.vz -= (rcos(SCRATCH(0)) * 516) >> 12;
                break;
            case ANIM_OP_HALF_STEP_FORWARD:
                SCRATCH(0) = g_BattleModels[actor].rootRot.vy;
                g_BattleModels[actor].rootTrans.vx -= (rsin(SCRATCH(0)) * 258) >> 12;
                g_BattleModels[actor].rootTrans.vz -= (rcos(SCRATCH(0)) * 258) >> 12;
                break;
            case ANIM_OP_HALF_STEP_BACK:
                SCRATCH(0) = g_BattleModels[actor].rootRot.vy + 0x800;
                g_BattleModels[actor].rootTrans.vx -= (rsin(SCRATCH(0)) * 258) >> 12;
                g_BattleModels[actor].rootTrans.vz -= (rcos(SCRATCH(0)) * 258) >> 12;
                break;
            case ANIM_OP_ICON_DELAYED:
                SCRATCH(0) = READ_U8();
                SCRATCH(1) = READ_U8();
                work->arg1 = BattleDetachedRegister(BattleApplyDelayedFlagTick);
                g_BattleDetachedSlots[work->arg1].delay.framesLeft = SCRATCH(0);
                g_BattleDetachedSlots[work->arg1].delay.param = SCRATCH(1);
                g_BattleDetachedSlots[work->arg1].delay.actor = actor;
                break;
            case ANIM_OP_SOUND_DELAYED:
                SCRATCH(0) = READ_U8();
                SCRATCH(1) = READ_S16();
                work->arg1 = BattleDetachedRegister(BattleApplyDelayedActionTick);
                g_BattleDetachedSlots[work->arg1].delay.framesLeft = SCRATCH(0);
                g_BattleDetachedSlots[work->arg1].delay.param = SCRATCH(1);
                break;
            case ANIM_OP_END_AFTER_EFFECTS:
                if (actor == g_BattleHitActor) {
                    if (g_BattleEffectCount == 0) {
                        g_BattleModels[actor].ready = 1;
                        return;
                    } else {
                        g_BattleModels[actor].scriptPc--;
                        return;
                    }
                } else {
                    if (g_BattleModels[g_BattleHitActor].ready == 1 && g_BattleEffectCount == 0) {
                        g_BattleModels[actor].ready = 1;
                        return;
                    } else {
                        g_BattleModels[actor].scriptPc--;
                        return;
                    }
                }
            case ANIM_OP_END:
            case ANIM_OP_END_2:
                g_BattleActorStates[actor].flags &= 0xFFFB;
                g_BattleModels[actor].ready = 1;
                g_BattleActorStates[actor].flags &= 0xFFF7;
                g_BattleIdleAnimIds[actor] = g_BattleData.actors[actor].idleActionId;
                g_BattleModels[actor].animId = g_BattleIdleAnimIds[actor];
                work->script = scripts[g_BattleModels[actor].animId];
                BattleResetUnitAnimScript(actor);
                break;
            case ANIM_OP_FINISH_HOLD:
                g_BattleActorStates[actor].flags &= 0xFFFB;
                g_BattleModels[actor].ready = 1;
                g_BattleActorStates[actor].flags &= 0xFFF7;
                g_BattleModels[actor].scriptPc--;
                return;
            case ANIM_OP_GRAB_UPSIDE_DOWN:
                g_BattleActorStates[g_BattleTargetActor].flags |= 1;
                SCRATCH(0) = READ_U8();
                BattleBoneSetParentMatrix(&g_BattleModels[actor].boneTransforms[SCRATCH(0)],
                                          (BattleModelSub*)&g_BattleModels[g_BattleTargetActor].stageMatrix);
                g_BattleModels[g_BattleTargetActor].rootTrans.vx = g_BattleModels[g_BattleTargetActor].rootTrans.vy =
                    g_BattleModels[g_BattleTargetActor].rootTrans.vz = g_BattleModels[g_BattleTargetActor].rootRot.vx =
                        g_BattleModels[g_BattleTargetActor].rootRot.vy = 0;
                g_BattleModels[g_BattleTargetActor].rootRot.vz = 0x800;
                g_BattleModels[g_BattleTargetActor].specialFlags |= 0x10;
                break;
            case ANIM_OP_GRAB:
                g_BattleActorStates[g_BattleTargetActor].flags |= 1;
                SCRATCH(0) = READ_U8();
                BattleBoneSetParentMatrix(&g_BattleModels[actor].boneTransforms[SCRATCH(0)],
                                          (BattleModelSub*)&g_BattleModels[g_BattleTargetActor].stageMatrix);
                g_BattleModels[g_BattleTargetActor].rootTrans.vx = g_BattleModels[g_BattleTargetActor].rootTrans.vy =
                    g_BattleModels[g_BattleTargetActor].rootTrans.vz = g_BattleModels[g_BattleTargetActor].rootRot.vx =
                        g_BattleModels[g_BattleTargetActor].rootRot.vy =
                            g_BattleModels[g_BattleTargetActor].rootRot.vz = 0;
                g_BattleModels[g_BattleTargetActor].specialFlags |= 0x10;
                break;
            case ANIM_OP_RELEASE:
                g_BattleActorStates[g_BattleTargetActor].flags &= 0xFFFE;
                BattleBoneSetParentMatrix(g_BattleStageBones,
                                          (BattleModelSub*)&g_BattleModels[g_BattleTargetActor].stageMatrix);
                g_BattleModels[g_BattleTargetActor].rootTrans.vx = g_BattleHomePositions[g_BattleTargetActor].vx;
                g_BattleModels[g_BattleTargetActor].rootTrans.vy = g_BattleHomePositions[g_BattleTargetActor].vy;
                g_BattleModels[g_BattleTargetActor].rootTrans.vz = g_BattleHomePositions[g_BattleTargetActor].vz;
                g_BattleModels[g_BattleTargetActor].rootRot.vx = g_BattleModels[g_BattleTargetActor].rootRot.vy =
                    g_BattleModels[g_BattleTargetActor].rootRot.vz = 0;
                g_BattleModels[g_BattleTargetActor].specialFlags &= 0xEF;
                break;
            case ANIM_OP_EFFECT_STEP:
                SCRATCH(0) = READ_U8();
                switch (SCRATCH(0)) {
                case 0:
                    MAGIC_EffectStep0(g_BattleCurrentTargetMask, g_BattleActingSlot);
                    break;
                case 1:
                    MAGIC_EffectStep1(g_BattleCurrentTargetMask, g_BattleActingSlot);
                    break;
                case 2:
                    MAGIC_EffectStep2(g_BattleCurrentTargetMask, g_BattleActingSlot);
                    break;
                case 3:
                    MAGIC_EffectStep3(g_BattleCurrentTargetMask, g_BattleActingSlot);
                    break;
                case 4:
                    MAGIC_EffectStep4(g_BattleCurrentTargetMask, g_BattleActingSlot);
                    break;
                case 5:
                    MAGIC_EffectStep5(g_BattleCurrentTargetMask, g_BattleActingSlot);
                    break;
                case 6:
                    MAGIC_EffectStep6(g_BattleCurrentTargetMask, g_BattleActingSlot);
                    break;
                }
                break;
            case ANIM_OP_SET_MAGIC_EFFECT:
                g_BattleModels[actor].attackEffectId = READ_U8();
                g_BattleModels[actor].currentActionId = 2;
                break;
            case ANIM_OP_GUN_FIRE_WEAPON: {
                s32 depth;
                work->arg1 = READ_U8();
                work->arg2 = READ_U8();
                work->arg3 =
                    g_BattleGunMuzzleDepths[SysGetPartyPlayerStructureAddressByPartyId(actor)->weapon.weaponModel &
                                            0xF];
                depth = work->arg3;
                BattleSpawnSpriteEffect(g_BattleHitActor, actor, g_BattleWeaponModels[actor].bones, depth, work->arg1,
                                        work->arg2);
                break;
            }
            case ANIM_OP_MUZZLE_DEPTH:
                work->arg1 = READ_U8();
                g_BattleModels[actor].muzzleDepths[work->arg1] = (READ_S16() * g_BattleModels[actor].scale) >> 12;
                break;
            case ANIM_OP_GUN_FIRE_RIGHT:
                work->arg1 = READ_U8();
                work->arg2 = READ_U8();
                BattleSpawnSpriteEffectAtSubModel(g_BattleHitActor, actor, work->arg1, work->arg2);
                break;
            case ANIM_OP_GUN_FIRE_LEFT:
                work->arg1 = READ_U8();
                work->arg2 = READ_U8();
                BattleSpawnSpriteEffectAtSubModel2(g_BattleHitActor, actor, work->arg1, work->arg2);
                break;
            case ANIM_OP_GUN_FIRE_BONE: {
                s32 depth;
                work->frames = READ_U8();
                work->arg3 = READ_S16();
                work->arg1 = READ_U8();
                work->arg2 = READ_U8();
                depth = work->arg3;
                BattleSpawnSpriteEffect(
                    g_BattleHitActor, actor,
                    &g_BattleModels[actor].boneTransforms[g_BattleModels[actor].boneIndices[work->frames]], depth,
                    work->arg1, work->arg2);
                break;
            }
            case ANIM_OP_GUN_FIRE_WEAPON_DEPTH: {
                s32 depth;
                work->arg3 = READ_S16();
                work->arg1 = READ_U8();
                work->arg2 = READ_U8();
                depth = work->arg3;
                BattleSpawnSpriteEffect(g_BattleHitActor, actor, g_BattleWeaponModels[actor].bones, depth, work->arg1,
                                        work->arg2);
                break;
            }
            case ANIM_OP_FOOT_DUST:
                BattleSpawnPartFlickerEffect(actor);
                break;
            case ANIM_OP_SPARKLE:
                work->pos.vx = READ_S16();
                work->pos.vy = READ_S16();
                work->pos.vz = READ_S16();
                work->arg1 = READ_U8();
                work->arg2 = READ_S16();
                work->arg3 = READ_S16();
                BattleSpawnDelayedSparkle(actor, &work->pos, work->arg1, work->arg2, work->arg3);
                break;
            case ANIM_OP_PILLAR_SHRINK:
                i = BattleDetachedRegister(BattleSpawnPartEffectTick);
                g_BattleDetachedSlots[i].partEffect.hitFlashType = 2;
                g_BattleDetachedSlots[i].partEffect.soundId = SFX_1F0;
                break;
            case ANIM_OP_PILLAR_SPARKS:
                i = BattleDetachedRegister(BattleSpawnPartEffectTick);
                g_BattleDetachedSlots[i].partEffect.hitFlashType = 3;
                g_BattleDetachedSlots[i].partEffect.soundId = SFX_SUMMON;
                break;
            case ANIM_OP_PILLAR_GROW:
                i = BattleDetachedRegister(BattleSpawnPartEffectTick);
                g_BattleDetachedSlots[i].partEffect.hitFlashType = 0;
                g_BattleDetachedSlots[i].partEffect.soundId = SFX_CAST_MAGIC;
                break;
            case ANIM_OP_PILLAR_BURST:
                i = BattleDetachedRegister(BattleSpawnPartEffectTick);
                g_BattleDetachedSlots[i].partEffect.hitFlashType = 1;
                g_BattleDetachedSlots[i].partEffect.soundId = SFX_LIMIT_BREAK;
                break;
            case ANIM_OP_SET_CLUT_COLOR:
                work->color = READ_U8();
                // Units 6 to 9 share the last cluts, eight colors each.
                switch (actor) {
                case 6:
                    SCRATCH(0) = 0;
                    SCRATCH(1) = work->color;
                    break;
                case 7:
                    SCRATCH(0) = 0;
                    SCRATCH(1) = work->color + 8;
                    break;
                case 8:
                    SCRATCH(0) = 1;
                    SCRATCH(1) = work->color;
                    break;
                case 9:
                    SCRATCH(0) = 1;
                    SCRATCH(1) = work->color + 8;
                    break;
                }
                g_BattleUnitCluts[6].colors[SCRATCH(0)][SCRATCH(1)] = READ_S16();
                break;
            case ANIM_OP_KEEP_FACING:
                g_BattleKeepTargetFacing = 1;
                break;
            case ANIM_OP_KEEP_FACING_OFF:
                g_BattleKeepTargetFacing = 0;
                break;
            case ANIM_OP_SET_FADE_FRAMES:
                g_BattleModelFadeFrames = READ_U8();
                break;
            case ANIM_OP_FADE_OUT:
                g_BattleModels[actor].animControlFlags |= 2;
                break;
            case ANIM_OP_FADE_IN:
                g_BattleModels[actor].animControlFlags |= 4;
                break;
            case ANIM_OP_LOAD_EFFECT:
                BattleDispatchModelLoadImage(actor);
                break;
            case ANIM_OP_LOAD_TRANSFORM:
                g_BattleModels[actor].animControlFlags |= 0x20;
                g_BattleActorStates[actor].status = g_BattleData.actors[actor].status;
                g_BattleModels[actor].rootRot.vy = g_BattleModels[actor].defaultRotY;
                work->arg1 = READ_U8();
                if (work->arg1 == 0xA) {
                    u8 kind = SysGetPartyPlayerStructureAddressByPartyId(actor)->weapon.weaponModel & 0xF0;
                    work->arg2 = kind;
                    switch (work->arg2) {
                    case 0x10:
                        work->arg3 = 5;
                        break;
                    case 0x20:
                        work->arg3 = 6;
                        break;
                    case 0:
                    default:
                        work->arg3 = 4;
                        break;
                    }
                    SysCdromStartLoadLzs(g_BattleTransformFiles[work->arg3 * 2 + FILE_SECTOR],
                                         g_BattleTransformFiles[work->arg3 * 2 + FILE_SIZE], BATTLE_LOAD_BUFFER, NULL);
                } else {
                    SysCdromStartLoadLzs(g_BattleTransformFiles[work->arg1 * 2 + FILE_SECTOR],
                                         g_BattleTransformFiles[work->arg1 * 2 + FILE_SIZE], BATTLE_LOAD_BUFFER, NULL);
                }
                break;
            case ANIM_OP_TRANSFORM: {
                s32* offsets;
                work->arg3 = READ_U8();
                g_BattleModelFiles[actor] = &g_BattlePlayerModelData[actor * 0xF000];
                BattleLoadPlayerTexture(actor);
                BattleLoadPlayerModel(actor);
                UNIT_FILE(actor)->scripts =
                    (BattleUnitScripts*)((s32)UNIT_FILE(actor)->scripts + (s32)UNIT_FILE(actor));
                offsets = (s32*)UNIT_FILE(actor)->scripts;
                for (i = 0; i < 74; i++) {
                    offsets[i + 26] += (s32)UNIT_FILE(actor)->scripts;
                }
                BattlePlayerInitModelWithSettings(actor);
                g_BattleIdleAnimIds[actor] = g_BattleData.actors[actor].idleActionId = g_BattleModels[actor].animId =
                    work->arg3;
                g_BattleModels[actor].animControlFlags |= 5;
                g_BattleModels[actor].specialFlags &= 0xFD;
                BattlePlaySoundAtActor(SFX_2D9, actor, 0);
                return;
            }
            case ANIM_OP_RUN_MAGIC_DELAYED:
                work->arg1 = READ_U8();
                work->arg2 = BattleDetachedRegister(BattleApplyGatedDelayedTick);
                g_BattleDetachedSlots[work->arg2].delay.param = actor;
                g_BattleDetachedSlots[work->arg2].delay.framesLeft = work->arg1;
                break;
            case ANIM_OP_RUN_MAGIC:
                if (g_BattleCdromBusy == 0) {
                    BattleDispatchModelRunMagic(actor);
                } else {
                    g_BattleModels[actor].scriptPc--;
                    work->run = 0;
                }
                break;
            case ANIM_OP_DEATH_EFFECT:
                SCRATCH(0) = READ_U8();
                SCRATCH(1) = READ_U8();
                BattleSpawnEffectByType(actor, SCRATCH(0), SCRATCH(1));
                break;
            case ANIM_OP_ACTION_NAME:
                SCRATCH(0) = READ_U8();
                work->slot = BattleEffectRegister(BattleFixedPointRampRepeatTick);
                g_BattleEffectSlots[work->slot].rampRepeat.repeatsLeft = BattleGetMessageDuration();
                g_BattleEffectSlots[work->slot].rampRepeat.delayLeft = SCRATCH(0);
                break;
            case ANIM_OP_ACTION_NAME_NOW:
                work->slot = BattleEffectRegister(BattleFixedPointRampRepeatTick);
                g_BattleEffectSlots[work->slot].rampRepeat.repeatsLeft = BattleGetMessageDuration();
                g_BattleEffectSlots[work->slot].rampRepeat.delayLeft = 0;
                break;
            case ANIM_OP_RUN_ITEM:
                if (g_BattleCdromBusy == 0) {
                    BattleDispatchModelRunScript(actor);
                } else {
                    g_BattleModels[actor].scriptPc--;
                    work->run = 0;
                }
                break;
            case ANIM_OP_RESUME_CAMERA:
                g_BattleCameraHeld = 0;
                break;
            case ANIM_OP_RESUME_ANIM:
                g_BattleModels[actor].nextAnimId = READ_U8();
                g_BattleModels[actor].animInProgress = 0;
                g_BattleWeaponModels[actor].animInProgress = 0;
                if (g_BattleActorStates[actor].animFrames != 0) {
                    for (i = 0; i < g_BattleActorStates[actor].animFrames; i++) {
                        BattleReadUnitAnimFrame(actor, anims, data);
                    }
                }
                work->run = 0;
                break;
            case ANIM_OP_RESUME_ANIM_CAMERA:
                BattleDetachedRegister(BattleClearEffectAndFlag);
                g_BattleModels[actor].nextAnimId = READ_U8();
                g_BattleModels[actor].animInProgress = 0;
                g_BattleWeaponModels[actor].animInProgress = 0;
                if (g_BattleActorStates[actor].animFrames != 0) {
                    for (i = 0; i < g_BattleActorStates[actor].animFrames; i++) {
                        BattleReadUnitAnimFrame(actor, anims, data);
                    }
                }
                work->run = 0;
                break;
            case ANIM_OP_NOT_SMALL_END:
            case ANIM_OP_LABEL:
            case ANIM_OP_NOP:
                break;
            default:
                g_BattleModels[actor].nextAnimId = work->op;
                g_BattleModels[actor].animInProgress = 0;
                g_BattleActorStates[actor].animFrames = 0;
                g_BattleWeaponModels[actor].animInProgress = 0;
                work->run = 0;
                break;
            }
        }
    }
    if (!(g_BattleActorStates[actor].flags & 2)) {
        g_BattleActorStates[actor].animFrames++;
        if (g_BattleModels[actor].animId != g_BattleIdleAnimIds[actor]) {
            BattleReadUnitAnimFrame(actor, anims, data);
        } else {
            switch (g_BattleActorStates[actor].animSpeed) {
            case 0:
            default:
                BattleReadUnitAnimFrame(actor, anims, data);
                break;
            case ANIM_SPEED_FAST:
                BattleReadUnitAnimFrame(actor, anims, data);
                BattleReadUnitAnimFrame(actor, anims, data);
                break;
            case ANIM_SPEED_SLOW:
                if (g_BattleRenderCounter & 1) {
                    BattleReadUnitAnimFrame(actor, anims, data);
                }
                break;
            case ANIM_SPEED_STOPPED:
                g_BattleModels[actor].animInProgress = 0;
                g_BattleWeaponModels[actor].animInProgress = 0;
                BattleReadUnitAnimFrame(actor, anims, data);
                break;
            }
        }
    }
}
