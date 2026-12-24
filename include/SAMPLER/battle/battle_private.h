#ifndef BATTLE_PRIVATE_H
#define BATTLE_PRIVATE_H

// should be imported only by the BATTLE overlay, not BATINI or similar
#include "battle/battle.h"
#include "magic/magic.h"

#define BATTLE_EVENT_QUEUE_SIZE 32

// Battle timers
// The timer accumulators are fixed-point values: the low *_FRAC_BITS bits are a fraction
// carried to the next update, the rest is whole ticks. Status timers count down one per
// tick. The HP change uses the same split, giving whole HP.
// See the Battle Mechanics FAQ for more details.

// Timer accumulators are double buffered: BattleAdvanceTimers adds into the current set
// from the VSync interrupt, while BattleProcessTimers (BATTLE_Main) flips the index and
// consumes the other set, so an interrupt arriving mid-consume never loses an update.
// volatile: shared with the interrupt handler, so it must be re-read from memory.

// Added to on every VSync by BattleAdvanceTimers.
// Var timers scale with the Battle Speed setting and Haste/Slow, const timers only
// with Haste/Slow, and the global timer only counts down Stop.

// Fractions carried over between BattleProcessTimers calls

// low nibble of a stack entry's header byte; also the width of memory reads/writes

// Kind of a VM stack entry: the high nibble of its header byte

// BattleActionQueueEntry.type
typedef enum {
    QUEUE_ENTRY_END = -1,
    QUEUE_ENTRY_FADE_OUT,
    QUEUE_ENTRY_ACTION,
    QUEUE_ENTRY_MESSAGE, // actorSlot is the message
} BattleQueueEntryType;

// What the model code still has to show
typedef struct {
    s16 actorSlot; // -1 marks the end
    s16 type;      // BattleQueueEntryType
    s16 animId;
    s16 cameraId;
    s16 targetIndex; // first target, in g_BattleQueueTargets
    s16 param;
    u8 attackEffectId;
    u8 actionId; // BattleCommand
} BattleActionQueueEntry;

typedef struct {
    s16 id; // -1 frees the slot
    s16 state;
    s16 framesLeft;
    u8 pad[0x1A];
} BattleSlotHeader;

// A model moving in a straight line or a hop
typedef struct {
    s16 id;
    s16 state;
    s16 framesLeft;
    s16 pad0;
    s16 actor;
    s16 target;
    s16 stepX;
    s16 stepZ;
    s32 hopType; // row of g_BattleHopHeights
    s32 pad1;
    u8 hopFrame;
    u8 pad2[7];
} BattleMoveSlot;

typedef struct {
    s16 id;
    s16 state;
    s16 framesLeft;
    s16 pad0;
    s16 stepX;
    s16 actor;
    s16 stepZ;
    u8 pad1[0x12];
} BattleKnockbackSlot;

typedef struct {
    s16 id;
    s16 state;
    s16 framesLeft;
    s16 pad0[2];
    s16 actor;
    u8 pad1[0x14];
} BattleModelFadeSlot;

typedef struct {
    s16 id;
    s16 state;
    s16 framesLeft;
    s16 pad0;
    s16 actor;
    u8 pad1[0x16];
} BattleDeathSlot;

typedef union {
    BattleSlotHeader base;
    BattleMoveSlot move;
    BattleKnockbackSlot knockback;
    BattleModelFadeSlot modelFade;
    BattleDeathSlot death;
} BattleMovementSlot;

// One effect slot driven by BattleAnimationUpdate, allocated by
// MagicAnimationRegister. Same 0x20 bytes as the detached slots; only the fields
// this pair of functions touches are named.
typedef struct {
    s16 TargetCursor; // bit index into TargetMask; -1 retires the slot
    s16 FrameCounter; // counts up to FrameStep
    s16 TargetMask;
    s16 CallbackArg; // handed to Callback as its second argument
    s16 FrameStep;   // 0 fans out to every target in one frame
    s16 pad0;
    void (*Callback)(s32, s32);
    char pad1[0x10]; // untouched by this pair
} MagicAnimationData;

typedef struct {
    s16 id;
    s16 state;
    s16 framesLeft;
    s16 delayLeft;
    u8 pad[0x18];
} BattleActionNameSlot;

typedef struct {
    s16 id;
    s16 state;
    s16 framesLeft;
    s16 impactIndex; // -1 = no damage number
    s16 target;
    s16 damage;
    s16 attacker;
    s16 damageFlags;
    s32 sfxId;
    s32 effectId; // -1 for none
    u8 pad0;
    u8 targetIndex;
    u8 pad1[6];
} BattleImpactSlot;

typedef struct {
    s16 cursor; // -1 once every target is sent
    s16 frame;
    s16 delay;
    s16 interval;
    s16 targetMask;
    u8 pad[0x16];
} BattleTargetEventSlot;

// Sends one impact event after a delay
typedef struct {
    s16 delay; // -1 frees the slot
    s16 frame;
    s16 target;
    u8 pad[0x1A];
} BattleDelayedImpactSlot;

// Brightness of the full-screen fade, 16.16 fixed point
typedef struct {
    s16 id;
    s16 state;
    s32 level;
    s32 step;
    u8 pad[0x14];
} BattleScreenRampSlot;

// Glitter of the healing spells and items: a particle, or the task that scatters them over an actor
typedef struct {
    s16 id;
    s16 frame;
    SVECTOR pos;
    u8 pad0;
    u8 v; // row of the texture
    u16 clut;
    s16 scale;
    s16 actor;
    s16 part;
    u8 pad1[0xA];
} BattleGlitterSlot;

typedef struct {
    s16 id;
    s16 frame;
    SVECTOR pos;
    s16 actor;
    u8 pad[0xE];
    void (*spawnCallback)(void);
} BattlePillarSlot;

typedef struct {
    s16 flags;
    s16 frame;
    SVECTOR pos;
    s8* script;
    s16 pad0;
    s16 scale;
    u8 pad1[4];
    s16 depthBias;
    u8 pad2[6];
} BattleKeyframeEffectSlot;

typedef struct {
    s16 flags;
    s16 frame;
    SVECTOR pos;
    u8 pad0[6];
    s16 scale;
    s16 offsetX;
    s16 offsetY;
    s16 depthBias;
    s16 clutBias;
    u8 pad1[4];
} BattleKeyframeParticleSlot;

typedef struct {
    s16 id; // BattleEffectDustClouds keeps its actor here
    s16 frame;
    SVECTOR pos;
    s16 delay;
    s16 scaleX;
    s16 scaleY;
    s16 actor;
    u8 pad[0xC];
} BattleSparkleSlot;

typedef struct {
    s16 dark; // -1 frees the slot
    s16 state;
    s16 pad0;
    s16 pad1;
    SVECTOR pos;
    u8 pad2[0x10];
} BattleGroundGlowSlot;

typedef struct {
    s16 bounces;
    s16 pad0;
    s16 pad1;
    s16 actor;
    SVECTOR pos;
    SVECTOR velocity;
    s16 facing;
    u8 pad2[6];
} BattleBounceParticle;

typedef struct {
    s16 id;
    s16 state;
    s16 framesLeft;
    s16 argument; // the sound to play or the actor
    s16 actor;
    u8 pad[0x16];
} BattleDelaySlot;

typedef struct {
    s16 id;
    s16 state;
    s16 framesLeft;
    s16 pad0;
    s16 stringId;
    u8 pad1[0x16];
} BattleMessageSlot;

typedef struct {
    s16 id;
    s16 state;
    s16 framesLeft;
    u8 pad[0x1A];
} BattleFadeSlot;

typedef struct {
    s16 id;
    s16 state;
    s16 framesLeft;
    s16 pad0;
    s16 lowerY;
    s16 upperY;
    u8 pad1[0x14];
} BattleBandsSlot;

typedef struct {
    s16 id;
    s16 scaleStep;
    s16 framesLeft;
    s16 actor;
    u8 pad[0x18];
} BattleModelScaleSlot;

typedef struct {
    s16 id;
    s16 state;
    s16 framesLeft;
    s16 pad0;
    s16 colorStep;
    u8 pad1[0x16];
} BattleScreenFadeSlot;

typedef struct {
    s16 id;
    s16 pillarType;
    s16 soundId;
    u8 pad[0x1A];
} BattlePillarStartSlot;

typedef struct {
    s16 id;
    u8 pad0[6];
    s16 actor;
    u8 pad1[0xA];
    s32 iconId;
    u8 pad2[8];
} BattleFacingFlipSlot;

typedef struct {
    s16 id;
    s16 scriptId;
    s16 framesLeft;
    s16 actor;
    u8 pad0[8];
    u8* script;
    s32 pad1;
    u8 scriptPos;
    u8 pad2[7];
} BattleTextureScriptSlot;

typedef struct {
    s16 id;
    s16 state;
    u8 pad[0x1C];
} BattleDetachedHeader;

typedef struct {
    s16 id;
    s16 state;
    s16 framesLeft;
    s16 screenX;
    s16 screenY;
    s16 baseY;
    s16 frame;
    s16 damage;
    s32 actor;
    s32 damageFlags;
    s32 height; // of the number above the model's origin
    u8 pad[4];
} BattleDamagePopupSlot;

typedef struct {
    s16 id;
    s16 state;
    s16 framesLeft;
    s16 pad0;
    s16 actor;
    s16 baseZ;
    u8 pad1[0x14];
} BattleModelShakeSlot;

typedef struct {
    s16 id;
    s16 state;
    s16 framesLeft;
    s16 pad0;
    s16 impactIndex;
    s16 targetIndex;
    u8 pad1[0x14];
} BattleDelayedCleanupSlot;

typedef struct {
    s16 id;
    s16 frame;
    s32 matrix;
    s32 last;
    s32 color;
    u8* colorStep;
    s16 length;
    s16 duration;
    u8 pad[8];
} BattleBlinkSlot;

typedef struct {
    s16 id;
    s16 frame;
    s32* model;
    s16 actor;
    u8 pad[0x16];
} BattleActorFlashSlot;

typedef struct {
    s16 id;
    s16 elapsed;
    s16 target;
    s16 actor;
    s16 delay;
    s16 count;
    u8 pad[0xE];
    s16 depth;
    void* matrix;
} BattleGunFireSlot;

typedef struct {
    s16 id;
    s16 frame;
    SVECTOR pos;
    SpriteAnim* anim;
    s16 actor;
    s16 scale; // number of frames in a burst's own slot
    s16 depthBias;
    u8 pad[0xA];
} BattleHitSpriteSlot;

typedef union {
    BattleDetachedHeader base;
    BattleDamagePopupSlot damagePopup;
    BattleModelShakeSlot modelShake;
    BattleDelayedCleanupSlot delayedCleanup;
    BattleBlinkSlot blink;
    BattleActorFlashSlot actorFlash;
    BattleGunFireSlot gunFire;
    BattlePillarSlot pillar;
    BattleHitSpriteSlot hitSprite;
    BattleKeyframeEffectSlot keyframeEffect;
    BattleKeyframeParticleSlot keyframeParticle;
    BattleSparkleSlot sparkle;
    BattleGroundGlowSlot groundGlow;
    BattleBounceParticle bounceParticle;
    BattleDelaySlot delay;
    BattleMessageSlot message;
    BattleModelFadeSlot limitGlow;
    BattleFadeSlot fade;
    BattleBandsSlot bands;
    BattleModelScaleSlot modelScale;
    BattleScreenFadeSlot screenFade;
    BattlePillarStartSlot pillarStart;
    BattleFacingFlipSlot facingFlip;
    BattleTextureScriptSlot textureScript;
} BattleDetachedSlot;

typedef union {
    BattleSlotHeader base;
    BattleDeathSlot death;
    BattleDamagePopupSlot damagePopup;
    BattleScreenFadeSlot screenFade;
    BattleFadeSlot fade;
    MagicAnimationData magicAnimation;
    BattleActionNameSlot actionName;
    BattleImpactSlot impact;
    BattleTargetEventSlot targetEvent;
    BattleDelayedImpactSlot delayedImpact;
    BattleScreenRampSlot screenRamp;
    BattleGlitterSlot glitter;
    BattleModelScaleSlot modelScale;
} BattleEffectSlot;

typedef struct {
    short vx, vy, vz;
} ShortVectorXYZ;

typedef struct {
    s16 parent;
    s16 height;
} BattleModelBone;

typedef struct {
    s32 boneOffset; // from data
    u8 data[1];
} BattleModelBones;

// A picture cut into tiles, with its place in a hierarchy of moving objects
typedef struct BattleTileSheet {
    struct BattleTileSheet* parent;
    struct BattleTileSheet* child;
    MATRIX m;
    VECTOR scale;
    SVECTOR rot;
    SVECTOR pos;
    s16 width;
    s16 height;
    s16 cols; // of the vertices: one more than there are tiles
    s16 rows;
    s16 tileW;
    s16 tileH;
    u16 clut;
    u16 tpage;
} BattleTileSheet;

// XYZ coordinates followed by three unknown values.

typedef enum {
    CMD_NONE = 0x00,
    CMD_ATTACK = 0x01,
    CMD_MAGIC = 0x02,
    CMD_SUMMON = 0x03,
    CMD_ITEM = 0x04,
    CMD_ENEMY_SKILL = 0x05,
    CMD_DEFEND = 0x12,
    CMD_CHANGE = 0x13, // moves between the front and the back row
    CMD_LIMIT = 0x14,  // takes the place of CMD_ATTACK while a limit is ready
    CMD_ENEMY_ATTACK = 0x15,
} BattleCommand;

// Menus refreshed on demand by BattleRefreshMenu
typedef enum {
    MENU_LIST_COMMAND,
    MENU_LIST_MAGIC,
    MENU_LIST_SUMMON,
    MENU_LIST_ENEMY_SKILL,
} BattleMenuList;

// BattleTurnWork.menuListFlags: lower nibble is used as "refresh"
// flags, while the upper nibble is used as "disabled" flags
typedef enum {
    MENU_LIST_DIRTY_COMMAND = 1 << MENU_LIST_COMMAND,
    MENU_LIST_DIRTY_MAGIC = 1 << MENU_LIST_MAGIC,
    MENU_LIST_DIRTY_SUMMON = 1 << MENU_LIST_SUMMON,
    MENU_LIST_DIRTY_ENEMY_SKILL = 1 << MENU_LIST_ENEMY_SKILL,
    MENU_LIST_DISABLED_COMMAND = 0x10 << MENU_LIST_COMMAND, // unused
    MENU_LIST_DISABLED_MAGIC = 0x10 << MENU_LIST_MAGIC,
    MENU_LIST_DISABLED_SUMMON = 0x10 << MENU_LIST_SUMMON,
    MENU_LIST_DISABLED_ENEMY_SKILL = 0x10 << MENU_LIST_ENEMY_SKILL,
} BattleMenuListFlags;

typedef void (*BattleFormula)(void);

// hit formulas, indexed by g_BattleHitFormulaOpcodeStream opcodes

// damage formulas, indexed by g_CurrentAction->dmgFormulaId

// A colour and how far things fade to it
typedef struct {
    CVECTOR color;
    s16 level; // 0x1000: all the way
} ColorFade;

extern short g_BattleHopHeights[3][8];

extern BattleSpriteDesc g_BattleSparkleSprite;
extern MATRIX g_BattleSparkleMatrix;
extern BattleSpriteDesc g_BattleDustSprite;
extern MATRIX g_BattleBillboardMatrix;
extern s32 g_BattleEventWriteIndex;
extern s32 g_BattleEventReadIndex;
extern BattleScreenRampSlot* g_BattleScreenRamp;
extern s32 g_BattleBurstModel[];
extern s32 g_BattlePillarModel[];
extern MATRIX g_BattleBurstMatrix;
extern MATRIX g_BattlePillarGrowMatrix;
extern s32 g_BattleShellCasingModel[];
extern s32 g_BattleMuzzleFlashModel[];
extern SVECTOR g_BattleGroundGlowVertex0;
extern SVECTOR g_BattleGroundGlowVertex1;
extern SVECTOR g_BattleGroundGlowVertex2;
extern SVECTOR g_BattleGroundGlowVertex3;
extern MATRIX g_BattleGroundGlowMatrix;
extern SVECTOR g_BattleGroundGlowRot;
extern MATRIX g_BattleMuzzleFlashMatrix;
extern u8 g_BattleGlitterFrameU[9]; // texture column of each frame
extern u16 g_BattleGlitterCluts[5];
extern SpriteAnim* g_BattleHitSpriteAnims[6];

extern u16 g_BattleMenuLimitReadyMask; // btlmenu_limitReadyMask
extern s32 g_BattleEventLogCount;
extern u8 g_BattleVsyncMode;
extern s16 g_BattleBannerActive;

extern s16 g_BattleBannerMessageId;
extern s32 g_TargetCursorDrawn;

extern s16 g_AtbBarPulseColor;
extern s16 g_AtbBarPulseValue;
extern s16 g_ActiveCharsHPMPInited;

// write cursor into the shared script buffer
// slot cursor, wraps at 0x40

extern s16 g_BattleMenuModalWidgetId; // btlmenu_activeWindowId

// Frame count since the battle started, incremented once per BattleUpdateRender call
// polled by a tight wait loop

extern s32 g_BattleIncomingItemWriteIdx;
// ring buffer, see BattleReleaseUnitReservedItems

typedef struct {
    s16 unitSlot;
    s16 itemId;
} BattleReservedItem;

// Queues of BattleQueueEvent and what they can hold
typedef enum {
    EVENT_QUEUE_VSYNC,
    EVENT_QUEUE_FRAME,
    NUM_EVENT_QUEUES,
} BattleEventQueue;

typedef enum {
    VSYNC_EVENT_DIED,
    VSYNC_EVENT_RESET_LIMIT = 2,
} BattleVSyncEvent;

typedef enum {
    FRAME_EVENT_ACTION_QUEUED,
} BattleFrameEvent;

typedef struct {
    u8 unitSlot; // 0xFF marks a free entry
    u8 callbackId;
    u16 param;
} BattleCallbackEvent;

extern u8 g_BattleWidgetState[];

// btlmenu_cursorMemory

typedef struct {
    s16 modelIndex; // into g_BattleModelFiles
    ShortVectorXYZ position;
} BattleEnemyModelMapping;

typedef struct {
    u8 count;
    s32 modelIds[NUM_ENEMY_TYPES];
    u8 enemyCount;
    BattleEnemyModelMapping enemies[NUM_ENEMY];
} BattleEnemyModelFiles;
extern BattleEnemyModelFiles g_BattleEnemyModelFiles;

#define NUM_PLAYER_ANIM_SCRIPTS 64
#define NUM_ENEMY_ANIM_SCRIPTS 8
#define ENEMY_MODEL_FILE NUM_PARTY // first enemy file in g_BattleModelFiles
#define MODEL_FILE_SIZE 0xF14C

// Start of a model file's settings. Offsets are from the start of the file, or
// of the settings, and turned into pointers once the file is loaded.
typedef struct {
    s16 modelId;
    u8 deathType;
    u8 pad;
    u8* animScripts[NUM_PLAYER_ANIM_SCRIPTS];
    u16 collisionRadius;
    u16 settings[2];
    u8 boneIndices[16];
} BattlePlayerModelSettings;

typedef struct {
    s16 modelId;
    u8 deathType;
    u8 pad;
    u8* animScripts[NUM_ENEMY_ANIM_SCRIPTS];
    u16 collisionRadius;
    u16 settings[3];
    u8 boneIndices[16];
} BattleEnemyModelSettings;

// numOffsets offsets follow the first word: skeleton, settings, animations of
// the body and the weapon, the enemy's weapon and the texture as the last one.
typedef union {
    struct {
        s32 numOffsets;
        s32 skeletonOffset;
        union {
            BattlePlayerModelSettings* player;
            BattleEnemyModelSettings* enemy;
        } settings;
        s32 animations[1];
    } header;
    struct {
        s32 numOffsets;
        s32 offsets[1];
    } table;
    u8 bytes[MODEL_FILE_SIZE];
} BattleModelFile;
extern BattleModelFile g_BattleModelFiles[NUM_PARTY + NUM_ENEMY_TYPES];

typedef union {
    struct {
        s32 numOffsets;
        s32 offsets[1];
    } table;
    u8 bytes[0x80C];
} BattleWeaponFile;
extern BattleWeaponFile g_BattlePlayerWeaponData[NUM_PARTY];

// numOffsets offsets follow the first word: skeleton, settings, animations of
// the body and the weapon, the enemy's weapon and the texture as the last one.

typedef enum {
    BATTLE_PHASE_LOAD_ENEMIES,
    BATTLE_PHASE_WAIT_ENEMIES,
    BATTLE_PHASE_WAIT_PLAYERS,
    BATTLE_PHASE_INTRO,
    BATTLE_PHASE_RUNNING,
    BATTLE_PHASE_ENDED,
    BATTLE_PHASE_INIT_ENEMIES,
} BattlePhase;

// Moves the camera, or its target, to a point. Steps are in 1/16 of a unit.
typedef struct {
    s16 id;
    s16 state;
    s16 framesLeft;
    s16 toX;
    s16 toY;
    s16 toZ;
    s16 fromX;
    s16 fromY;
    s16 fromZ;
    s16 variant;
    s16 stepX;
    s16 stepY;
    s16 stepZ;
    u8 pad[6];
} BattleCameraMoveSlot;

// Keeps the camera, or its target, at an offset from a bone.
typedef struct {
    s16 id;
    s16 state;
    s16 framesLeft;
    s16 z;
    s16 actor;
    s16 bone;
    s16 variant;
    s16 x;
    s32 y;
    u8 pad[0xC];
} BattleCameraFollowSlot;

typedef struct {
    s16 id;
    s16 state;
    s16 framesLeft;
    s16 x;
    s16 y;
    s16 z;
    s16 unit;
    s16 bone;
    s32 listedVariant;
    s32 variant;
    u8 pad[8];
} BattleCameraFollowArgsSlot;

typedef struct {
    s16 id;
    s16 state;
    s16 framesLeft;
    s16 pad0;
    s16 angleStep;
    s16 radius;
    s16 angle;
    s16 radiusStep;
    s16 pad1[4];
    u8 variant;
    u8 pad2[7];
} BattleCameraOrbitSlot;

typedef union {
    BattleSlotHeader base;
    BattleCameraMoveSlot move;
    BattleCameraFollowSlot follow;
    BattleCameraFollowArgsSlot followArgs;
    BattleCameraOrbitSlot orbit;
} BattleCameraSlot;

extern BattleCameraSlot g_BattleCameraSlots[];

extern s16 g_BattleCameraCursor;

enum BattleEffectModelState {
    EFFECT_MODEL_STARTING = 0,
    EFFECT_MODEL_RUNNING = 1,
    EFFECT_MODEL_ENDING = 0xFF,
};
extern u8 g_BattleEffectModelState;

// BattleImpactData.damageFlags
typedef enum {
    DAMAGE_HEAL = 0x1,
    DAMAGE_CRITICAL = 0x2,
} BattleDamageFlags;

typedef struct {
    u16 colors[3][16];
} BattleUnitClut;
extern BattleUnitClut g_BattleUnitCluts[];
extern u16 g_BattleTintedCluts[][3][16];

typedef struct {
    s16 damage; // -1 for a miss
    s16 damageFlags;
    s16 currentHp;
    s16 currentMp;
    s16 impactSfxId;
    s16 impactEffectId;
} BattleImpactData;
extern BattleImpactData g_BattleImpacts[];

extern u8 g_BattlePositionGrid[10][10]; // [z][x], 0xFF where nobody stands

extern void (*g_BattleCameraCallbacks[16])(void);

extern s16 g_BattleCameraCount;

extern s32 g_BattleHpBarValue[10];
extern s32 g_BattleMpBarValue[10];
extern s32 g_BattleHpBarFill[10];

extern s32 g_BattleMpBarFill[10];
typedef struct {
    s16 targetSlot; // -1 ends the targets of an action
    s16 hurtAnimId;
    s16 impactIndex; // in g_BattleImpacts, -1 if no number is shown
    s16 flags;
} BattleQueueTargetEntry;

// Animations of the party, enemies have their own
typedef enum {
    ANIM_IDLE = 0x00,
    ANIM_NEAR_DEATH = 0x17,
    ANIM_DEAD = 0x19,
    ANIM_USE_ITEM = 0x1A,
    ANIM_MOVE_FORWARD = 0x1D,
    ANIM_MOVE_BACK = 0x1E,
    ANIM_CAST = 0x1F,
    ANIM_READY = 0x20, // waits for its queued action
    ANIM_READY_NEAR_DEATH = 0x21,
    ANIM_VICTORY = 0x22,
    ANIM_THROW_ITEM = 0x23,
    ANIM_LIMITS = 0x24, // one for each limit of the character
} BattleAnimId;

typedef enum {
    FORMULA_PHYSICAL,
    FORMULA_MAGICAL,
    FORMULA_MAGICAL_POWER, // the power counts more than the magic of the attacker
    FORMULA_FIXED,
    FORMULA_HALF_HP = 5,
} DamageFormula;

#define ACCURACY_ALWAYS 0xFF
#define ATTACK_ALWAYS_CRITICAL 152
#define STOP_DURATION 675 // in frames
#define ELEMENT_STOP 5    // stops the units it hits

// g_BattleHitFlags, about the hit that is worked out
typedef enum {
    HIT_CRITICAL = 0x1,
    HIT_HEAL = 0x2,
    HIT_MP = 0x4,
    HIT_NO_NUMBER = 0x8,
} BattleHitFlags;

extern BattleActionQueueEntry g_BattleActionQueue[];
extern BattleQueueTargetEntry g_BattleQueueTargets[];
extern s16 g_BattleCurrentUnit; // whose action runs, -1 if none

extern u16 g_BattleVictoryPending;
extern s32 g_BattleMessageId; // message to show next, -1 if none
extern u8 g_BattlePhase;      // BattlePhase
extern u8 g_BattleLoadStep;   // model files loaded so far

extern s32 g_TargetCursorSavedX;
extern s32 g_TargetCursorSavedY;
extern DB g_db[2];

typedef struct {
    s16 parent;
    u16 z;
    s32 modelOffset;
} BattleModelBoneEntry;

extern ShortVectorXYZ g_BattleEffectModelStartPos;

// Where a model is on the screen, for the panning of its sounds and for the cursor
typedef struct {
    s16 x;
    s16 y;
} ModelScreenPos;

extern s16 g_BattleMenuResetPending;
extern u8 g_BattlePrevLimitReadyMask; // btlmenu_prevLimitReadyMask

extern ModelScreenPos g_modelScreenPos[NUM_BATTLE_UNIT];
// +1 per mime action queues, -1 per dispatch; turn counter waits for 0

extern u8 g_BattleCdromBusy;
extern s32 g_BattleEventLog[];
// g_BattleModels[EFFECT_MODEL_SLOT].clutOffset under its own symbol

extern s16 g_BattleMovementCursor;
extern s8 g_BattleLoadVsyncMode;
extern s16 g_BattleDetachedCursor;

extern void (*g_BattleEffectCallbacks[100])(void);

extern BattleMovementSlot g_BattleMovementSlots[9];
extern BattleDetachedSlot g_BattleDetachedSlots[60];
extern u8 g_BattleScreenFadeActive;
extern BattleEffectSlot g_BattleEffectSlots[100];

// suspicious, very likely part of a struct

extern void (*g_BattleMovementCallbacks[9])(void);
extern s16 g_BattleMovementCount;

extern void (*g_BattleDetachedCallbacks[60])(void);
extern s16 g_BattleDetachedCount;

extern u16 g_BattleScreenFadeB;
extern u16 g_BattleScreenFadeG;

extern u16 g_BattleScreenFadeR;

// When BattleApplyActionEffect runs during an action

// BattleCmdScriptDispatch's opcode handlers

/* State of the battle-script VM interpreted by BattleOpcodeCycle. Operands are
   fetched from the script buffer g_BattleScript at `pc` and evaluated on `stack`,
   which grows downwards: a push predecrements `sp` before storing, a pop reads
   at `sp` then postincrements it. Instructions address two operand slots by
   index, hence the [2] arrays. */

// Used for selecting an action with auto-battle units

void BattleTurnOrderPass(void);

// Damage and effect of the current action on each unit
typedef struct {
    s16 damage;
    s16 damageFlags;
    s16 impactSfxId;
    s16 impactEffectId;
    s16 impactIndex;
} BattleTargetEffectSettings;
extern BattleTargetEffectSettings g_BattleTargetEffects[];

typedef union {
    EffectModelHeader header;
    u8 bytes[0xA044];
} BattleStageFile;
extern BattleStageFile g_BattleStage;

typedef struct {
    MATRIX* parent;
    MATRIX matrix;
} BattleMatrixScratch;

enum BattleStageType {
    STAGE_TYPE_MOVING, // a vehicle, the road scrolls past it
    STAGE_TYPE_NORMAL,
    STAGE_TYPE_ELEVATOR,
};

#define BATTLE_END_HANDLED 100

#define LBA_SEFFECT 5366 // BATDAT/SEFFECT.LZS, 37205 bytes

// Drawing primitives of the two frame buffers
#define BATTLE_PRIMS_0 0x80160000
#define BATTLE_PRIMS_1 0x80180000
#define BATTLE_PRIMS_END 0x801A0000

// Files are unpacked here before their parts go to their places
#define BATTLE_LOAD_BUFFER ((u_long*)0x801A0000)

// Added to the CLUT field of every primitive of a model: one line of the video memory
#define CLUT_ROW 64

#define BACK_ROW_DISTANCE 700

// Spare bone at a unit's origin, the cursor and the weapon hang on it
#define CURSOR_BONE 49

#define MODEL_OFFSET_MASK 0x7FFFFFFF // bit 31 of a model offset: a mirrored bone
#define BONE_ENTRIES(data) ((BattleModelBoneEntry*)(data))

#define MODEL_FILE_PART(file, offset) ((void*)((offset) + (u32)&g_BattleModelFiles[file]))
#define MODEL_FILE_TEXTURE(file)                                                                                       \
    MODEL_FILE_PART(file, g_BattleModelFiles[file].table.offsets[g_BattleModelFiles[file].table.numOffsets - 1])

#define STAGE_MODEL(index) (g_BattleStage.bytes + g_BattleStage.header.offsets[index])

// The root matrix, rotation, translation and parent of a model seen as one more bone
#define MODEL_ROOT(model) ((BattleModelSub*)&(model).stageMatrix)

#define SCRATCH_S32(index) (*(s32*)getScratchAddr(index))
#define SCRATCH_VECTOR ((VECTOR*)getScratchAddr(0))
#define MATRIX_SCRATCH ((BattleMatrixScratch*)getScratchAddr(8))

typedef struct {
    u8 running;
    u8 opcode;
    u8 pad[2];
    u8* sequence;
    s16 value;
    s16 angle;
} BattleCameraInterpreterScratch;

// What the camera scripts keep in the scratchpad
typedef struct {
    s32 x;
    s32 y;
    s32 z;
    s32 argument; // actor index or duration
    s32 unit;
    s32 bone;
    s32 variant;
} BattleCameraScratch;

typedef struct {
    CVECTOR in;
    CVECTOR out;
    s16 semiTransBit;
    s32 depth;
} ClutTintScratch;

// Settings part of a summoned creature's file
typedef struct {
    u8* animScripts[NUM_ENEMY_ANIM_SCRIPTS];
    u16 collisionRadius;
    u16 shadowScaleX;
    u16 shadowScaleZ;
    u8 boneIndices[16];
} BattleEffectModelSettings;
extern EffectModel* g_BattleEffectModel;
extern EffectModel g_BattleLeviathanModel;

// Opcodes of the unit animation scripts; anything below them is an animation to play
enum UnitAnimOp {
    ANIM_OP_IDLE = 0xC0,
    ANIM_OP_RUN_MAGIC_DELAYED = 0xD6,
    ANIM_OP_SOUND_DELAYED = 0xD8,
    ANIM_OP_SET_MAGIC_EFFECT = 0xDA,
    ANIM_OP_GUN_FIRE_WEAPON_DEPTH = 0xDB,
    ANIM_OP_MUZZLE_DEPTH = 0xDC,
    ANIM_OP_GUN_FIRE_LEFT = 0xDD,
    ANIM_OP_GUN_FIRE_RIGHT = 0xDE,
    ANIM_OP_IMPACT_EFFECT = 0xDF,
    ANIM_OP_PILLAR_BURST = 0xE0,
    ANIM_OP_FADE_IN = 0xE1,
    ANIM_OP_FADE_OUT = 0xE2,
    ANIM_OP_SET_HOME = 0xE3,
    ANIM_OP_STEP_BACK = 0xE4,
    ANIM_OP_FACE_ENEMY = 0xE5,
    ANIM_OP_PILLAR_GROW = 0xE6,
    ANIM_OP_HOP_TO_TARGET = 0xE7,
    ANIM_OP_LOAD_EFFECT = 0xE8,
    ANIM_OP_APPROACH_TARGET = 0xE9,
    ANIM_OP_ACTION_NAME_NOW = 0xEA,
    ANIM_OP_RUN_ITEM = 0xEB,
    ANIM_OP_RUN_MAGIC = 0xEC,
    ANIM_OP_STEP_FORWARD = 0xED,
    ANIM_OP_END = 0xEE,
    ANIM_OP_QUEUED_ANIM = 0xEF,
    ANIM_OP_FOOT_DUST = 0xF0,
    ANIM_OP_FINISH_HOLD = 0xF1,
    ANIM_OP_NOP = 0xF2,
    ANIM_OP_WAIT = 0xF3,
    ANIM_OP_SET_WAIT = 0xF4,
    ANIM_OP_APPROACH_SHORT = 0xF5, // stops 1200 before the target
    ANIM_OP_DIE_IF_KILLED = 0xF6,
    ANIM_OP_IMPACT = 0xF7,
    ANIM_OP_GO_HOME = 0xFA,
    ANIM_OP_WARP_TO_TARGET = 0xFB,
    ANIM_OP_FACE_TARGET = 0xFC,
    ANIM_OP_SET_POSITION = 0xFD,
    ANIM_OP_CHECK_IDLE = 0xFE,
    ANIM_OP_END_2 = 0xFF,
};

// The weapon's animations follow the unit's own ones
#define PLAYER_WEAPON_ANIMS 40
#define ENEMY_WEAPON_ANIMS 8

#define MODEL_RADIUS(actor) ((g_BattleModels[actor].collisionRadius * g_BattleModels[actor].scale) >> 12)

// Entries of g_BattleMagicFiles
enum BattleMagicFile {
    MAGIC_FILE_FIRE,
    MAGIC_FILE_FAIRA,
    MAGIC_FILE_THUNDER,
    MAGIC_FILE_THUNDERA,
    MAGIC_FILE_BRIZAD,
    MAGIC_FILE_BRIZARA,
    MAGIC_FILE_GRAVIDE,
    MAGIC_FILE_IYASHI,
    MAGIC_FILE_BLAVER,
    MAGIC_FILE_KYOGIRI,
    MAGIC_FILE_HVSHOT,
    MAGIC_FILE_RIVA,
    MAGIC_FILE_THREAT,
    MAGIC_FILE_LASER,
};

// Words of an entry of the file tables
enum {
    FILE_SECTOR,
    FILE_SIZE,
};

extern u8 g_BattleBandFadeOut[2];
extern u8 g_BattleBandSolid[2];
extern u8 g_BattleBandFadeIn[2];
extern s16 g_BattleBreakApartSteps[];
extern s32 g_BattleStageFiles[];
extern s32 g_BattleEnemyFiles[];
extern s32 g_BattlePlayerFiles[];
extern s32 g_BattleWeaponFiles[];
extern s32 g_BattleMagicFiles[];
extern BattleModelSub g_BattleStageBones[1];
extern s32 g_BattleShadowModel[];
extern s32 g_BattleCursorModel[];
extern ColorFade g_BattleStageTint;
extern u8 g_BattleStageType;
extern s32 g_BattleStagePolyCount;
extern s32 g_BattleStageDrawnPolyCount;
extern SVECTOR g_BattleOrigin;
extern VECTOR g_BattleCameraUp;
extern VECTOR g_BattleWorldScale;
extern MATRIX g_BattleCameraMatrix;
extern ShortVectorXYZ g_BattlePartyPositions[NUM_PARTY];
extern ShortVectorXYZ g_BattleHomePositions[NUM_BATTLE_UNIT];
extern u8 g_BattleIdleAnimIds[NUM_PARTY];
extern u8 g_BattleTargetSlots[NUM_BATTLE_UNIT]; // of the current action, when it has more than one
extern u8 g_BattleMultiTarget;
extern u8 g_BattleActionTargetCount;

extern u8 g_BattleQueue1Index;
extern u8 g_BattleActingSlot;
extern u8 g_BattleCameraFocusSlot;
extern u8 g_BattleActorsReady;

extern u8 g_BattleGraphReset;
extern u8 g_BattleMenuLocked;
extern u8 g_BattleVictoryHandled;

extern u16 g_BattleEndMode; // bit 0: the battle ends without a victory
extern u16 g_BattlePresentMaskCopy;
extern u16 g_BattleLimitReadyMaskCopy;
extern u8 g_BattleRenderCounter;
extern s32 g_BattleFrameScanlines;
extern u8 g_BattlePopupHeights[];

typedef struct {
    s16 x;
    s16 y;
    s16 z;
    u16 pad;
    u16 cursor; // 0xFF = start the script over
    u16 wait;
} BattleCameraScriptState;

// One state per script variant, the last one is the camera of the idle battle
#define CAM_STATE_DEFAULT 3
extern BattleCameraScriptState g_BattleCameraPosStates[4];
extern BattleCameraScriptState g_BattleCameraTargetStates[4];
extern u8 g_BattleCameraVariant;
extern s32 g_BattleOpeningCamera; // index of the opening's scripts, -1 = the first ones
extern u8* g_BattleCameraScripts[][3];
extern u8* g_BattleVictoryCameraScripts[3];
extern u8* g_BattleOpeningCameraScripts[16];
extern u8 g_BattleIdleCameraScript[];
extern u8* g_BattleTargetScripts[][3];
extern u8* g_BattleVictoryTargetScripts[3];
extern u8* g_BattleOpeningTargetScripts[16];
extern u8 g_BattleIdleTargetScript[];
extern u8 g_BattleCameraReturning;

// Commands of the scripts that move the camera
enum BattleCameraPositionOp {
    CAM_POS_NOP = 0xE2,
    CAM_POS_MOVE_TO_UNIT = 0xE3,
    CAM_POS_MOVE_TO_ACTOR = 0xE4,
    CAM_POS_MOVE_TO_FOCUS = 0xE5,
    CAM_POS_MOVE_TO = 0xE6,
    CAM_POS_FOLLOW_ACTOR = 0xE7,
    CAM_POS_FOLLOW_FOCUS = 0xE9,
    CAM_POS_FOLLOW_UNIT = 0xEB,
    CAM_POS_SET_UNIT = 0xEF,
    CAM_POS_SET_ACTOR = 0xF0,
    CAM_POS_BEHIND_ACTOR = 0xF2,
    CAM_POS_BEHIND_FOCUS = 0xF3,
    CAM_POS_WAIT = 0xF4,
    CAM_POS_SET_WAIT = 0xF5,
    CAM_POS_SET_FOCUS = 0xF7,
    CAM_POS_ORBIT = 0xF8,
    CAM_POS_SET = 0xF9,
    CAM_POS_LOOP = 0xFE,
    CAM_POS_END = 0xFF,
};

// Commands of the scripts that move the point the camera looks at
enum BattleCameraTargetOp {
    CAM_TARGET_MOVE_TO_UNIT = 0xE3,
    CAM_TARGET_MOVE_TO_ACTOR = 0xE4,
    CAM_TARGET_MOVE_TO_FOCUS = 0xE5,
    CAM_TARGET_MOVE_TO = 0xE6,
    CAM_TARGET_FOLLOW_ACTOR = 0xE8,
    CAM_TARGET_FOLLOW_FOCUS = 0xEA,
    CAM_TARGET_FOLLOW_UNIT = 0xEC,
    CAM_TARGET_SET_UNIT = 0xF0,
    CAM_TARGET_WAIT = 0xF4,
    CAM_TARGET_SET_WAIT = 0xF5,
    CAM_TARGET_SET_FOCUS = 0xF8,
    CAM_TARGET_SET_ACTOR = 0xF9,
    CAM_TARGET_SET = 0xFA,
    CAM_TARGET_LOOP = 0xFE,
    CAM_TARGET_END = 0xFF,
};

#define CAM_LOOP_RESTART 0xC0 // operand of the LOOP commands

// Camera scripts with these ids are not in g_BattleCameraScripts
enum BattleCameraScriptId {
    CAM_SCRIPT_VICTORY = -3,
    CAM_SCRIPT_OPENING = -2,
    CAM_SCRIPT_IDLE = -1,
};

// The action that runs
typedef struct {
    s32 targetCount;
    s32 targetFlags; // TargetFlags
    s32 elements;    // 1 << element
    s32 affinity;    // BattleAffinityFlags of the target
} BattleAttackInfo;
extern BattleAttackInfo g_BattleAttackInfo;

#define BACKDROP_MAX_SPRITES 512

// battle.c
extern s32 g_BattleHitFlags;
extern ActiveCharacterData g_ActiveCharacters[3];
extern BattleItemEntry g_BattleItemList[MAX_INVENTORY_COUNT];
extern volatile s32 g_dbIndex;
extern s16 g_BattleCurrentTargetMask;
extern short g_BattleEffectCount;

// battle3.c
extern volatile u8 g_SavemapBusy;

#define FP12_ONE 0x1000

// Frame buffer palettes of the battle effects, one per line
#define EFFECT_CLUT(n) getClut(112, 480 + (n))

// Lives in the scratchpad, behind the words of SCRATCH_S32()
typedef struct {
    u8 run;
    u8 op;
    u8* script;
    s16 angle;
    union {
        s16 slot;        // detached effect slot
        s16 spacing;     // combined distance between two models
        s16 delay;       // frames before gunfire / magic
        s16 muzzleIndex; // index into muzzleDepths
        s16 impactParam; // ANIM_OP_IMPACT operand
    } a1;
    union {
        s16 targetX; // approach/hop destination X
        s16 flags;   // gunfire flags
        s16 slot;    // delayed magic detached slot
    } a2;
    union {
        s16 targetZ; // approach/hop destination Z
        s16 depth;   // gunfire Z depth
    } a3;
    s16 frames;
    s16 pad;
    u8 slot;
} AnimScriptWork;

// battle.c
void BattleTurnOrderRemove(s32 unitSlot);
void BattleEnableLimitToPlayerWithoutSpeed();
void BattleUpdateUnits(void);

// battle_damage.c
s32 BattleRollPhysicalHit(s32 attacker, s32 target);
s32 BattleRollMagicalHit(s32 attacker, s32 target, s32 attackId);
s32 BattleCalcDamage(s32 attacker, s32 target, s32 power, s32 formula);
s32 BattleGetAffinityMask(s32 unitSlot, s32 attackId);
void BattleEventQueueInit(void);
void BattleQueueEvent(s32 queue, s32 unitSlot, s32 callbackId, s32 param);
void BattleProcessEventQueue(s32 queue);

// battle_scene.c
void BattleNormalStartSeq(void);
void BattlePlayMenuSound(u16 soundId);
void BattleStartMenu(void);
void BattleLoadStage(void);
void BattleLoadFirstEnemy(void);
void BattleLoadFirstPlayer(void);
void BattleInitStage(void);
void BattleEnemyInitBonesAndAnims(void);
void BattlePlayersInitBonesAndAnims(void);
void BattleResetState(void);
void BattleParseEnemyModels(void);
void BattleQueue1CameraInit(void);
void BattleUpdateRender(void);
// battle1.c
void BattlePlaySoundCentered(u16 soundId);
void BattleDrawModel(s16 actor);
void BattleUnitInitBonesAndMatrixes(s16 actor, void* skeleton);
void BattleQueue1Execute(void);
void BattleUpdateMatrixWithSelfAndParentAndSetToGte(BattleModelSub* modelSub);
void BattleBoneSetParentMatrix(MATRIX* parent, BattleModelSub* bone);

// battle_popup.c
void BattleOpeningBandsTick(void);
void BattleDamagePopupTick(void);
void BattleDeathFadeTick(void);
void BattleDeathBreakApartTick(void);
void BattleDrawUnitMarkers(u8 actor);
void BattleLimitGlowTick(void);
void BattleFadeToBlackTick(void);
u_long* BattleAddScreenFlash(u8 r, u8 g, u8 b);

// battle_callback.c
s32 BattleDetachedRegister(void (*callback)(void));
s32 BattleCameraRegister(void (*callback)(void));
void BattleCallbacksReset(void);
void BattleCameraResetCallbacks(void);
void BattleEffectUpdate(void);
void BattleMovementUpdate(void);
void BattleDetachedUpdate(void);
void BattleCameraUpdate(void);

// battle_anim.c
void BattleDispatchModelRunMagic(u8 actor);
void BattleExecuteUnitAnimScript(/* s16 actor, u8** scripts, s32* anims, u8* data */);
void BattleImpactTick(void);
void BattleShowMessageTick(void);
void BattleGetModelBoneNumAndInitBones(s16* count, u16* data, s16 actor);
void BattleGetWeaponBoneNumAndInitBones();

// battle_model.c
void BattleStoreUnitClut(u_long* pTim, s32 unit);
void BattleUpdateModelCluts(void);
void BattleStartSummon(void);
void BattleEffectModelTick(void);

// battle_camera.c
void BattleRunCameraScripts(s16 scriptId, s16 attackEffectId);

// battle_event.c
s32 BattleEventQueuePop(s16** event);
s32 BattleCountSetBits(s32 mask);

// battle_matrix.c
void BattleEffectSingleDustCloud(void);
void BattleGetMatrixPosition(MATRIX* m, SVECTOR* pos);
void BattleSpawnFootDust(s32 actor);
void BattleSpawnDustCloud(SVECTOR* pos, s16 scaleX, s16 scaleY);

// battle_view.c
void BattleLookAt(MATRIX*, SVECTOR*, SVECTOR*, VECTOR*);
void BattleBackdropInit(s32 enable, s16 tpage, s16 clut);
void BattleBackdropDraw(s32 enable);
void BattleBuildPositionGrid(void);

// battle_menu.c
void BattleMenuWidgetOpen(s16, s16, s16);
void BattleMenuInit(void);
s16 BattleMenuWidgetGetState(s16 status);
void BattleBannerSetMessage(s16 stringId);
void BattleTargetCursorReset(void);
void BattleMenuResetPrimBuffer(void);
void BattleDrawProgressBar(OT_TYPE* ot, s16 x, s16 y, s16 w, s16 h, u8 r, u8 g, u8 b);
void BattleDrawTexturedRect(OT_TYPE* ot, s16 x, s16 y, u8 u, u16 v, u16 w, u16 h, s32 clutRow);
void BattleSetDrawMode(OT_TYPE* ot, s32 dfe, s32 dtd, s32 tpage, RECT* texWindow);
void BattleSetTextLength(u8 length);
void BattleDrawString(OT_TYPE* ot, s16 x, s16 y, u8* text, u8 color);
void BattleDraw8widthFont(OT_TYPE* ot, s16 x, s16 y, u8* text, u8 clutRow);
void BattleDrawDigitsWithoutLeadingZeroes(OT_TYPE* ot, s16 x, s16 y, s32 value, u8 digits, u8 clutRow);
void BattleMenuDrawActiveWidgets(OT_TYPE* ot);
void BattleMenuUpdate(void);
void BattleTargetCursorUpdate(OT_TYPE* ot);

// battle_window.c
void BattleMenuUpdateHpMpBars(void);
void BattleMenuDrawStatus(OT_TYPE* ot);
void BattleMenuDrawItems(OT_TYPE* ot);
void BattleMenuDrawLimits(OT_TYPE* ot);
void BattleMenuDrawMagic(OT_TYPE* ot);
void BattleMenuDrawSummons(OT_TYPE* ot);
void BattleMenuDrawEnemySkills(OT_TYPE* ot);
void BattleMenuDrawTargetCount(OT_TYPE* ot);
void BattleMenuDrawTargetStatus(OT_TYPE* ot);
void BattleMenuDrawManipulate(OT_TYPE* ot);

// battle_sys.c
void BattleSetVsyncMode(u8 mode);
int BattleFlipDoubleBuffer(void);
void BattleEventLogPush(s32 event);
void BattleEndPause(void);

#endif
