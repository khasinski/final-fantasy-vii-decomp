#ifndef BATTLE_H
#define BATTLE_H

#include <game.h>

#define PARTY_TEAM_MASK 0x7
#define ENEMY_TEAM_MASK 0x7F8

#define START_ENEMY (NUM_PARTY)
#define NUM_ENEMY (6)
#define NUM_ENEMY_ATTACKS (4)
#define NUM_ENEMY_SLOTS (8)
#define NUM_UNIT_SLOTS (START_ENEMY + NUM_ENEMY_SLOTS) // 11
#define NUM_LIMIT_LEVELS (5)
#define NUM_ENEMY_TYPES (3)                       // distinct enemy records per scene (SceneContainer.enemy)
#define NUM_BATTLE_UNIT (START_ENEMY + NUM_ENEMY) // party members and enemies
#define EFFECT_MODEL_SLOT (NUM_BATTLE_UNIT)       // the model a summon brings along
#define NUM_BATTLE_ACTOR (EFFECT_MODEL_SLOT + 1)  // 10

#define NUM_ATTACKS 256
#define NUM_ENEMY_RECORDS 8
#define NUM_FORMATIONS 16
#define NUM_COMMANDS 32
#define NUM_DESCRIPTIONS (0x630 / 2)

typedef enum {
    AFFINITY_DEATH = 0x1,
    AFFINITY_SURE_HIT = 0x2,
    AFFINITY_DOUBLE = 0x4,
    AFFINITY_HALF = 0x8,
    AFFINITY_NULLIFY = 0x10,
    AFFINITY_ABSORB = 0x20,
} BattleAffinityFlags;

// The hit is not rolled
#define AFFINITY_ALWAYS_HITS (AFFINITY_DEATH | AFFINITY_SURE_HIT | AFFINITY_NULLIFY | AFFINITY_ABSORB)

// BattleUnit.status
typedef enum {
    UNIT_DEAD = 0x1,
    UNIT_BACK_ROW = 0x2, // for an enemy: another one stands in front of it
    UNIT_DEFENDING = 0x4,
    UNIT_ACTION_QUEUED = 0x8,
    UNIT_STOPPED = 0x10,
} UnitStatusFlags;

// BattleUnit.events, what happened to the unit in this frame
typedef enum {
    UNIT_EVENT_DIED = 0x1,
    UNIT_EVENT_ACTED = 0x2,
    UNIT_EVENT_USED_LIMIT = 0x4,
    UNIT_EVENT_STOPPED = 0x8,
} UnitEventFlags;

typedef struct {
    /* 0x00 */ s16 actorId; // party: character ID; enemies: enemy ID; -1 = empty slot
    /* 0x02 */ s16 level;
    /* 0x04 */ s32 curHP;
    /* 0x08 */ s32 maxHP;
    /* 0x0C */ s16 curMP;
    /* 0x0E */ s16 maxMP;
    /* 0x10 */ u16 atbIncrement;
    /* 0x12 */ u16 atbGauge;
    /* 0x14 */ u8 pad[4];
    /* 0x18 */ u16 physAttack;
    /* 0x1A */ u16 magAttack;
    /* 0x1C */ u16 physDefence;
    /* 0x1E */ u16 magDefence;
    /* 0x20 */ u16 accuracy;
    /* 0x22 */ u16 evade;
    /* 0x24 */ s16 backRow;
    /* 0x26 */ u16 limitSpeedFlag; // bit 0: the next fill of the gauge is faster, set when a limit becomes ready
    /* 0x28 */ u16 animId;
    /* 0x2C */ s32 events; // UnitEventFlags
    /* 0x30 */ u32 status; // UnitStatusFlags
    /* 0x34 */ u8 dexterity;
    /* 0x35 */ u8 luck;
    /* 0x36 */ u16 limitBar;
    /* 0x38 */ u16 limitBarUI;
    /* 0x3A */ u16 stopTimer;
} BattleUnit; // size:0x3C

// An action that waits for its turn
typedef struct {
    /* 0x00 */ s16 queue; // PendingActionQueue
    /* 0x02 */ s16 unitSlot;
    /* 0x04 */ s16 targetMask;
    /* 0x06 */ u16 multiTarget;
    /* 0x08 */ s16 cmdIndex;    // BattleCommand
    /* 0x0A */ s16 menuIndex;   // position in the magic menu
    /* 0x0C */ s16 attackIndex; // relative to the first attack of the command
    /* 0x0E */ s16 pad;
} BattlePendingAction; // size:0x10

// Limits run before any other action
typedef enum {
    /* 0x00 */ PENDING_LIMIT,
    /* 0x01 */ PENDING_OTHER,
    /* 0x02 */ NUM_PENDING_QUEUES,
} PendingActionQueue;

#define NUM_PENDING_ACTIONS 32

// Both queues share the ring and skip the actions of the other one
typedef struct {
    /* 0x000 */ BattlePendingAction actions[NUM_PENDING_ACTIONS];
    /* 0x200 */ s16 readIdx[NUM_PENDING_QUEUES];
    /* 0x204 */ s16 writeIdx;
} BattlePendingActions; // size:0x206

// BattleState.cycleFlags: why the battle is over
typedef enum {
    BATTLE_END_SIDE_GONE = 0x1,
    BATTLE_END_DEFEAT = 0x2,
} BattleEndFlags;

// The units with their HP and abilities, and their actions that wait. BattleData has what the display reads.
typedef struct {
    /* 0x000 */ BattleUnit units[NUM_UNIT_SLOTS];
    /* 0x294 */ u16 pad;
    /* 0x296 */ u16 cycleFlags;
    /* 0x298 */ BattlePendingActions pending;
} BattleState; // size:0x4A0

// https://github.com/petfriendamy/ff7-scarlet/blob/main/src/SceneEditor/CameraPlacementData.cs
typedef struct {
    short x, y, z;
} CameraPos;
typedef struct {
    CameraPos pos;
    CameraPos target;
} CameraPlacement;

typedef struct {
    s16 enemyTypeIndex; // enemy ID as loaded (-1 = empty position), then an index into enemyModelIDs
    s16 x, y, z;
    u16 row;
    u16 column; // an enemy is covered by those of its column in a lower row
} EncounterEnemy;

typedef struct {
    s16 stageID;
    CameraPlacement camera;
    s16 enemyModelIDs[NUM_ENEMY_TYPES]; // the different enemies of the formation
    EncounterEnemy formation[NUM_ENEMY];
} ActiveEncounterData;

typedef struct {
    /* 0x00 */ u8 name[16];
    /* 0x10 */ u8 level;
    /* 0x11 */ u8 dexterity;
    /* 0x12 */ u8 luck;
    /* 0x14 */ u16 mp;
    /* 0x16 */ u16 ap;
    /* 0x18 */ u16 affinityElements[4];
    /* 0x20 */ u16 affinityTypes[4]; // bit numbers of BattleAffinityFlags
    /* 0x28 */ u16 physAttack;
    /* 0x2A */ u16 physDefence;
    /* 0x2C */ u16 magAttack;
    /* 0x2E */ u16 magDefence;
    /* 0x30 */ u16 evade;
    /* 0x32 */ u16 dropItem;
    /* 0x34 */ u16 attackIDs[NUM_ENEMY_ATTACKS]; // 0xFFFF if none
    /* 0x3C */ u16 attackAnims[NUM_ENEMY_ATTACKS];
    /* 0x44 */ u8 unused[4];
    /* 0x48 */ s32 hp;
    /* 0x4C */ s32 exp;
    /* 0x50 */ s32 gil;
} EnemyRecord; // size:0x54

// What the equipment of a character gives it in battle
typedef struct {
    u8 weaponMagic[8]; // spells and summons, 0xFF if none
    u8 armorMagic[8];
    u16 physAttack;
    u16 magAttack;
    u16 accuracy;
    u16 physDefence;
    u16 magDefence;
    u16 evade;
    s16 attackSound[3]; // normal hit, critical, miss
    s16 impactEffectID;
} CharacterBattleData;

typedef struct {
    u8 initialCursorAction;
    u8 targetFlags;
    u8 pad[2];
} BattleCommandData;

// Kernel attack record, one per magic, summon, enemy skill, limit and enemy attack
typedef struct {
    /* 0x00 */ u8 targetFlags; // TargetFlags
    /* 0x01 */ u8 attackEffectID;
    /* 0x02 */ u8 mpCost;
    /* 0x03 */ u8 flags;                              // AttackRecordFlags
    /* 0x04 */ u16 cameraIDs[NUM_BATTLE_ATK_CAMERAS]; // Use BattleAttackCameraIndex
    /* 0x08 */ u16 menuPos;                           // row << 5 | column in the magic menu, 0xFFFF if none
    /* 0x0A */ u8 unused[8];
    /* 0x12 */ u16 damageFormula; // DamageFormula
    /* 0x14 */ s16 conditionSubmenu;
    /* 0x16 */ u16 accuracy; // ACCURACY_ALWAYS never misses
    /* 0x18 */ u16 power;    // in 1/16
    /* 0x1A */ s16 impactSfxID;
    /* 0x1C */ s16 impactEffectID;
    /* 0x1E */ u16 element; // 0xFFFF if none
} AttackRecord;             // size:0x20

// Kernel item record
typedef struct {
    /* 0x00 */ u8 targetFlags;    // TargetFlags
    /* 0x01 */ u8 attackEffectID; // not read here: the effect has the number of the item, as in these records
    /* 0x02 */ u8 flags;          // AttackRecordFlags
    /* 0x03 */ u8 unused1[3];
    /* 0x06 */ u16 cameraID;
    /* 0x08 */ u16 damageFormula; // DamageFormula
    /* 0x0A */ u16 power;         // in 1/16
    /* 0x0C */ s16 conditionSubmenu;
    /* 0x0E */ u8 unused2[10];
} ItemRecord; // size:0x18

// The unpacked kernel files
typedef struct {
    /* 0x0000 */ ItemRecord items[MAX_INVENTORY_COUNT];
    /* 0x3000 */ AttackRecord attacks[NUM_ATTACKS];
    /* 0x5000 */ CharacterBattleData characters[3];
    /* 0x506C */ EnemyRecord enemies[NUM_ENEMY_RECORDS];
    /* 0x530C */ s16 descriptionOffsets[NUM_DESCRIPTIONS];
    /* 0x593C */ u8 descriptions[0x19D0];
    /* 0x730C */ ActiveEncounterData formations[NUM_FORMATIONS];
    /* 0x78CC */ BattleCommandData commands[NUM_COMMANDS];
    /* 0x794C */ u8 pad[0x1D60];
    /* 0x96AC */ u8 limits[NUM_CHARACTERS * NUM_LIMIT_LEVELS][4]; // techniques of each level, 0xFF if none
} KernelData;                                                     // size:0x9760

#define OFFSET_OF(type, field) ((s32)&((type*)0)->field)

#define BATTLE_TEXT_STOPPED 42 // battle message that starts with the name of a unit

// A kernel table is read as bytes: the value at an offset into record i, and field of record i
#define KERNEL_AT(type, table, i, offset)                                                                              \
    (*(type*)&((u8*)(g_KernelData.table))[(i) * sizeof(g_KernelData.table[0]) + (offset)])
#define KERNEL_FIELD(table, i, field)                                                                                  \
    KERNEL_AT(__typeof__(g_KernelData.table[0].field), table, i, OFFSET_OF(__typeof__(g_KernelData.table[0]), field))

typedef struct {
    s16 charId;
    u16 idleAnimId;
    u16 backRow;
} BattleActor;

// What the rules share with the display: the encounter, how the party looks, who can be a target and the descriptions.
typedef struct {
    BattleActor actors[NUM_PARTY];
    u8 pad0[6];
    ActiveEncounterData activeEncounter;
    u8* descriptions;
    u8 pad1[0xC];
    u16 unitPresentMask;
    u16 frontMask;      // present units that nobody covers
    u16 targetableMask; // every present unit
    u16 stoppedMask;
    u16 limitReadyMask;
    u16 pad2;
    s16* descriptionOffsets;
} BattleData;

typedef struct {
    MATRIX m;
    SVECTOR rot;
    SVECTOR trans;
    MATRIX* parentMatrix;
} BattleModelSub;

// A weapon file has a single bone.
typedef struct {
    s32 animBitPos;
    s32* boneModels[1];
    BattleModelSub bones[1];
    s16 numBones;
    u8 boneFlags[2]; // ModelRenderFlags
} BattleWeaponModel;

enum BattleModelSpecialFlags {
    BATTLE_MODEL_INACTIVE = 0x2,
    BATTLE_MODEL_HIDDEN = 0x4,
    BATTLE_MODEL_NO_SHADOW = 0x10,
    BATTLE_MODEL_LOADED = 0x80,
};

enum BattleModelAnimControlFlags {
    ANIM_CTRL_RESTART = 0x1, // start the script of animId from the beginning
    ANIM_CTRL_FADE_OUT = 0x2,
    ANIM_CTRL_FADE_IN = 0x4,
};

enum BattleModelDeathType {
    DEATH_TYPE_BREAK_APART = 0x1,
    DEATH_TYPE_HAS_WEAPON = 0x80,
};

typedef struct {
    s16 modelId;
    s16 animId;
    s16 hurtAnimId;
    s16 scale;
    u16 shadowScaleX;
    u16 shadowScaleZ;
    u16 shadowOffsetZ;
    s16 animClipId;
    s16 numBones;
    s16 collisionRadius;
    s16 blendAlpha;
    s16 clutOffset;
    s16 defaultRotY;     // way the unit faces when it is not turned to a target
    s16 muzzleDepths[2]; // distance from the gun hand's bone to the muzzle, right and left
    s16 pad;
    s16 modelFlags;
    u8 attackEffectId;
    u8 currentActionId;
    u8 pulsePhase;
    u8 specialFlags;
    u8 ready;
    u8 deathType;
    u8 colorR;
    u8 colorG;
    u8 colorB;
    u8 boneIndices[16]; // [0] root, [6] and [7] hands, [11] and [12] feet

    u8 scriptEnabled;
    u8 scriptPc;
    u8 scriptWaitFrames;
    u8 animControlFlags;
    u8 boneFlags[53];
    s32 animBitPos;
    s32* boneModels[50];
    MATRIX rootMatrix;
    SVECTOR rootRot;
    SVECTOR rootTrans;
    MATRIX* parentMatrix;
    BattleModelSub bones[50];
} BattleModel;

// Everything one of the two frames needs. The ordering tables are joined before drawing.
typedef struct {
    DRAWENV draw;
    DISPENV disp;
    u_long* ot[0x1000];    // the scene, by depth
    u_long* otStage[2];    // ground of the stage
    u_long* otFront[0x10]; // numbers and flashes over the scene
    u_long* otSpare[0x10]; // nothing uses it
    u_long* otBanner[1];   // the banner at the top
    u_long* otScreen[1];   // fades and bands over everything
} DB;

// Flag word at offset 4, as BattleModelAddPrims tests it. Each mirror bit negates
// one rotation column, reversing polygon winding, so the cull test XORs their
// parity back out. Readings agree with Akari's q-gears_reverse
// (ffvii/DISC/BATTLE/BATTLE.X_model.cpp, "funcd29d4").
enum ModelRenderFlags {
    MODEL_MIRROR_X = 0x1,           // negates R11/R21/R31
    MODEL_MIRROR_Y = 0x2,           // negates R12/R22/R32
    MODEL_MIRROR_Z = 0x4,           // negates R13/R23/R33
    MODEL_SEMI_TRANS = 0x8,         // sets bit 1 of the GPU command byte
    MODEL_CUE_TEXTURED = 0x10,      // only BattleSceneModelAddPrims: the depth cue acts on textured faces too
    MODEL_NO_CULL = 0x20,           // skips nclip; both faces emitted
    MODEL_PRIM_TPAGE = 0x40,        // tpage from primitive byte 7, not tpage
    MODEL_DEPTH_CUE = 0x80,         // offset 0xA feeds GTE IR0; see below
    MODEL_PRIM_PACKET_BITS = 0x100, // primitive byte 7 << 18 ORed into colour
};

// Model descriptor read by BattleModelAddPrims. Field readings agree with Akari's
// q-gears_reverse (ffvii/DISC/BATTLE/BATTLE.X_model.cpp, "funcd29d4").
typedef struct {
    s32* model;
    s32 flags;    // ModelRenderFlags
    u16 uvOffset; // added to every UV halfword
    s16 color;    // grey level ORed into the colour word; under
                  // MODEL_DEPTH_CUE it feeds GTE IR0 instead, so
                  // 0x1000 blends the model fully into SetFarColor
    s16 tpage;    // packet +0x16; Akari: "blending option"
    s16 clut;     // packet clut halfword
} ModelRenderDesc;

typedef struct {
    u32 flags;
    s16 x;
    s16 y;
    u16 u;
    u16 v;
    u16 tpage;
    u16 clut;
    u8 w;
    u8 uw;
    u8 h;
    u8 vh;
} SpriteQuad;

typedef struct {
    s16 pad;
    s16 quadCount;
    SpriteQuad quads[1];
} SpriteFrame;

typedef struct {
    s32 pad;
    s32 frameCount;
    SpriteFrame frames[1];
} SpriteAnim;

// Textured-quad descriptor read by BattleSpriteAnimAdd; ROM instances are packed
// 0xC apart. Akari: BATTLE.X_units_functions.cpp, "funcd4d90".
typedef struct {
    SpriteAnim* frames;
    CVECTOR color;  // packet colour word; cd is 0x2C or 0x2E (POLY_FT4)
    u16 frameIndex; // blocks skipped; bit 15 enables clutBias
    s16 clutBias;   // added to each quad's clut halfword
} SpriteRenderDesc;

// Sprite descriptor read by BattleEffectSpriteAdd.
typedef struct {
    s16 x;
    s16 y;
    u8 u;
    u8 v;
    u8 w;
    u8 h;
    u8 r;
    u8 g;
    u8 b;
    u8 code;
    u16 tpage; // POLY_FT4 tpage halfword
    u16 clut;  // POLY_FT4 clut halfword
} BattleSpriteDesc;

/* one battle-usable item in the in-battle item list (built from the inventory
   by BattleInitMain; counts are committed back when the battle ends) */
typedef struct {
    u16 id;
    u8 count;
    u8 targetFlags;
    u8 restrictionMask;
    u8 pad;
} BattleItemEntry; /* size: 0x6 */

extern BattleState g_BattleState;
extern BattleData g_BattleData;

extern KernelData g_KernelData;
extern u16 g_UnitBits[]; // 1 << n

extern BattleModelSub g_BattleWorldView;
extern DB* g_CurrentDb;
extern short g_BattleEffectCursor;
extern BattleModel g_BattleModels[NUM_BATTLE_ACTOR];

s32 BattleEffectRegister(void (*callback)(void));
void BattleSetLoadTimToVram(u_long* addr, s32 pageStep, s16 clutX, s16 clutY);

void* BattleModelAddPrims(ModelRenderDesc*, u_long**, int, void*);
// Build the model matrix for a battle effect: `scale` goes on the matrix
// diagonal, `pos` is transformed into view space to become the translation,
// and `depthBias` nudges it along that view vector (negative pulls it toward
// the camera). Leaves the result installed as the rot/trans matrix.
MATRIX* BattleSetBillboardMatrix(SVECTOR* pos, s32 scale, s32 depthBias);
void* BattleSpriteAnimAdd(SpriteRenderDesc* desc, u_long** ot, int otLen, void* prim);
void* BattleEffectSpriteAdd(BattleSpriteDesc* desc, u_long** ot, int otLen, void* prim);

void BattleGetPartPosition(s32 actor, s32 bone, SVECTOR* pos);
SVECTOR* BattleEntityGetCenter(s32 targetMask, SVECTOR* center);
enum BattleEventQueueType {
    BATTLE_EVENT_EFFECT_MODEL_START = 1,
    BATTLE_EVENT_EFFECT_MODEL_END = 2,
    BATTLE_EVENT_TARGET_IMPACT = 4,
    BATTLE_EVENT_TARGET_REFLECT = 6,
};
s16* BattleEventQueuePush(s32 type);
// Runs `func` once per set bit in targetMask, frameStep frames apart.
void MagicAnimationRegister(s32 targetMask, s32 callbackArg, s32 frameStep, void (*func)(s32, s32));

void BattleResetReservedItems(void);

extern BattleWeaponModel g_BattleWeaponModels[];
extern SVECTOR g_BattleCameraTarget;
extern SVECTOR g_BattleCameraPos;
extern void* g_BattlePrim;

#endif
