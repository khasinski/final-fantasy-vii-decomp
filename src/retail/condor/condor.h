#ifndef RETAIL_CONDOR_H
#define RETAIL_CONDOR_H

#include <game.h>
#include <libgte.h>
#include <libgpu.h>
#include <akao.h>

#define CONDOR_ALLIES 20
#define CONDOR_FIGHTERS 40 // the allies and then the enemies
#define CONDOR_UNITS 70    // and then what they throw and the range that is shown

// Places of the files in memory.
#define CONDOR_DATA 0x80180000 // starts with the offsets of its parts
#define CONDOR_SOUNDS 0x80188000

// A soldier of either side, a machine, or something thrown.
typedef struct {
    /* 0x00 */ u16 flags; // 0 for a free place
    /* 0x02 */ u8 state;
    /* 0x03 */ u8 order;
    /* 0x04 */ u8 animFlags;
    /* 0x05 */ u8 deadTimer;
    /* 0x06 */ u16 type; // from 16 up it is an enemy
    /* 0x08 */ u16 pad08;
    /* 0x0A */ u16 navTri;
    /* 0x0C */ u16 pad0C;
    /* 0x0E */ u16 fallSpeed;
    /* 0x10 */ u8 hp;
    /* 0x11 */ u8 maxHp;
    /* 0x12 */ u8 attack;
    /* 0x13 */ u8 aiType;
    /* 0x14 */ u8 range;
    /* 0x15 */ u8 pad15;
    /* 0x16 */ u8 deployBonus;
    /* 0x17 */ u8 pad17;
    /* 0x18 */ u16 stepTimer;
    /* 0x1A */ u16 stepReload;
    /* 0x1C */ u16 hitTimer;
    /* 0x1E */ u16 searchTimer;
    /* 0x20 */ u8 pad20;
    /* 0x21 */ u8 serial;
    /* 0x22 */ u8 width;
    /* 0x23 */ u8 height;
    /* 0x24 */ u16 pathPos;
    /* 0x26 */ u16 targetX;
    /* 0x28 */ u16 targetY;
    /* 0x2A */ u8 anim;
    /* 0x2B */ u8 frame;
    /* 0x2C */ u8 frameTimer; // 0xFF after the last frame
    /* 0x2D */ u8 duelStep;
    /* 0x2E */ u8 damage; // or the place of what it throws
    /* 0x2F */ u8 pad2F;
    /* 0x30 */ u16 animScript;
    /* 0x32 */ u16 animPos;
    /* 0x34 */ u16 dir;
    /* 0x36 */ u16 aimDir;
    /* 0x38 */ u16 flash; // up and down again
    /* 0x3A */ u8 fracX;
    /* 0x3B */ u8 fracY;
    /* 0x3C */ u8 recoverTime;
    /* 0x3D */ u8 reloadTime;
    /* 0x3E */ u16 waitTimer;
    /* 0x40 */ u8 target;
    /* 0x41 */ u8 owner;
    /* 0x42 */ u8 lastHitDir;
    /* 0x43 */ u8 unitClass;
    /* 0x44 */ s32 weapon; // that it throws in a duel, 0xFF for none
    /* 0x48 */ SVECTOR pos;  // on the map
    /* 0x50 */ SVECTOR view; // from the middle of the map
    /* 0x58 */ SVECTOR vel;
    /* 0x60 */ s16 lift;
    /* 0x62 */ s16 pad62;
    /* 0x64 */ s16 pad64;
    /* 0x66 */ s16 pad66;
    /* 0x68 */ VECTOR scale;
} CondorUnit;

typedef struct {
    /* 0x0 */ CondorUnit* unit;
    /* 0x4 */ s16 dist;
    /* 0x6 */ s16 pad6;
} CondorHit;

typedef struct {
    /* 0x0 */ s16 x;
    /* 0x2 */ s16 y;
    /* 0x4 */ s16 z;
    /* 0x6 */ s16 pad;
} CondorPoint;

typedef struct {
    /* 0x0 */ u8 type; // 0xFF after the last one
    /* 0x1 */ u8 x;
    /* 0x2 */ u8 y;
    /* 0x3 */ u8 pad3;
    /* 0x4 */ u16 time;
    /* 0x6 */ u8 pad6;
} CondorSpawn;

typedef struct {
    /* 0x0 */ s16 x; // -1 after the last one
    /* 0x2 */ s16 y;
    /* 0x4 */ u8 type;
    /* 0x5 */ u8 pad5;
    /* 0x6 */ u16 dir;
} CondorSavedUnit;

// A triangle of the ground that units walk on.
typedef struct {
    /* 0x00 */ SVECTOR normal;
    /* 0x08 */ SVECTOR verts[3];
    /* 0x20 */ s16 neighbors[3]; // -1 for none
    /* 0x26 */ s16 pad26;
    /* 0x28 */ SVECTOR corners[3]; // on the map
    /* 0x40 */ s16 minX;
    /* 0x42 */ s16 maxX;
    /* 0x44 */ s16 minY;
    /* 0x46 */ s16 maxY;
    /* 0x48 */ s16 centerX;
    /* 0x4A */ s16 centerY;
} CondorNavTri;

// The ground, and the lines that show it to the programmers.
typedef struct {
    /* 0x0000 */ CondorNavTri tris[512];
    /* 0x9800 */ LINE_F4 lines[2][512];
} CondorNav;

// The ground as the file has it, with the axes of the modelling program.
typedef struct {
    /* 0x0 */ s16 x;
    /* 0x2 */ s16 y;
    /* 0x4 */ s16 z;
} CondorFileVec;

typedef struct {
    /* 0x00 */ CondorFileVec normal;
    /* 0x06 */ CondorFileVec verts[3];
    /* 0x18 */ u16 neighbors[3]; // high byte first
    /* 0x1E */ u16 pad1E;
} CondorFileTri;

typedef struct {
    /* 0x00 */ u8 countLow;
    /* 0x01 */ u8 countHigh;
    /* 0x02 */ u8 pad02[14];
    /* 0x10 */ CondorFileTri tris[1];
} CondorNavFile;

typedef struct {
    /* 0x00 */ DR_MODE drMode;
    /* 0x0C */ POLY_F4 poly[2];
    /* 0x3C */ SVECTOR verts[4];
} CondorShadow;

// What is drawn in one frame.
typedef struct {
    /* 0x0000 */ DRAWENV draw;
    /* 0x005C */ DISPENV disp;
    /* 0x0070 */ u_long ot[0x1000];
    /* 0x4070 */ SPRT_16 sprites[300]; // panels
    /* 0x5330 */ SPRT_16 tiles[294];   // the map, 21 in a row
    /* 0x6590 */ DR_MODE drModes[8];
    /* 0x65F0 */ DR_MODE panelMode;
    /* 0x65FC */ u8 pad65FC[0x18C];
    /* 0x6788 */ CondorShadow shadow;
    /* 0x67E4 */ POLY_F3 debugPolys[4];
    /* 0x6834 */ POLY_FT4 expPolys[8];
    /* 0x6974 */ POLY_FT4 cursorPoly;
    /* 0x699C */ LINE_F2 line;
    /* 0x69AC */ u8 pad69AC[0x10];
} CondorBuffer;

typedef struct {
    /* 0x00 */ u16 firstTile;
    /* 0x02 */ u16 w;
    /* 0x04 */ u16 h;
    /* 0x06 */ u16 x;
    /* 0x08 */ u16 y;
    /* 0x0A */ u16 pad0A;
    /* 0x0C */ s16* offset;
    /* 0x10 */ DR_MODE drMode;
} CondorPanel;

typedef struct {
    /* 0x0 */ s16 x;
    /* 0x2 */ s16 y;
    /* 0x4 */ s16 z;
    /* 0x6 */ s16 pad6;
    /* 0x8 */ u8 step;
    /* 0x9 */ u8 timer;
    /* 0xA */ u8 image;
    /* 0xB */ u8 attack;
    /* 0xC */ u8 unitClass;
    /* 0xD */ u8 padD[3];
} CondorExplosion;

typedef struct {
    /* 0x0 */ s16 timer;
    /* 0x2 */ s16 value;
    /* 0x4 */ u16 x;
    /* 0x6 */ u16 y;
} CondorPopup;

// The triangles of a unit are drawn with the two buffers in turn.
typedef struct {
    /* 0x00 */ POLY_G3 polys[2];
    /* 0x38 */ SVECTOR verts[3];
} CondorUnitTri;

typedef struct {
    /* 0x0000 */ CondorUnitTri tris[52];
    /* 0x1040 */ s32 triCount;
} CondorUnitMesh;

// The arrow over a unit and the ends of the menu are see-through.
typedef struct {
    /* 0x00 */ POLY_GT3 polys[2];
    /* 0x50 */ SVECTOR verts[3];
} CondorFxTri;

typedef struct {
    /* 0x0000 */ CondorFxTri tris[52];
    /* 0x1520 */ s32 triCount;
} CondorFxMesh;

typedef struct {
    /* 0x0 */ CondorFxTri* tris;
    /* 0x4 */ s16 count;
    /* 0x6 */ s16 pad6;
} CondorFxShape;

// Three colors and three numbers of vertices.
typedef struct {
    /* 0x0 */ u8 r0, g0, b0;
    /* 0x3 */ u8 r1, g1, b1;
    /* 0x6 */ u8 r2, g2, b2;
    /* 0x9 */ u8 v0, v1, v2;
} CondorShapeTri;

typedef struct {
    /* 0x0 */ CondorUnitTri* tris;
    /* 0x4 */ CondorShapeTri* shape;
    /* 0x8 */ s16 count; // with 0x8000 for shades of blue
    /* 0xA */ s16 padA;
} CondorColorJob;

// The parts of g_AkaoCmd, which this program sets as separate variables.
extern s16 g_CondorSoundCmd;
extern s32 g_CondorSoundParam1;
extern s32 g_CondorSoundParam2;
extern s32 g_CondorFiles[][2]; // sector and size
extern CondorSavedUnit g_CondorSavedUnits[];
extern CondorSpawn* g_CondorSpawnBuf;
// What a kind of unit starts with.
typedef struct {
    /* 0x00 */ u16 cost;
    /* 0x02 */ u8 hp;
    /* 0x03 */ u8 unk03[2];
    /* 0x05 */ u8 attack;
    /* 0x06 */ u8 aiType;
    /* 0x07 */ u8 range; // in 16 pixels
    /* 0x08 */ u8 unk08[2];
    /* 0x0A */ u8 deployBonus;
    /* 0x0B */ u8 unk0B;
    /* 0x0C */ u8 stepReload;
    /* 0x0D */ u8 width;
    /* 0x0E */ u8 height;
    /* 0x0F */ u8 recoverTime;
    /* 0x10 */ u8 reloadTime;
    /* 0x11 */ u8 unk11[15];
} CondorUnitKind;

extern CondorUnit g_CondorUnits[CONDOR_UNITS];
extern CondorUnitMesh g_CondorUnitMeshes[CONDOR_UNITS];
extern CondorFxMesh g_CondorFxMeshes[3];
extern CondorPanel g_CondorPanels[];
extern CondorNavTri g_CondorNavTris[];
extern s16 g_CondorPanelTiles; // tiles of the panels so far
extern LINE_F4 g_CondorNavLines[2][512];
extern CondorExplosion g_CondorExplosions[8];
extern CondorBuffer g_CondorBuffers[2];
extern CondorBuffer* g_CondorDrawBuf;
extern u32 g_CondorImage[]; // where texts are put together
extern RECT g_CondorUploadRect;
extern u32 g_CondorFundsImage[];
extern RECT g_CondorPortraitRect;
extern RECT g_CondorNameRect;
extern s16 g_CondorHpTextX; // moves short numbers to the middle
extern s16 g_CondorAttackTextX;
extern RECT g_CondorNameRect;
extern s16 g_CondorUploadHpFlag;
extern s16 g_CondorUploadIconId; // -1 for none
extern u8 g_CondorHpBuf[];
extern u8 g_CondorPrevFracX; // where the unit was before a step
extern u8 g_CondorPrevFracY;
extern SVECTOR g_CondorPrevPos;
extern SVECTOR g_CondorPrevView;
extern MATRIX g_CondorViewMatrix;
extern MATRIX g_CondorMapMatrix;
extern SVECTOR g_CondorMapAngle;
extern VECTOR g_CondorBgTrans;
extern u8 g_CondorUnitTops[24]; // by the kind of unit, where the arrow over it stands
extern CondorHit g_CondorHits[];
extern s16 g_CondorHitCount;
extern u8 g_CondorUnitSerials[];
extern s16 g_CondorOrderStatus;
extern CondorFxShape g_CondorTerrainTris[3];
extern s32 g_CondorColorQueueCount;
extern CondorColorJob g_CondorColorQueue[];
extern s16 g_CondorBlueTint;
extern s32 g_CondorCurZ;
extern u32 g_CondorPadHeld;
extern u32 g_CondorPadPressed;
extern s32 g_CondorAutoPad;
extern CondorPoint g_CondorCursor;
extern CondorPoint g_CondorGoal;
extern s32 g_CondorFrameCount;
extern s32 g_CondorVSync1;
extern s32 g_CondorVSync0;
extern s32 g_CondorUiState;
extern s32 g_CondorSubMode;
extern s32 g_CondorBufIdx;
extern s32 g_CondorDebugTriIdx;
extern s32 g_CondorMode;
extern s32 g_CondorBattleState;
extern s32 g_CondorResult;
extern s16 g_CondorStageId;
extern s16 g_CondorOutcome;
extern s16 g_CondorUnitInit;
extern s16 g_CondorCurUnit; // -1 for none
extern u8 g_CondorSelectedTarget;
extern s16 g_CondorFocusUnit;
extern s16 g_CondorFlagC;
extern s16 g_CondorPauseFlag;
extern u16 g_CondorCamX;
extern u16 g_CondorCamY;
extern s16 g_CondorMaxWait;
extern u16 g_CondorSavedCamX;
extern u16 g_CondorSavedCamY;
extern u16 g_CondorCamAngle0;
extern s16 g_CondorSpawnPending;
extern u16 g_CondorAimAngle;
extern s16 g_CondorCamStep;
extern s16 g_CondorPlacedSlot;
extern s16 g_CondorNextPhase;
extern s16 g_CondorBufDirty0;
extern s16 g_CondorBufDirty1;
extern s16 g_CondorPhase;
extern s16 g_CondorDyingActive;
extern s16 g_CondorDyingIdx;
extern s16 g_CondorFlashTimer;
extern s16 g_CondorBannerY;
extern s16 g_CondorDuelAbort;
extern s16 g_CondorBoxX;
extern s16 g_CondorBoxY;
extern s16 g_CondorBoxW;
extern s16 g_CondorBoxH;
extern s16 g_CondorMenuCursor;
extern s16 g_CondorConfirmY;
extern s16 g_CondorMenuOffsetX;
extern s16 g_CondorMenuOffsetY;
extern s16 g_CondorMenuOpen;
extern s16 g_CondorPreviewCount;
extern s32 g_CondorAllyCount;
extern s32 g_CondorEnemyCount;
extern s32 g_CondorEnemyWaveIdx;
extern s32 g_CondorNavTriCount;
extern s32 g_CondorFrontlinePct;
extern s32 g_CondorDeployLineY;
extern s32 g_CondorUnitCost;
extern s32 g_CondorFunds;
extern s32 g_CondorLineStepX;
extern s32 g_CondorLineStepY;
extern s32 g_CondorLineStepAbsX;
extern s32 g_CondorLineStepAbsY;
extern s32 g_CondorLineDx;
extern s32 g_CondorLineDy;
extern s32 g_CondorLineErrX;
extern s32 g_CondorLineErrY;
extern s32 g_CondorLineSignX;
extern s32 g_CondorLineSignY;
extern u8 g_CondorCmdCount;
extern u8 g_CondorCmd0;
extern u8 g_CondorCmd1;
extern u8 g_CondorCmd2;
extern u8 g_CondorOrderType;
extern s32 g_CondorSpawnTimer;
extern u16 g_CondorMinuteTimer;
extern u16 g_CondorFrameTimer;
extern s16 g_CondorAnimTick;
extern s16 g_CondorEndFlag;
extern s16 g_CondorIntroStep;
extern u16 g_CondorMapLight; // of the map while the battle starts
extern s16 g_CondorCursorSpeed; // steps in a frame when it moves by itself
extern s16 g_CondorCursorMaxSpeed;
extern s16 g_CondorNextCurUnit;
extern s16 g_CondorBannerEnd;
extern u16 g_CondorOrderTimer;
extern s16 g_CondorPauseStage;
extern u16 g_CondorPausePhase;
extern u16 g_CondorPauseX;
extern u16 g_CondorPauseY;
extern s16 g_CondorSpeedStep;
extern s16 g_CondorRangeRadius;
extern s16 g_CondorNextSpawnSec;
extern s16 g_CondorCurTimeSec;
extern CondorPopup g_CondorPopups[16];
extern u8 g_CondorPadBufA[];
extern u8 g_CondorPadBufB[];
extern VECTOR g_CondorBgTrans;
extern s16 g_CondorPreviewAngle;

s16 CondorFindOrderTargets(CondorPoint* point);
s16 CondorFindOverlaps(CondorUnit* self, s16 start, s16 end);
s16 CondorFindNearestHit(CondorUnit* self, s16 start, s16 end);
void CondorCountOverlaps(CondorUnit* self, s16 start, s16 end);
s16 CondorOverlapAt(CondorUnit* self, s16 index);
void CondorInitPopupDigits(s32 slot, s32 value);
void CondorDrawUnitHpText(void);
void CondorPlaySound(s16 sound, s16 pan);
s16 CondorDirToAngle(s16* vel);
void CondorAngleToVector(s32 angle);
void CondorShowUnitFrame(CondorUnit* unit);
void CondorBuildUnitMesh(CondorUnit* unit, s16 slot);
void CondorAdvancePath(CondorUnit* unit);
s16 CondorInitUnit(CondorUnit* unit, CondorSpawn* spawn, s32 slot, CondorPoint* point);
void CondorApplyDamage(CondorUnit* target);
s16 CondorHitEnemies(CondorUnit* weapon);
s16 CondorHitAllies(CondorUnit* weapon);
s32 CondorAddExplosion(CondorUnit* unit);
s16 CondorSpawnProjectile(CondorUnit* unit, s16 type);
void CondorUploadName(s16 type, s16 index);
void CondorLoadFile(s32 index, s32 unused, u_long* dst);
void CondorLoadFileLzs(s32 index, s32 unused, u_long* dst);
void CondorStepEffectAnim(CondorUnit* unit);
void CondorApplyVelocity(CondorUnit* unit);
s16 CondorDuel(s32 index, s32 other);
void CondorHealUnit(CondorUnit* unit);
void CondorUpdateUnitMove(CondorUnit* unit);
void CondorStopBattleSfx(void);
s32 CondorPointInTri(CondorNavTri* tri, s16 x, s16 y);
s16 CondorFindNav(CondorUnit* unit);
s32 CondorResetUnitAnim(CondorUnit* unit);
void CondorUpdateUnitCounts(void);

// The pictures of the texts, in rows of 32 words.
typedef u32 CondorPicture[32];
#define CONDOR_TEXTS ((CondorPicture*)0x80190040)
#define CONDOR_NAMES ((CondorPicture*)0x80199040)
#define CONDOR_DIGITS ((CondorPicture*)0x80198880)
#define CONDOR_PORTRAITS 0x801A8040
#define CONDOR_BIG_DIGITS ((CondorPicture*)0x80198080)

extern s16 g_CondorDigitCount; // digits written before this one
extern u32 g_CondorNumber;     // what is left of the number

u8 CondorNextDigit(u32 unit);

#endif
