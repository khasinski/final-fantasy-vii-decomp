//! PSYQ=3.3 CC1=2.6.3 COMM=true
#include "battle/battle_menu.h"
#include <libetc.h>
#include "disc_files.h"

// attackEffectId of the actions that have an effect in this demo, by currentActionId
enum {
    MAGIC_EFFECT_CURE = 0, // CMD_MAGIC
    MAGIC_EFFECT_CURE2 = 1,
    MAGIC_EFFECT_CURE3 = 2,
    MAGIC_EFFECT_FIRE = 37,
    MAGIC_EFFECT_FAIRA = 38,
    MAGIC_EFFECT_BRIZAD = 40,
    MAGIC_EFFECT_BRIZARA = 41,
    MAGIC_EFFECT_THUNDER = 43,
    MAGIC_EFFECT_THUNDERA = 44,
    MAGIC_EFFECT_GRAVIDE = 52,
    LIMIT_EFFECT_BLAVER = 0, // CMD_LIMIT
    LIMIT_EFFECT_KYOGIRI = 2,
    LIMIT_EFFECT_HVSHOT = 13,
    LIMIT_EFFECT_IYASHI = 26,
    ENEMY_EFFECT_THREAT = 7, // CMD_ENEMY_ATTACK
    ENEMY_EFFECT_LASER = 8,
    ENEMY_EFFECT_THUNDER = 14,
    ENEMY_EFFECT_BRIZAD = 15,
    ENEMY_EFFECT_FIRE = 16,
    SUMMON_RIVA = 10, // CMD_SUMMON
};

s32 BattleMovementRegister(void (*callback)(void));
static s16 BattleUnitAnimScriptReadS16(s16 actor, u8* script);
static void BattleResetUnitAnimScript(s16 actor);
static void BattleKnockbackTick(void);
static void BattleModelSlideTick(void);
static void BattleModelHopTick(void);
static void BattleDelayedSoundTick(void);
static void BattleDelayedMagicTick(void);
static void BattleActionNameTick(void);
void BattleSpawnBurstTrail(s32 actor);
void BattleSpawnPillarTrail(s32 actor);
void BattleSpawnGunFire(s32 target, s32 actor, BattleModelSub* bone, s16 depth, s32 delay, s32 count);
void BattleSpawnGunFireAtMuzzle1(s32 target, s32 actor, s32 delay, s32 count);
void BattleSpawnGunFireAtMuzzle2(s32 target, s32 actor, s32 delay, s32 count);
void BattleSpawnGunFireAtWeapon(s32 target, s32 actor);
s32 BattleModelReadAnimStream(BattleModelSub* bones, s32 streamPos, s16 numBones, u8* stream);
s32 BattleModelReadPackedAnimStream(BattleModelSub* bones, s32 streamPos, s16 numBones, u8* stream);
void BattleMagicCure(s32 targetMask, s32 callbackArg);
void BattleItemHiPotion(s32 targetMask, s32 callbackArg);
void BattleMagicCura(s32 targetMask, s32 callbackArg);
void BattleItemEther(s32 targetMask, s32 callbackArg);
void BattleSpawnHitSprite(s32 actor, s32 type, s32 scale);

u8 g_BattleCameraFocusSlot;
BattleWeaponModel g_BattleWeaponModels[NUM_BATTLE_ACTOR];
short g_BattleEffectCursor;
s16 g_BattleCurrentTargetMask;
u8 g_BattleActingSlot;
s16 g_BattleMovementCursor;
s16 g_BattleDetachedCursor;
BattleMovementSlot g_BattleMovementSlots[9];
BattleEffectSlot g_BattleEffectSlots[100];
s32 g_BattleMagicFiles[28] = {
    DISC_FILE(MAGIC_FIRE_BIN),
    DISC_FILE(MAGIC_FAIRA_BIN),
    DISC_FILE(MAGIC_THUNDER_BIN),
    DISC_FILE(MAGIC_THUNDERA_BIN),
    DISC_FILE(MAGIC_BRIZAD_BIN),
    DISC_FILE(MAGIC_BRIZARA_BIN),
    DISC_FILE(MAGIC_GRAVIDE_BIN),
    DISC_FILE(MAGIC_IYASHI_BIN),
    DISC_FILE(MAGIC_BLAVER_BIN),
    DISC_FILE(MAGIC_KYOGIRI_BIN),
    DISC_FILE(MAGIC_HVSHOT_BIN),
    DISC_FILE(MAGIC_RIVA_BIN),
    DISC_FILE(MAGIC_THREAT_BIN),
    DISC_FILE(MAGIC_LASER_BIN),
};
short g_BattleHopHeights[3][8] = {
    {-1000, -2000, 2000, 1000},
    {-100, -100, -100, -50, 50, 100, 100, 100},
    {-1000, -2000, 2000, 1000},
};

void BattleGetModelBoneNumAndInitBones(s16* count, u8* data, s16 actor) {
    g_BattleModels[actor].bones[0].trans.vx = g_BattleModels[actor].bones[0].trans.vy =
        g_BattleModels[actor].bones[0].trans.vz = 0;
    *count = *(u16*)data + 1;
    data += 4;
    for (SCRATCH_S32(0) = 0; SCRATCH_S32(0) < *count; SCRATCH_S32(0)++) {
        g_BattleModels[actor].boneFlags[SCRATCH_S32(0)] = 0;
        if (BONE_ENTRIES(data)[SCRATCH_S32(0)].modelOffset != 0) {
            if (BONE_ENTRIES(data)[SCRATCH_S32(0)].modelOffset < 0) {
                g_BattleModels[actor].boneFlags[SCRATCH_S32(0)] = MODEL_MIRROR_X;
                g_BattleModels[actor].boneModels[SCRATCH_S32(0)] =
                    (s32*)(data + ((BONE_ENTRIES(data)[SCRATCH_S32(0)].modelOffset & MODEL_OFFSET_MASK) - 4));
            } else {
                g_BattleModels[actor].boneModels[SCRATCH_S32(0)] =
                    (s32*)(data + (BONE_ENTRIES(data)[SCRATCH_S32(0)].modelOffset - 4));
            }
        } else {
            g_BattleModels[actor].boneModels[SCRATCH_S32(0)] = NULL;
        }
        if (SCRATCH_S32(0) != 0) {
            BattleBoneSetParentMatrix(
                &g_BattleModels[actor].bones[BONE_ENTRIES(data)[SCRATCH_S32(0)].parent].m,
                &g_BattleModels[actor].bones[SCRATCH_S32(0)]);
            g_BattleModels[actor].bones[SCRATCH_S32(0)].trans.vx =
                g_BattleModels[actor].bones[SCRATCH_S32(0)].trans.vy = 0;
            g_BattleModels[actor].bones[SCRATCH_S32(0)].trans.vz =
                BONE_ENTRIES(data)[BONE_ENTRIES(data)[SCRATCH_S32(0)].parent].z;
        }
    }
}

void BattleGetWeaponBoneNumAndInitBones(count, data, actor)
s16* count;
u8* data;
s16 actor;
{
    g_BattleWeaponModels[actor].bones[0].trans.vx = g_BattleWeaponModels[actor].bones[0].trans.vy =
        g_BattleWeaponModels[actor].bones[0].trans.vz = 0;
    *count = *(u16*)data + 1;
    data += 4;
    for (SCRATCH_S32(0) = 0; SCRATCH_S32(0) < *count; SCRATCH_S32(0)++) {
        g_BattleWeaponModels[actor].boneFlags[SCRATCH_S32(0)] = 0;
        if (BONE_ENTRIES(data)[SCRATCH_S32(0)].modelOffset != 0) {
            if (BONE_ENTRIES(data)[SCRATCH_S32(0)].modelOffset < 0) {
                g_BattleWeaponModels[actor].boneFlags[SCRATCH_S32(0)] = MODEL_MIRROR_X;
                g_BattleWeaponModels[actor].boneModels[SCRATCH_S32(0)] =
                    (s32*)(data + ((BONE_ENTRIES(data)[SCRATCH_S32(0)].modelOffset & MODEL_OFFSET_MASK) - 4));
            } else {
                g_BattleWeaponModels[actor].boneModels[SCRATCH_S32(0)] =
                    (s32*)(data + (BONE_ENTRIES(data)[SCRATCH_S32(0)].modelOffset - 4));
            }
        } else {
            g_BattleWeaponModels[actor].boneModels[SCRATCH_S32(0)] = NULL;
        }
        if (SCRATCH_S32(0) != 0) {
            BattleBoneSetParentMatrix(&g_BattleWeaponModels[actor].bones[BONE_ENTRIES(data)[SCRATCH_S32(0)].parent].m,
                                      &g_BattleWeaponModels[actor].bones[SCRATCH_S32(0)]);
            g_BattleWeaponModels[actor].bones[SCRATCH_S32(0)].trans.vx =
                g_BattleWeaponModels[actor].bones[SCRATCH_S32(0)].trans.vy = 0;
            g_BattleWeaponModels[actor].bones[SCRATCH_S32(0)].trans.vz =
                BONE_ENTRIES(data)[BONE_ENTRIES(data)[SCRATCH_S32(0)].parent].z;
        }
    }
}

static s32 BattleModelReadAnimFrame(s16 actor, s16 numBones, u8* anim) {
    if (actor == EFFECT_MODEL_SLOT) {
        g_BattleModels[EFFECT_MODEL_SLOT].animBitPos =
            BattleModelReadPackedAnimStream(g_BattleModels[EFFECT_MODEL_SLOT].bones,
                                            g_BattleModels[EFFECT_MODEL_SLOT].animBitPos, numBones, anim);
    } else {
        g_BattleModels[actor].animBitPos = BattleModelReadAnimStream(
            g_BattleModels[actor].bones, g_BattleModels[actor].animBitPos, numBones, anim);
    }
    return g_BattleModels[actor].animBitPos == 0;
}

static void BattleWeaponReadAnimFrame(s16 actor, s16 numBones, u8* anim) {
    g_BattleWeaponModels[actor].animBitPos = BattleModelReadAnimStream(
        g_BattleWeaponModels[actor].bones, g_BattleWeaponModels[actor].animBitPos, numBones, anim);
}

#define READ_U8() (work->script[g_BattleModels[actor].scriptPc++])

#define READ_S16() BattleUnitAnimScriptReadS16(actor, work->script)

#define LOAD_MAGIC(file)                                                                                               \
    SystemLoadFileBySector(g_BattleMagicFiles[(file) * 2 + FILE_SECTOR], g_BattleMagicFiles[(file) * 2 + FILE_SIZE],   \
                           BATTLE_LOAD_BUFFER, NULL)

// Reads the next frame of a unit's animation. Once the animation is over, its script runs first, up to the next
// animation. While the script waits (ANIM_OP_WAIT) no frame is read: the unit keeps its pose.
void BattleExecuteUnitAnimScript(actor, scripts, anims, data)
s16 actor;
u8** scripts;
s32* anims;
u8* data;
{
    AnimScriptWork* work = (AnimScriptWork*)getScratchAddr(8);
    s32 radius;
    s32 targetRadius;

    work->run = 1;
    work->script = scripts[g_BattleModels[actor].animId];
    if (g_BattleModels[actor].animControlFlags & ANIM_CTRL_RESTART) {
        BattleResetUnitAnimScript(actor);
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
                        g_BattleWeaponModels[actor].animBitPos = 0;
                        g_BattleModels[actor].animBitPos = 0;
                        g_BattleModels[actor].scriptWaitFrames = 0;
                        g_BattleModels[actor].animClipId = work->script[0];
                        if (actor < START_ENEMY) {
                            g_BattleModels[actor].animId = g_BattleIdleAnimIds[actor];
                            work->script = scripts[g_BattleModels[actor].animId];
                            BattleResetUnitAnimScript(actor);
                        }
                    }
                }
                break;
            case ANIM_OP_SET_POSITION:
                g_BattleModels[actor].rootTrans.vx = READ_S16();
                g_BattleModels[actor].rootTrans.vy = READ_S16();
                g_BattleModels[actor].rootTrans.vz = READ_S16();
                break;
            case ANIM_OP_FACE_ENEMY:
                g_BattleModels[g_BattleActingSlot].rootRot.vy = 0;
                break;
            case ANIM_OP_SET_HOME:
                g_BattleHomePositions[g_BattleActingSlot].vx = g_BattleModels[g_BattleActingSlot].rootTrans.vx;
                g_BattleHomePositions[g_BattleActingSlot].vz = g_BattleModels[g_BattleActingSlot].rootTrans.vz;
                break;
            case ANIM_OP_FACE_TARGET:
                if (g_BattleMultiTarget != 0) {
                    g_BattleModels[actor].rootRot.vy = g_BattleModels[actor].defaultRotY;
                } else if (g_BattleActingSlot != g_BattleCameraFocusSlot) {
                    g_BattleModels[actor].rootRot.vy =
                        ratan2(
                            g_BattleModels[g_BattleCameraFocusSlot].rootTrans.vx - g_BattleModels[actor].rootTrans.vx,
                            g_BattleModels[g_BattleCameraFocusSlot].rootTrans.vz - g_BattleModels[actor].rootTrans.vz) +
                        0x800;
                    g_BattleModels[g_BattleCameraFocusSlot].rootRot.vy = ratan2(
                        g_BattleModels[g_BattleCameraFocusSlot].rootTrans.vx - g_BattleModels[actor].rootTrans.vx,
                        g_BattleModels[g_BattleCameraFocusSlot].rootTrans.vz - g_BattleModels[actor].rootTrans.vz);
                }
                break;
            case ANIM_OP_WARP_TO_TARGET:
                work->angle = 0x800 - g_BattleModels[g_BattleCameraFocusSlot].rootRot.vy;
                work->a1.spacing = MODEL_RADIUS(actor) + MODEL_RADIUS(g_BattleCameraFocusSlot);
                g_BattleModels[actor].rootTrans.vx =
                    g_BattleModels[g_BattleCameraFocusSlot].rootTrans.vx - rsin(work->angle) * work->a1.spacing / 4096;
                g_BattleModels[actor].rootTrans.vz =
                    g_BattleModels[g_BattleCameraFocusSlot].rootTrans.vz + rcos(work->angle) * work->a1.spacing / 4096;
                g_BattleModels[actor].rootTrans.vy = g_BattleModels[g_BattleCameraFocusSlot].rootTrans.vy;
                break;
            case ANIM_OP_APPROACH_SHORT:
                work->frames = READ_U8();
                work->angle = 0x800 - g_BattleModels[g_BattleCameraFocusSlot].rootRot.vy;
                radius = MODEL_RADIUS(actor);
                targetRadius = MODEL_RADIUS(g_BattleCameraFocusSlot) + 1200;
                work->a1.spacing = radius + targetRadius;
                work->a2.targetX =
                    g_BattleModels[g_BattleCameraFocusSlot].rootTrans.vx - rsin(work->angle) * work->a1.spacing / 4096;
                work->a3.targetZ =
                    g_BattleModels[g_BattleCameraFocusSlot].rootTrans.vz + rcos(work->angle) * work->a1.spacing / 4096;
                work->slot = BattleMovementRegister(BattleModelSlideTick);
                g_BattleMovementSlots[work->slot].move.actor = actor;
                g_BattleMovementSlots[work->slot].move.target = g_BattleCameraFocusSlot;
                if (g_BattleCameraFocusSlot == actor) {
                    g_BattleMovementSlots[work->slot].move.stepX = 0;
                    g_BattleMovementSlots[work->slot].move.stepZ = 0;
                } else {
                    g_BattleMovementSlots[work->slot].move.stepX =
                        (work->a2.targetX - g_BattleModels[actor].rootTrans.vx) / work->frames;
                    g_BattleMovementSlots[work->slot].move.stepZ =
                        (work->a3.targetZ - g_BattleModels[actor].rootTrans.vz) / work->frames;
                }
                g_BattleMovementSlots[work->slot].move.framesLeft = work->frames;
                break;
            case ANIM_OP_APPROACH_TARGET:
                work->frames = READ_U8();
                work->angle = 0x800 - g_BattleModels[g_BattleCameraFocusSlot].rootRot.vy;
                work->a1.spacing = MODEL_RADIUS(actor) + MODEL_RADIUS(g_BattleCameraFocusSlot);
                work->a2.targetX =
                    g_BattleModels[g_BattleCameraFocusSlot].rootTrans.vx - rsin(work->angle) * work->a1.spacing / 4096;
                work->a3.targetZ =
                    g_BattleModels[g_BattleCameraFocusSlot].rootTrans.vz + rcos(work->angle) * work->a1.spacing / 4096;
                work->slot = BattleMovementRegister(BattleModelSlideTick);
                g_BattleMovementSlots[work->slot].move.actor = actor;
                g_BattleMovementSlots[work->slot].move.target = g_BattleCameraFocusSlot;
                g_BattleMovementSlots[work->slot].move.stepX =
                    (work->a2.targetX - g_BattleModels[actor].rootTrans.vx) / work->frames;
                g_BattleMovementSlots[work->slot].move.stepZ =
                    (work->a3.targetZ - g_BattleModels[actor].rootTrans.vz) / work->frames;
                g_BattleMovementSlots[work->slot].move.framesLeft = work->frames;
                break;
            case ANIM_OP_HOP_TO_TARGET:
                SCRATCH_S32(0) = READ_U8();
                if (SCRATCH_S32(0) == 0) {
                    work->frames = 4;
                } else if (SCRATCH_S32(0) == 1) {
                    work->frames = 8;
                }
                work->angle = 0x800 - g_BattleModels[g_BattleCameraFocusSlot].rootRot.vy;
                work->a1.spacing = MODEL_RADIUS(actor) + MODEL_RADIUS(g_BattleCameraFocusSlot);
                work->a2.targetX =
                    g_BattleModels[g_BattleCameraFocusSlot].rootTrans.vx - rsin(work->angle) * work->a1.spacing / 4096;
                work->a3.targetZ =
                    g_BattleModels[g_BattleCameraFocusSlot].rootTrans.vz + rcos(work->angle) * work->a1.spacing / 4096;
                work->slot = BattleMovementRegister(BattleModelHopTick);
                g_BattleMovementSlots[work->slot].move.hopFrame = 0;
                g_BattleMovementSlots[work->slot].move.actor = actor;
                g_BattleMovementSlots[work->slot].move.target = g_BattleCameraFocusSlot;
                g_BattleMovementSlots[work->slot].move.stepX =
                    (work->a2.targetX - g_BattleModels[actor].rootTrans.vx) / work->frames;
                g_BattleMovementSlots[work->slot].move.stepZ =
                    (work->a3.targetZ - g_BattleModels[actor].rootTrans.vz) / work->frames;
                g_BattleMovementSlots[work->slot].move.hopType = SCRATCH_S32(0);
                g_BattleMovementSlots[work->slot].move.framesLeft = work->frames;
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
            case ANIM_OP_GO_HOME:
                g_BattleModels[actor].rootTrans.vx = g_BattleHomePositions[actor].vx;
                g_BattleModels[actor].rootTrans.vy = g_BattleHomePositions[actor].vy;
                g_BattleModels[actor].rootTrans.vz = g_BattleHomePositions[actor].vz;
                break;
            case ANIM_OP_IMPACT:
                if (g_BattleMultiTarget == 0) {
                    work->angle = BattleEffectRegister(BattleImpactTick);
                    g_BattleEffectSlots[work->angle].impact.framesLeft = READ_U8();
                    g_BattleEffectSlots[work->angle].impact.target = g_BattleCameraFocusSlot;
                    g_BattleEffectSlots[work->angle].impact.damage =
                        g_BattleTargetEffects[g_BattleCameraFocusSlot].damage;
                    g_BattleEffectSlots[work->angle].impact.damageFlags =
                        g_BattleTargetEffects[g_BattleCameraFocusSlot].damageFlags;
                    g_BattleEffectSlots[work->angle].impact.attacker = g_BattleActingSlot;
                    g_BattleEffectSlots[work->angle].impact.sfxId =
                        g_BattleTargetEffects[g_BattleCameraFocusSlot].impactSfxId;
                    g_BattleEffectSlots[work->angle].impact.effectId =
                        g_BattleTargetEffects[g_BattleCameraFocusSlot].impactEffectId;
                    g_BattleEffectSlots[work->angle].impact.impactIndex =
                        g_BattleTargetEffects[g_BattleCameraFocusSlot].impactIndex;
                } else {
                    work->a1.impactParam = READ_U8();
                }
                break;
            case ANIM_OP_DIE_IF_KILLED:
                if (!((g_BattleData.unitPresentMask >> actor) & 1)) {
                    g_AkaoCmd.opcode = AKAO_PLAY_SLOT0;
                    g_AkaoCmd.params[0] = AKAO_PAN_CENTER;
                    g_AkaoCmd.params[1] = SFX_ENEMY_DEATH;
                    AkaoExec();
                    if (!(g_BattleModels[actor].deathType & DEATH_TYPE_BREAK_APART)) {
                        work->slot = BattleEffectRegister(BattleDeathFadeTick);
                        g_BattleEffectSlots[work->slot].death.actor = actor;
                    } else {
                        work->slot = BattleMovementRegister(BattleDeathBreakApartTick);
                        g_BattleMovementSlots[work->slot].death.actor = actor;
                    }
                }
                break;
            case ANIM_OP_STEP_FORWARD:
                SCRATCH_S32(0) = g_BattleModels[actor].rootRot.vy;
                g_BattleModels[actor].rootTrans.vx -= rsin(SCRATCH_S32(0)) * 800 / 4096;
                g_BattleModels[actor].rootTrans.vz -= rcos(SCRATCH_S32(0)) * 800 / 4096;
                break;
            case ANIM_OP_STEP_BACK:
                SCRATCH_S32(0) = g_BattleModels[actor].rootRot.vy + 0x800;
                g_BattleModels[actor].rootTrans.vx -= rsin(SCRATCH_S32(0)) * 800 / 4096;
                g_BattleModels[actor].rootTrans.vz -= rcos(SCRATCH_S32(0)) * 800 / 4096;
                break;
            case ANIM_OP_SOUND_DELAYED:
                SCRATCH_S32(0) = READ_U8();
                SCRATCH_S32(1) = READ_S16();
                work->a1.slot = BattleDetachedRegister(BattleDelayedSoundTick);
                g_BattleDetachedSlots[work->a1.slot].delay.framesLeft = SCRATCH_S32(0);
                g_BattleDetachedSlots[work->a1.slot].delay.param = SCRATCH_S32(1);
                break;
            case ANIM_OP_QUEUED_ANIM:
                g_BattleModels[actor].animClipId = g_BattleModels[actor].hurtAnimId;
                g_BattleModels[actor].animBitPos = 0;
                g_BattleWeaponModels[actor].animBitPos = 0;
                work->run = 0;
                break;
            case ANIM_OP_END_2:
                g_BattleModels[actor].ready = 1;
                g_BattleModels[g_BattleCameraFocusSlot].ready = 1;
                BattleResetUnitAnimScript(actor);
                work->run = 0;
                break;
            case ANIM_OP_END:
                g_BattleModels[actor].ready = 1;
                if (actor < START_ENEMY) {
                    g_BattleModels[actor].animId = g_BattleIdleAnimIds[actor];
                } else {
                    g_BattleModels[actor].animId = ANIM_IDLE;
                }
                work->script = scripts[g_BattleModels[actor].animId];
                BattleResetUnitAnimScript(actor);
                break;
            case ANIM_OP_FINISH_HOLD:
                g_BattleModels[actor].ready = 1;
                g_BattleModels[actor].scriptPc--;
                return;
            case ANIM_OP_SET_MAGIC_EFFECT:
                g_BattleModels[actor].attackEffectId = READ_U8();
                g_BattleModels[actor].currentActionId = CMD_MAGIC;
                break;
            case ANIM_OP_GUN_FIRE_WEAPON:
                BattleSpawnGunFireAtWeapon(g_BattleCameraFocusSlot, g_BattleActingSlot);
                break;
            case ANIM_OP_MUZZLE_DEPTH:
                work->a1.muzzleIndex = READ_U8();
                g_BattleModels[actor].muzzleDepths[work->a1.muzzleIndex] = READ_S16();
                break;
            case ANIM_OP_GUN_FIRE_RIGHT:
                work->a1.delay = READ_U8();
                work->a2.count = READ_U8();
                BattleSpawnGunFireAtMuzzle1(g_BattleCameraFocusSlot, actor, work->a1.delay, work->a2.count);
                break;
            case ANIM_OP_GUN_FIRE_LEFT:
                work->a1.delay = READ_U8();
                work->a2.count = READ_U8();
                BattleSpawnGunFireAtMuzzle2(g_BattleCameraFocusSlot, actor, work->a1.delay, work->a2.count);
                break;
            case ANIM_OP_GUN_FIRE_WEAPON_DEPTH:
                work->a3.depth = READ_S16();
                work->a1.delay = READ_U8();
                work->a2.count = READ_U8();
                BattleSpawnGunFire(g_BattleCameraFocusSlot, actor, g_BattleWeaponModels[actor].bones, work->a3.depth,
                                        work->a1.delay, work->a2.count);
                break;
            case ANIM_OP_FOOT_DUST:
                BattleSpawnFootDust(actor);
                break;
            case ANIM_OP_PILLAR_GROW:
                BattlePlaySoundCentered(SFX_CAST_MAGIC);
                BattleSpawnPillarTrail(g_BattleActingSlot);
                break;
            case ANIM_OP_PILLAR_BURST:
                BattlePlaySoundCentered(SFX_LIMIT_BREAK);
                BattleSpawnBurstTrail(g_BattleActingSlot);
                break;
            case ANIM_OP_FADE_OUT:
                g_BattleModels[0].animControlFlags |= ANIM_CTRL_FADE_OUT;
                g_BattleModels[1].animControlFlags |= ANIM_CTRL_FADE_OUT;
                g_BattleModels[2].animControlFlags |= ANIM_CTRL_FADE_OUT;
                break;
            case ANIM_OP_FADE_IN:
                g_BattleModels[0].animControlFlags |= ANIM_CTRL_FADE_IN;
                g_BattleModels[1].animControlFlags |= ANIM_CTRL_FADE_IN;
                g_BattleModels[2].animControlFlags |= ANIM_CTRL_FADE_IN;
                break;
            case ANIM_OP_LOAD_EFFECT:
                switch (g_BattleModels[actor].currentActionId) {
                case CMD_MAGIC:
                    switch (g_BattleModels[actor].attackEffectId) {
                    case MAGIC_EFFECT_FAIRA:
                        LOAD_MAGIC(MAGIC_FILE_FAIRA);
                        break;
                    case MAGIC_EFFECT_THUNDER:
                        LOAD_MAGIC(MAGIC_FILE_THUNDER);
                        break;
                    case MAGIC_EFFECT_THUNDERA:
                        LOAD_MAGIC(MAGIC_FILE_THUNDERA);
                        break;
                    case MAGIC_EFFECT_BRIZAD:
                        LOAD_MAGIC(MAGIC_FILE_BRIZAD);
                        break;
                    case MAGIC_EFFECT_BRIZARA:
                        LOAD_MAGIC(MAGIC_FILE_BRIZARA);
                        break;
                    case MAGIC_EFFECT_GRAVIDE:
                        LOAD_MAGIC(MAGIC_FILE_GRAVIDE);
                        break;
                    case MAGIC_EFFECT_FIRE:
                        LOAD_MAGIC(MAGIC_FILE_FIRE);
                        break;
                    }
                    break;
                case CMD_SUMMON:
                    switch (g_BattleModels[actor].attackEffectId) {
                    case SUMMON_RIVA:
                        LOAD_MAGIC(MAGIC_FILE_RIVA);
                        break;
                    }
                    break;
                case CMD_LIMIT:
                    switch (g_BattleModels[actor].attackEffectId) {
                    case LIMIT_EFFECT_BLAVER:
                        LOAD_MAGIC(MAGIC_FILE_BLAVER);
                        break;
                    case LIMIT_EFFECT_KYOGIRI:
                        LOAD_MAGIC(MAGIC_FILE_KYOGIRI);
                        break;
                    case LIMIT_EFFECT_HVSHOT:
                        LOAD_MAGIC(MAGIC_FILE_HVSHOT);
                        break;
                    case LIMIT_EFFECT_IYASHI:
                        LOAD_MAGIC(MAGIC_FILE_IYASHI);
                        break;
                    }
                    break;
                case CMD_ENEMY_ATTACK:
                    switch (g_BattleModels[actor].attackEffectId) {
                    case ENEMY_EFFECT_THREAT:
                        LOAD_MAGIC(MAGIC_FILE_THREAT);
                        break;
                    case ENEMY_EFFECT_LASER:
                        LOAD_MAGIC(MAGIC_FILE_LASER);
                        break;
                    case ENEMY_EFFECT_THUNDER:
                        LOAD_MAGIC(MAGIC_FILE_THUNDER);
                        break;
                    case ENEMY_EFFECT_BRIZAD:
                        LOAD_MAGIC(MAGIC_FILE_BRIZAD);
                        break;
                    case ENEMY_EFFECT_FIRE:
                        LOAD_MAGIC(MAGIC_FILE_FIRE);
                        break;
                    }
                    break;
                }
                break;
            case ANIM_OP_RUN_MAGIC_DELAYED:
                work->a1.delay = READ_U8();
                work->a2.slot = BattleDetachedRegister(BattleDelayedMagicTick);
                g_BattleDetachedSlots[work->a2.slot].delay.param = actor;
                g_BattleDetachedSlots[work->a2.slot].delay.framesLeft = work->a1.delay;
                break;
            case ANIM_OP_RUN_MAGIC:
                if (g_BattleCdromBusy == 0) {
                    BattleDispatchModelRunMagic(actor);
                } else {
                    g_BattleModels[actor].scriptPc--;
                    work->run = 0;
                }
                break;
            case ANIM_OP_ACTION_NAME_NOW:
                work->slot = BattleEffectRegister(BattleActionNameTick);
                g_BattleEffectSlots[work->slot].base.framesLeft = 30;
                break;
            case ANIM_OP_RUN_ITEM:
                if (!((g_BattleData.unitPresentMask >> g_BattleCameraFocusSlot) & 1)) {
                    g_BattleModels[g_BattleCameraFocusSlot].ready = 1;
                } else {
                    switch (g_BattleModels[actor].attackEffectId) {
                    case ITEM_POTION:
                        BattleMagicCure(g_BattleCurrentTargetMask, g_BattleActingSlot);
                        break;
                    case ITEM_HI_POTION:
                        BattleItemHiPotion(g_BattleCurrentTargetMask, g_BattleActingSlot);
                        break;
                    case ITEM_ETHER:
                        BattleItemEther(g_BattleCurrentTargetMask, g_BattleActingSlot);
                        break;
                    }
                }
                break;
            case ANIM_OP_NOP:
                break;
            default:
                if ((g_BattleData.stoppedMask >> actor) & 1) {
                    if (actor < START_ENEMY) {
                        if (g_BattleModels[actor].animId == g_BattleIdleAnimIds[actor]) {
                            return;
                        }
                    } else if (g_BattleModels[actor].animId == ANIM_IDLE) {
                        return;
                    }
                }
                g_BattleModels[actor].animClipId = work->op;
                g_BattleModels[actor].animBitPos = 0;
                g_BattleWeaponModels[actor].animBitPos = 0;
                work->run = 0;
                break;
            }
        }
    }
    g_BattleModels[actor].scriptEnabled = BattleModelReadAnimFrame(actor, g_BattleModels[actor].numBones,
                                                                        data + anims[g_BattleModels[actor].animClipId]);
    if (actor < START_ENEMY) {
        BattleWeaponReadAnimFrame(actor, g_BattleWeaponModels[actor].numBones,
                                       data + anims[g_BattleModels[actor].animClipId + PLAYER_WEAPON_ANIMS]);
    } else if (g_BattleModels[actor].deathType & DEATH_TYPE_HAS_WEAPON) {
        BattleWeaponReadAnimFrame(actor, g_BattleWeaponModels[actor].numBones,
                                       data + anims[g_BattleModels[actor].animClipId + ENEMY_WEAPON_ANIMS]);
    }
}

static s16 BattleUnitAnimScriptReadS16(s16 actor, u8* script) {
    u32 low = script[g_BattleModels[actor].scriptPc++];

    return (script[g_BattleModels[actor].scriptPc++] << 8) + low;
}

static void BattleResetUnitAnimScript(s16 actor) {
    g_BattleModels[actor].scriptEnabled = 1;
    g_BattleModels[actor].scriptPc = 0;
    g_BattleModels[actor].scriptWaitFrames = 0;
    g_BattleModels[actor].animControlFlags &= ~ANIM_CTRL_RESTART;
}

// Lands a hit: its flash, damage number, sound, effect and the target's reaction.
void BattleImpactTick(void) {
    s32 slot;
    s32 target;

    if (g_BattlePaused) {
        return;
    }
    if (g_BattleEffectSlots[g_BattleEffectCursor].impact.framesLeft == 0) {
        if (g_BattleEffectSlots[g_BattleEffectCursor].impact.damageFlags & DAMAGE_CRITICAL) {
            slot = BattleMovementRegister(BattleKnockbackTick);
            g_BattleMovementSlots[slot].knockback.actor = g_BattleEffectSlots[g_BattleEffectCursor].impact.target;
            g_BattlePrim = BattleAddScreenFlash(250, 250, 250);
        }
        if (g_BattleEffectSlots[g_BattleEffectCursor].impact.impactIndex != -1) {
            slot = BattleEffectRegister(BattleDamagePopupTick);
            g_BattleEffectSlots[slot].damagePopup.damageFlags =
                g_BattleEffectSlots[g_BattleEffectCursor].impact.damageFlags;
            g_BattleEffectSlots[slot].damagePopup.damage = g_BattleEffectSlots[g_BattleEffectCursor].impact.damage;
            g_BattleEffectSlots[slot].damagePopup.actor = g_BattleEffectSlots[g_BattleEffectCursor].impact.target;
        }
        if (g_BattleEffectSlots[g_BattleEffectCursor].impact.sfxId != -1) {
            if (g_BattleEffectSlots[g_BattleEffectCursor].impact.damage == -1 &&
                g_BattleEffectSlots[g_BattleEffectCursor].impact.attacker >= START_ENEMY) {
                BattlePlaySoundCentered(SFX_SWORD_MISS);
            } else {
                BattlePlaySoundCentered(g_BattleEffectSlots[g_BattleEffectCursor].impact.sfxId);
            }
        }
        if (g_BattleEffectSlots[g_BattleEffectCursor].impact.effectId != -1) {
            if (g_BattleEffectSlots[g_BattleEffectCursor].impact.effectId == 7) {
                BattleSpawnHitSprite(g_BattleCameraFocusSlot, 1, 0x4000);
            } else {
                BattleSpawnHitSprite(g_BattleCameraFocusSlot, g_BattleEffectSlots[g_BattleEffectCursor].impact.effectId,
                                     0x2000);
            }
        }
        if (g_BattleEffectSlots[g_BattleEffectCursor].impact.attacker !=
            g_BattleEffectSlots[g_BattleEffectCursor].impact.target) {
            target = g_BattleEffectSlots[g_BattleEffectCursor].impact.target;
            if ((g_BattleEffectSlots[g_BattleEffectCursor].impact.damageFlags & DAMAGE_HEAL) && target < START_ENEMY) {
                g_BattleModels[target].animId = g_BattleIdleAnimIds[target];
            } else {
                g_BattleModels[target].animId = g_BattleModels[target].hurtAnimId;
            }
            g_BattleModels[g_BattleEffectSlots[g_BattleEffectCursor].impact.target].animControlFlags |=
                ANIM_CTRL_RESTART;
        }
        g_BattleEffectSlots[g_BattleEffectCursor].base.id = -1;
    } else {
        g_BattleEffectSlots[g_BattleEffectCursor].impact.framesLeft--;
    }
}

#define MOVE_TARGET SCRATCH_S32(2)

#define MOVE_ACTOR SCRATCH_S32(3)

// A critical hit throws the unit back, then it returns.
static void BattleKnockbackTick(void) {
    if (g_BattlePaused) {
        return;
    }
    MOVE_ACTOR = g_BattleMovementSlots[g_BattleMovementCursor].knockback.actor;
    if (g_BattleMovementSlots[g_BattleMovementCursor].knockback.state == 0) {
        g_BattleMovementSlots[g_BattleMovementCursor].knockback.framesLeft = 4;
        g_BattleMovementSlots[g_BattleMovementCursor].knockback.state++;
        SCRATCH_S32(0) = g_BattleModels[MOVE_ACTOR].rootRot.vy + 0x800;
        g_BattleMovementSlots[g_BattleMovementCursor].knockback.stepX = rsin(SCRATCH_S32(0)) * 800 / 4096;
        g_BattleMovementSlots[g_BattleMovementCursor].knockback.stepZ = rcos(SCRATCH_S32(0)) * 800 / 4096;
    } else if (g_BattleMovementSlots[g_BattleMovementCursor].knockback.framesLeft == 0) {
        g_BattleMovementSlots[g_BattleMovementCursor].knockback.id = -1;
    } else {
        if (g_BattleMovementSlots[g_BattleMovementCursor].knockback.framesLeft < 3) {
            g_BattleModels[MOVE_ACTOR].rootTrans.vx += g_BattleMovementSlots[g_BattleMovementCursor].knockback.stepX;
            g_BattleModels[MOVE_ACTOR].rootTrans.vz += g_BattleMovementSlots[g_BattleMovementCursor].knockback.stepZ;
        } else {
            g_BattleModels[MOVE_ACTOR].rootTrans.vx -= g_BattleMovementSlots[g_BattleMovementCursor].knockback.stepX;
            g_BattleModels[MOVE_ACTOR].rootTrans.vz -= g_BattleMovementSlots[g_BattleMovementCursor].knockback.stepZ;
        }
        g_BattleMovementSlots[g_BattleMovementCursor].knockback.framesLeft--;
    }
}

static void BattleModelSlideTick(void) {
    s32 target;
    s16 actor;

    if (g_BattlePaused) {
        return;
    }
    if (g_BattleMovementSlots[g_BattleMovementCursor].move.framesLeft == 0) {
        g_BattleMovementSlots[g_BattleMovementCursor].move.id = -1;
        return;
    }
    actor = g_BattleMovementSlots[g_BattleMovementCursor].move.actor;
    target = g_BattleMovementSlots[g_BattleMovementCursor].move.target;
    g_BattleModels[actor].rootTrans.vx += g_BattleMovementSlots[g_BattleMovementCursor].move.stepX;
    g_BattleModels[actor].rootTrans.vz += g_BattleMovementSlots[g_BattleMovementCursor].move.stepZ;
    MOVE_ACTOR = actor;
    MOVE_TARGET = target;
    g_BattleMovementSlots[g_BattleMovementCursor].move.framesLeft =
        g_BattleMovementSlots[g_BattleMovementCursor].move.framesLeft - 1;
}

static void BattleModelHopTick(void) {
    s32 target;
    s16 actor;
    s32 hopType;

    if (g_BattlePaused) {
        return;
    }
    if (g_BattleMovementSlots[g_BattleMovementCursor].move.framesLeft == 0) {
        g_BattleMovementSlots[g_BattleMovementCursor].move.id = -1;
        return;
    }
    actor = g_BattleMovementSlots[g_BattleMovementCursor].move.actor;
    target = g_BattleMovementSlots[g_BattleMovementCursor].move.target;
    hopType = g_BattleMovementSlots[g_BattleMovementCursor].move.hopType;
    MOVE_ACTOR = actor;
    MOVE_TARGET = target;
    SCRATCH_S32(4) = hopType;
    g_BattleModels[actor].rootTrans.vx += g_BattleMovementSlots[g_BattleMovementCursor].move.stepX;
    g_BattleModels[actor].rootTrans.vz += g_BattleMovementSlots[g_BattleMovementCursor].move.stepZ;
    g_BattleModels[actor].rootTrans.vy +=
        g_BattleHopHeights[hopType][g_BattleMovementSlots[g_BattleMovementCursor].move.hopFrame++];
    g_BattleMovementSlots[g_BattleMovementCursor].move.framesLeft--;
}

static void BattleDelayedSoundTick(void) {
    if (g_BattleDetachedSlots[g_BattleDetachedCursor].delay.framesLeft == 0) {
        BattlePlaySoundCentered(g_BattleDetachedSlots[g_BattleDetachedCursor].delay.param);
        g_BattleDetachedSlots[g_BattleDetachedCursor].base.id = -1;
        return;
    }
    g_BattleDetachedSlots[g_BattleDetachedCursor].delay.framesLeft--;
}

static void BattleDelayedMagicTick(void) {
    if (g_BattleDetachedSlots[g_BattleDetachedCursor].delay.framesLeft == 0) {
        if (g_BattleCdromBusy == 0) {
            BattleDispatchModelRunMagic(g_BattleDetachedSlots[g_BattleDetachedCursor].delay.param);
            g_BattleDetachedSlots[g_BattleDetachedCursor].base.id = -1;
        }
    } else {
        g_BattleDetachedSlots[g_BattleDetachedCursor].delay.framesLeft--;
    }
}

// Shows the name of the action until the slot's frames run out.
static void BattleActionNameTick(void) {
    if (g_BattlePaused) {
        return;
    }
    if (g_BattleEffectSlots[g_BattleEffectCursor].base.framesLeft == 0) {
        g_BattleEffectSlots[g_BattleEffectCursor].base.id = -1;
        return;
    }
    BattleBannerDraw(g_CurrentDb->otFront, WIDGET_ACTION_NAME, g_BattleModels[g_BattleActingSlot].currentActionId,
                     g_BattleModels[g_BattleActingSlot].attackEffectId, 1);
    g_BattleEffectSlots[g_BattleEffectCursor].base.framesLeft--;
}

void BattleShowMessageTick(void) {
    if (g_BattlePaused) {
        return;
    }
    if (g_BattleDetachedSlots[g_BattleDetachedCursor].message.framesLeft == 0) {
        g_BattleDetachedSlots[g_BattleDetachedCursor].message.id = -1;
        BattleBannerSetMessage(-1);
        return;
    }
    BattleBannerSetMessage(g_BattleDetachedSlots[g_BattleDetachedCursor].message.stringId);
    g_BattleDetachedSlots[g_BattleDetachedCursor].message.framesLeft--;
}

void BattleDispatchModelRunMagic(u8 actor) {
    BattleFlushInstructionCache();
    switch (g_BattleModels[actor].currentActionId) {
    case CMD_MAGIC:
        switch (g_BattleModels[actor].attackEffectId) {
        case MAGIC_EFFECT_FAIRA:
            MAGIC_Faira(g_BattleCurrentTargetMask, g_BattleActingSlot);
            break;
        case MAGIC_EFFECT_THUNDERA:
            MAGIC_Thundera(g_BattleCurrentTargetMask, g_BattleActingSlot);
            break;
        case MAGIC_EFFECT_BRIZARA:
            MAGIC_Brizara(g_BattleCurrentTargetMask, g_BattleActingSlot);
            break;
        case MAGIC_EFFECT_CURE:
            BattleMagicCure(g_BattleCurrentTargetMask, g_BattleActingSlot);
            break;
        case MAGIC_EFFECT_CURE2:
            BattleItemHiPotion(g_BattleCurrentTargetMask, g_BattleActingSlot);
            break;
        case MAGIC_EFFECT_CURE3:
            BattleMagicCura(g_BattleCurrentTargetMask, g_BattleActingSlot);
            break;
        case MAGIC_EFFECT_GRAVIDE:
            MAGIC_Gravide(g_BattleCurrentTargetMask, g_BattleActingSlot);
            break;
        case MAGIC_EFFECT_THUNDER:
            MAGIC_Thunder(g_BattleCurrentTargetMask, g_BattleActingSlot);
            break;
        case MAGIC_EFFECT_BRIZAD:
            MAGIC_Brizad(g_BattleCurrentTargetMask, g_BattleActingSlot);
            break;
        case MAGIC_EFFECT_FIRE:
            MAGIC_Fire(g_BattleCurrentTargetMask, g_BattleActingSlot);
            break;
        default:
            g_BattleModels[g_BattleCameraFocusSlot].ready = 1;
            break;
        }
        break;
    case CMD_SUMMON:
        if (g_BattleModels[actor].attackEffectId == SUMMON_RIVA) {
            BattleStartSummon();
        }
        break;
    case CMD_LIMIT:
        switch (g_BattleModels[actor].attackEffectId) {
        case LIMIT_EFFECT_BLAVER:
            MAGIC_Blaver(g_BattleCurrentTargetMask, g_BattleActingSlot);
            break;
        case LIMIT_EFFECT_KYOGIRI:
            MAGIC_Kyogiri(g_BattleCurrentTargetMask, g_BattleActingSlot);
            break;
        case LIMIT_EFFECT_HVSHOT:
            MAGIC_Hvshot(g_BattleCurrentTargetMask, g_BattleActingSlot);
            break;
        case LIMIT_EFFECT_IYASHI:
            MAGIC_Iyashi(g_BattleCurrentTargetMask, g_BattleActingSlot);
            break;
        }
        break;
    case CMD_ENEMY_ATTACK:
        switch (g_BattleModels[actor].attackEffectId) {
        case ENEMY_EFFECT_THREAT:
            MAGIC_Threat(g_BattleCurrentTargetMask, g_BattleActingSlot);
            break;
        case ENEMY_EFFECT_LASER:
            MAGIC_Laser(g_BattleCurrentTargetMask, g_BattleActingSlot);
            break;
        case ENEMY_EFFECT_THUNDER:
            MAGIC_Thunder(g_BattleCurrentTargetMask, g_BattleActingSlot);
            break;
        case ENEMY_EFFECT_BRIZAD:
            MAGIC_Brizad(g_BattleCurrentTargetMask, g_BattleActingSlot);
            break;
        case ENEMY_EFFECT_FIRE:
            MAGIC_Fire(g_BattleCurrentTargetMask, g_BattleActingSlot);
            break;
        }
        break;
    }
}
