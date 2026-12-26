#ifndef FIELD_PRIVATE_H
#define FIELD_PRIVATE_H
#include <game.h>
#include "main/cd.h"
#include "main/sysmenu.h"

// Sizes in the tables after the header, see FieldScriptHeader
#define ENTITY_NAME_SIZE 8
#define ENTITY_SCRIPTS_SIZE (SCRIPTS_PER_ENTITY * 2)

typedef char FieldEntityName[ENTITY_NAME_SIZE];
#define GET_ENTITY_NAME(entityId) (((FieldEntityName*)(g_FieldScripts + 1))[entityId])

// Reads two bytes. The addresses are added as numbers, additions to a pointer do not match.
#define GET_FIELD_SCRIPT_OFFSET(dst, scriptOffset, entityDataOffset, extrasHeaderSize)                                 \
    (dst) = *((u8*)((scriptOffset) + (entityDataOffset) + (extrasHeaderSize) + (u_long)g_FieldScripts) +               \
              sizeof(FieldScriptHeader));                                                                              \
    (dst) |= *((u8*)((scriptOffset) + ((entityDataOffset) + (u_long)g_FieldScripts) + (extrasHeaderSize)) +            \
               sizeof(FieldScriptHeader) + 1)                                                                          \
             << 8

#define NO_MODEL 0xFF  // in g_EntityToModel: the entity has no model
#define NO_ENTITY 0xFF // in g_FieldScriptSyncWaitEntity: nobody waits

// Entities of a map: 48 at most, with 16 scripts each. A script runs on one of 8 priorities.
#define SCRIPTS_PER_ENTITY 16

// Positions have 12 fraction bits.
#define TO_FIXED(x) ((x) << 12)
#define FROM_FIXED(x) ((x) >> 12)

#define NUM_BG_GROUPS 32   // groups of background tiles that the scripts show and hide
#define PALETTE_VRAM_Y 480 // the palettes of the map

// Bits of g_DebugLevel and g_DebugActorFlags: where the event debugger prints.
#define DEBUG_PAGE 1   // on the debug pages
#define DEBUG_WINDOW 2 // in the debug window
#define DEBUG_ANY 3
#define DEBUG_TRACED_ONLY 4 // only for the actors marked in g_DebugActorTraced

// Priority of the main script of an entity; 0 is the highest.
#define LOWEST_PRIORITY 7

// FieldEntity.ActionState
enum { ACTION_START, ACTION_RUNNING, ACTION_DONE };

// Animations that every walking model has.
enum { ANIM_STAND, ANIM_WALK, ANIM_RUN };

typedef enum {
    DEBUG_PAGE_ERROR,
    DEBUG_PAGE_CTRL,
    DEBUG_PAGE_VALUES,
    DEBUG_PAGE_WORD, // current opcode and its arguments
    DEBUG_PAGE_ACTOR,
    DEBUG_PAGE_MENU,
    NUM_DEBUG_PAGES
} FieldDebugPageId;

// g_FieldDebugRunMode, numbered as the rows of the debug menu, from 1.
typedef enum {
    DEBUG_RUN_GO = 4,
    DEBUG_RUN_STOP,
    DEBUG_RUN_STEP,
} FieldDebugRunMode;

#define NUM_WINDOWS 4
#define WINDOW_MIN_SIZE 8 // while it opens and closes

typedef struct {
    u8 parameter;
    u8 state;
} FieldBgAnimEntry;

typedef struct {
    s32 layer1Offset;
    s32 texturePageOffset;
    s32 layer2Offset;
    s16 data[1];
} FieldTilemap;

typedef struct {
    OT_TYPE ot[4096];     // 0x00000: Main scene ordering table
    OT_TYPE otSceneDrenv; // 0x04000: Scene draw environment OT entry
    DR_ENV sceneDrenv;    // 0x04004: Main scene draw environment
    u8 pad[0x1800];
    SPRT_16 bg1[1792];             // 0x05844: Background sprites
    FieldBgAnimEntry bgAnim[1792]; // 0x0c844: Background animation data
    DR_MODE bgDm[1024];            // 0x0d644: Background draw mode packets
    OT_TYPE otUi;                  // 0x10644: UI ordering table
} FieldRenderData;

typedef struct {
    s16 access1;
    s16 access2;
    s16 access3;
} FieldWalkmeshAccess;

typedef struct {
    s32 triangleCount;
    SVECTOR triangles[1];
    /*
    SVECTOR triangles[triangleCount][3];
    FieldWalkmeshAccess[triangleCount];
    */
} FieldWalkmesh;

// Files of a set in g_FieldFileInfo.
enum { FILE_MIM, FILE_SCRIPTS, FILE_TILEMAP, FILE_CAMERA, FILE_WALKMESH, FILE_MODELS, NUM_MAP_FILES };

#define FIELD_FILE_SECTOR(set, file) g_FieldFileInfo[(set) * NUM_MAP_FILES * 2 + (file) * 2]
#define FIELD_FILE_SIZE(set, file) g_FieldFileInfo[(set) * NUM_MAP_FILES * 2 + (file) * 2 + 1]

typedef struct {
    u16 fileSet; // see FIELD_FILE_SECTOR
    FieldCameraRange cameraRange;
    u8 controlDirection;
    u8 pad;
} FieldMapInfo;

// One of the pictures of a MIM file.
typedef struct {
    u_long* data;
    u32 size;
    s16 x;
    s16 y;
    u16 width;
    u16 height;
    u16 tpage;
    u16 pad;
} FieldMimBlock;

typedef struct {
    FieldMimBlock palette;
    FieldMimBlock image1;
    u8 pad[0x1C];
    FieldMimBlock image2;
} FieldMim;

// Where the files of the current map are loaded, and the packets of its models.
#define FIELD_MIM ((u_long*)0x80120000)
#define FIELD_PACKETS ((u8*)0x80160000)
#define FIELD_WALKMESH ((FieldWalkmesh*)0x801A0000)
#define FIELD_TILEMAP ((FieldTilemap*)0x801A4000)
// The offsets in the tilemap header count bytes from its start.
#define FIELD_TILEMAP_BYTES ((u8*)0x801A4000)
#define FIELD_CAMERA ((FieldCamera*)0x801AFF00)
#define FIELD_SCRIPTS ((FieldScriptHeader*)0x801B0000)
#define FIELD_FACE_TEXTURES ((u8*)0x801B8000)
#define FIELD_MODELS ((FieldModelData*)0x801C0000)

typedef struct {
    s16 length;
    s8 parentIndex;
    s8 hasPart;
} FieldModelBone;

// Which rows of FieldModelAnimation.rotations and .translations a bone uses, -1 for none.
typedef struct {
    s8 rotationX;
    s8 rotationY;
    s8 rotationZ;
    s8 translationZ;
    s8 translationX;
    s8 translationY;
    s8 pad[2];
} FieldModelTrack;

typedef struct {
    u16 frameCount;
    u8 pad[6];
    FieldModelTrack* tracks;
    u8* rotations;
    s16* translations;
} FieldModelAnimation;

typedef struct {
    s16 x;
    s16 y;
    s16 width;
    s16 height;
    u16 pad;
    u16 abr;
    u16 tp;
    s16 clutX;
    s16 clutY;
    s16 clutWidth;
    s16 clutHeight;
    u_long* clut;
    u_long* image;
} FieldModelTexture;

// Vertex numbers of a polygon. In the textured triangles the last one is the texture.
typedef union {
    u32 packed;
    u8 index[4];
} FieldModelVertices;

// The colours of the polygons have the number of a normal in their highest byte.
typedef struct {
    FieldModelVertices vertices;
    u8 texture;
    u8 pad[3];
    u32 colors[4];
    u16 texCoords[4];
} FieldModelPolyGT4;

typedef struct {
    FieldModelVertices vertices;
    u8 texture;
    u8 pad[3];
    u32 color;
    u16 texCoords[4];
} FieldModelPolyFT4;

typedef struct {
    FieldModelVertices vertices;
    u32 colors[3];
    u16 texCoords[3];
    u16 pad;
} FieldModelPolyGT3;

typedef struct {
    FieldModelVertices vertices;
    u32 color;
    u16 texCoords[3];
    u16 pad;
} FieldModelPolyFT3;

typedef struct {
    FieldModelVertices vertices;
    u32 color;
} FieldModelPolyF3;

typedef struct {
    FieldModelVertices vertices;
    u32 colors[3];
} FieldModelPolyG3;

typedef struct {
    FieldModelVertices vertices;
    u32 color;
} FieldModelPolyF4;

typedef struct {
    FieldModelVertices vertices;
    u32 colors[4];
} FieldModelPolyG4;

typedef struct {
    u16 vertexCount;
    u16 polyF3Count;
    u16 polyG3Count;
    u16 polyFT3Count;
    u16 polyGT3Count;
    u16 polyF4Count;
    u16 polyG4Count;
    u16 polyFT4Count;
    u16 polyGT4Count;
    s16 boneIndex;
    u16 visible;
    u16 pad;
    SVECTOR* vertices;
    FieldModelPolyF3* polyF3;
    FieldModelPolyG3* polyG3;
    FieldModelPolyFT3* polyFT3;
    FieldModelPolyGT3* polyGT3;
    FieldModelPolyF4* polyF4;
    FieldModelPolyG4* polyG4;
    FieldModelPolyFT4* polyFT4;
    FieldModelPolyGT4* polyGT4;
    u8* packets[2]; // for the two render buffers
} FieldModelPart;

typedef struct {
    u16 visible;
    s16 parentId; // -1 when the model stands on its own
    u16 partCount;
    u16 boneCount;
    u16 textureCount;
    u16 animationCount;
    u8 pad0[4];
    s32 translationX;
    s32 translationY;
    s32 translationZ;
    u8 rotationX;
    u8 rotationY;
    u8 rotationZ;
    u8 pad1;
    FieldModelPart* parts;
    MATRIX* partMatrices;
    FieldModelBone* bones;
    FieldModelAnimation* animations;
    FieldModelTexture* textures;
} FieldModel;

typedef struct {
    u16 modelCount;
    u16 pad;
    FieldModel* models;
} FieldModelData;

typedef void (*KawaiFunc)(FieldModel* model);
#define NUM_KAWAI_FUNCS 5

// What the functions of field_kawai_char_model.c and FieldModelAddToRender take besides the model.
typedef struct {
    u8 bufferIndex; // which of the packets to change
    u8 pad0[2];
    u8 mode; // of KawaiColorBelowLevelToModel: 1 = compare every vertex, not the average of the polygon
    MATRIX light;
    MATRIX lightColor;
    s32 backColor[3];
    FieldRenderData* renderData;
    s32 pad1;
    KawaiFunc* funcs; // never read, like their number
    s16 funcCount;
    s16 r;
    s16 g;
    s16 b;
    s16 level;
} KawaiState;

// Pictures of g_FieldFaceTextureData for one look of a face, -1 for none.
typedef struct {
    s8 left;
    s8 right;
} FieldEyeTextures;

typedef struct {
    s16 x;
    s16 y;
    s16 width;
    s16 height;
    u8 r;
    u8 g;
    u8 b;
    u8 pad;
    s16 nextRow;   // where AddStrNextDebugRow writes
    s16 cursorRow; // from 1; 0 = none, the row written last is marked
    char text[16][16];
    u8 state;
} FieldDebugPage; /* size = 0x112 */

// main
extern MovieFrameHeader* g_MovieFrameHeader;
extern DRAWENV* g_CurrentDrawEnv;
extern DISPENV* g_CurrentDispEnv;
extern DRAWENV g_DrawEnvs[2];
extern DISPENV g_DispEnvs[2];
extern OT_TYPE g_FadeOT[2];
extern volatile s16 g_FadeLevel; // 0 to 128
extern volatile s16 g_FadeType;  // enum FieldFadeType
extern s32 g_CameraCenterX;
extern s32 g_CameraCenterY;
extern s16 g_CameraScrollX;
extern s16 g_CameraScrollY;
extern s16 g_CameraScrollEnabled;
extern s16 g_CameraScrollCurrentStep;
extern s16 g_CameraScrollNumSteps;
extern s16 g_CameraScrollStartX;
extern s16 g_CameraScrollTargetX;
extern s16 g_CameraScrollStartY;
extern s16 g_CameraScrollTargetY;
// The right and the bottom edge of the part of the map that is on the screen
extern s16 g_FieldBgViewEndX;
extern s16 g_FieldBgViewEndY;
extern s16 g_FieldFileSet;
extern FieldCamera* g_FieldCamera;
extern u8 g_FieldDebugErrorShown;
extern u8 g_DebugCtrlPageOn;
extern s8 g_DebugLastActor; // only written
extern u8 g_DebugStepRequest;
extern s32 g_DebugStepCount;
extern u8 g_FieldDebugRunMode;
extern u8 g_FieldDebugMenuCursor;   // only written, like the next one
extern u8 g_FieldDebugMenuFirstRow;
extern u8 g_FieldDebugValueFlags; // DEBUG_PAGE and DEBUG_WINDOW for the values on DEBUG_PAGE_VALUES
extern u8 g_FieldMemoryBank1[256];
extern u8 g_FieldMemoryBank2[256];
extern u8 g_FieldTempVars[256]; // second bank of variables that only last while the map is loaded
extern u8 g_FieldModelAnimEndFrame[MAX_ENTITIES];
extern u8 g_FieldSavedScriptIds[MAX_ENTITIES][NUM_SCRIPT_PRIORITIES];

// field
extern s32 g_FieldFileInfo[]; // sector and size of every file of every file set
extern FieldMapInfo g_FieldMapInfo[];
extern FieldModelData* g_FieldModelData;
extern void* g_FieldMovieBuffer;
extern KawaiState g_KawaiState;
extern s16 g_FieldSinCosTable[256][2]; // sine and cosine of a direction
extern u16 g_DirAngleTable[92];
extern KawaiFunc g_KawaiFuncs[NUM_KAWAI_FUNCS];
extern s32 (*g_FieldOpcodes[256])(void);
extern u8* g_FieldFaceTextureData;
extern FieldEyeTextures g_FieldEyeTextures[][7]; // by model
extern s8 g_FieldMouthTextures[][2];
extern SVECTOR g_FieldNormals[]; // normals that the model colours refer to
extern s32 g_FieldDebugWork[5];
extern FieldDebugPage g_FieldDebugPages[NUM_DEBUG_PAGES];
extern SPRT_8 g_FieldDebugChars[2][416];
extern LINE_F3 g_FieldDebugLines[2][24];
extern DR_MODE g_FieldDebugModes[2][NUM_DEBUG_PAGES];
extern OT_TYPE g_FieldDebugOt[2][NUM_DEBUG_PAGES + 1];
extern s32 g_FieldDebugFlag;
extern char g_DebugText[];
extern SVECTOR* g_WalkmeshTriangles;
extern char g_DebugMessageBuffer[];
extern s32 g_PlayerScreenDepth;
extern s32 g_FieldBgWork;
extern FieldRenderData g_FieldRenderData[2];
extern u32 g_FieldKeyState;
extern FieldWalkmeshAccess* g_WalkmeshAccesses;
extern s32 g_ScanlineBeforeDrawSync;
extern s32 g_ScanlineAfterDrawSync;
extern volatile s16 g_FieldMoviePlaying; // 1 from the start of a movie to its end
extern char g_FieldDebugDigits[16];
extern char g_FieldDebugActorLabel[];
extern char g_FieldDebugWordLabel[];
extern s16 g_FieldBgSpriteToDrawModeOffset;
extern u8 g_DebugActorTraced[MAX_ENTITIES];

// field_main.c
void FieldInitCurrentMap(void);
void FieldSelectFileSet(void);

// field_loop.c
void FieldMainLoop(void);

// field_bg.c
s32 FieldCalcLinearStep(s32 start, s32 target, s32 duration, s32 step);
s32 FieldCalcEaseInOut(s32 start, s32 target, s32 duration, s32 step);
void FieldBGScrollInit(void);
void FieldBGScrollUpdate(void);
s32 FieldCalcWorldToScreenPos(SVECTOR* worldPos, SVECTOR* screenPos);
void FieldBGUpdateDrawenv(FieldRenderData* renderData);
void FieldBackgroundInitPackets(SPRT_16* sprite16, FieldBgAnimEntry* anim, DR_MODE* mode);
void AddBackgroundToRender(OT_TYPE* ot, SPRT_16* sprite16, FieldBgAnimEntry* anim, DR_MODE* mode);

// field_fade.c
void SysFadeInitPoly(void);
void SysFadeUpdate(void);

// field_entity.c
void FieldEntityInitPos(void);
void FieldEntityMovementUpdate(u32 activeKeys, s32 id);

// field_camera.c
void FieldModelLoadAndInit(void);
void FieldModelUpdateAndRender(FieldRenderData* renderData);
void FieldCameraAssign(void);
void FieldUpdateMovieStream(void);
void FieldLoadMimToVram(s32 unused1, u_long* data);
u32 FieldButtonsUpdate(s32* centerX, s32* centerY);

// field_kawai_char_model.c
void KawaiAddColorToModel(FieldModel* model);
void KawaiColorBelowLevelToModel(FieldModel* model);
void KawaiLoadEyesMouthTexToVram(s32 modelId, u32 faces);
void KawaiAddColorWrapToModel(FieldModel* model);
void KawaiLightingApplyToModel(FieldModel* model);
void KawaiScaleColorToModel(FieldModel* model);

// field_event.c
void FieldEventInit(FieldState* fieldState, FieldEntity* fieldEntities, FieldScriptHeader* fieldScripts);
void FieldEventUpdate(OT_TYPE* ot);

// field_opcodes.c
void DebugUpdateActor(s16 pageId, s16 entityId);

// field_dialog.c
void FieldWindowResetAll(void);
void FieldWindowReset(s16 window);
void FieldWindowSetStateToClose(s16 window);
// Returns nothing, but its opcode does not match with void; so too FieldDialogSetWindowHeight
s32 FieldDialogSetStyleAndFlags(s16 window, s16 style, s16 preventClose);
void FieldDialogSetValue(s16 window, s16 index, void* value);
void FieldDialogSetPosAndSize(s16 window, s16 x, s16 y, s16 width, s16 height);
void FieldDialogMove(s16 window, s16 dx, s16 dy);
s32 FieldDialogSetWindowHeight(s16 window, s16 height);
s32 FieldDialogMessageUpdateStates(s16 window, s16 message);

// field_debug.c
void FieldDebugInitBuffers(void);
void InitFieldDebugPages(void);
void FieldDebugPageInit(s16 pageId, s16 x, s16 y, s16 width, s16 height);
void FieldDebugPageSetPosSize(s16 pageId, s16 x, s16 y, s16 width, s16 height);
void FieldDebugPageResetStrings(s16 pageId);
s32 AddStrNextDebugRow(s16 pageId, const char* msg);
s32 SetStrToDebugRow(s16 pageId, s16 row, const char* str);
void FieldDebugPageSetColor(s16 pageId, u8 r, u8 g, u8 b);
void FieldDebugStringCopy(char* dst, const char* src);
void FieldDebugStringConcat(char* dest, const char* src);
void FieldDebugStringHex1(s32 val, char* msgOut);
void FieldDebugStringHex2(s32 val, char* msgOut);
void FieldDebugStringHex4(s32 val, char* msgOut);
void FieldDebugScriptsStub(FieldScriptHeader* fieldScripts);
void DebugPrintToFieldWindow(const char* str);
void FieldEventDebugError(const char* errmsg);

// field_model.c
void FieldModelLoadBsxTexToVram(FieldModelTexture* textures, u32 count);
void FieldModelAnimCalcMtrxs(FieldModel* model, MATRIX* camera, s32 animationId, s32 frame);
u8* FieldModelCreatePktsAndMtrxs(FieldModel* model, u8* buffer);

// field_model_draw.s
void FieldModelPrepareRender(FieldModel* model);

#endif
