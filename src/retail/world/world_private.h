// Names shared by the retail sources of the world map.
#ifndef WORLD_PRIVATE_H
#define WORLD_PRIVATE_H

#include <game.h>
#include <kawai.h>
#include <libgpu.h>
#include <libgte.h>

// The memory of the world map. The textures are only there until they are in the video memory; the packets of the
// models take their place.
#define WORLD_TEXTURES 0x80117000 // unpacked from the copy which the field loaded in advance
#define WORLD_MODEL_PACKETS 0x80117000
#define WORLD_DATA 0x8013A7CC                      // the file read from the disc, which begins with its size
#define WORLD_REST_TARGET 0x8013A800               // the models
#define WORLD_CHARACTER_FILE ((u_long*)0x8014A600) // the model of the leader is unpacked here
#define WORLD_CHARACTER_PACKETS ((u8*)0x8014FC00)
#define WORLD_BLOCK_DATA ((u8*)0x80156000)
#define WORLD_REST_DATA 0x80190000 // the rest of the file, when the field loaded the textures
#define WORLD_PACKETS_END ((u8*)0x801BD7FF)

#define NUM_STORED_TRIANGLES 6

typedef struct {
    struct WorldTriangle* tri;
    s16 x;
    s16 z;
} WorldStoredTriangle; // size: 0x8

enum {
    ACTOR_MOVED = 1,
    ACTOR_VISIBLE = 2,
    ACTOR_Y_SET = 4, // the height was set in this frame
    ACTOR_HIDDEN = 8,
    ACTOR_IGNORED = 0x10,
    ACTOR_HOLDS_FRAME = 0x20,
    ACTOR_FAST = 0x40,
    ACTOR_FLIES = 0x80 // keeps its own height instead of following the ground
};

enum {
    MODEL_CLOUD,
    MODEL_TIFA,
    MODEL_CID,
    MODEL_HIGHWIND,
    MODEL_WILD_CHOCOBO,
    MODEL_TINY_BRONCO,
    MODEL_BUGGY,
    MODEL_CARGO_SHIP = 8,
    MODEL_PROPELLERS,
    MODEL_DIAMOND_WEAPON,
    MODEL_ULTIMATE_WEAPON,
    MODEL_SUBMARINE = 13,
    MODEL_CHOCOBO = 19,
    MODEL_FLAG = 21,
    MODEL_NEVER_SINKS = 25,    // stands on the ground of a forest, others are lower there
    MODEL_EMERALD_WEAPON = 30, // under water, not in the first release
    MODEL_FIRST_CHOCOBO = 41,  // two more, each with a track of its own
    MODEL_SECOND_CHOCOBO
};
#define NUM_MODELS 64
#define NUM_COLLIDING_MODELS 26
#define MODEL_ZOLOM 100  // not an actor
#define CHARACTER_MASK 7 // the models of Cloud, Tifa and Cid
#define MODEL_SUBMARINE_MASK (1 << MODEL_SUBMARINE)
#define NUM_SNOW_FLAGS 3
#define NUM_MAP_MODELS 32 // those before the members; the masks of the models have a bit for each of them
#define NUM_WORLD_MODELS 43
#define MODEL_MEMBERS NUM_MAP_MODELS // the members of the party, then two chocobos
// Parameters of the effects of the model engine, and what WmCalculateBoneMatrixes applies: KAWAI_MOVE_BONES and so on
#define PACKET ((u8*)0x1F800000)
#define PACKET_BONES (*(s32*)0x1F800000)
// What comes before or after the map. Before it, WORLD_EXIT_TITLE means that a saved game was loaded.
enum { WORLD_EXIT_FIELD, WORLD_EXIT_BATTLE, WORLD_EXIT_TITLE };
// g_WorldControlMode
enum {
    CONTROL_PLAYER,
    CONTROL_CAMERA_MOVES, // with the speeds of the script
    CONTROL_CAMERA_FIXED  // does not follow the height of the ground
};
// Why the player has no control. It comes back only for the same reason, after INPUT_OFF_CHOCOBO for any.
enum {
    INPUT_OFF_LEAVING,
    INPUT_OFF_MENU,
    INPUT_OFF_BOARDING,
    INPUT_OFF_SCRIPT,
    INPUT_OFF_LOADING,
    INPUT_OFF_TRACK,
    INPUT_OFF_CHOCOBO
};
// g_WorldTrackEvent
enum {
    TRACK_EVENT_NONE,
    TRACK_EVENT_ARRIVES, // an actor comes along the track from its end
    TRACK_EVENT_LEAVES,  // the actors go away along the track
    TRACK_EVENT_CHOCOBO  // the wild chocobo walks on it
};
// g_WorldEnterState: the player gets off in the frame after the request
enum { ENTER_NONE, ENTER_REQUESTED, ENTER_LEAVES };

// Functions of the scripts, of the system and of each model
enum {
    FUNCTION_START,
    FUNCTION_END,
    FUNCTION_MAIN, // starts again when it returns
    FUNCTION_TOUCHED,
    FUNCTION_TOUCHED_OK, // while the button is held
    FUNCTION_LEFT        // the player got off
};
// More functions of the system
enum { EVENT_HIGHWIND_INSIDE = 6, EVENT_ZOLOM_BITES, EVENT_TRACK_READY, EVENT_ENTER_CRATER };

typedef struct {
    s16 script;
    u8 waitFrames;
    u8 priority;
} WorldScriptCall;

typedef struct WorldActor {
    /* 0x00 */ struct WorldActor* next;
    /* 0x04 */ struct WorldActor* collide;
    /* 0x08 */ struct WorldActor* riding;
    /* 0x0C */ VECTOR pos;
    /* 0x1C */ VECTOR previous;          // pos of the last frame
    /* 0x2C */ WorldScriptCall calls[4]; // scripts that wait for the running one
    /* 0x3C */ s16 angle;
    /* 0x3E */ u16 turn; // added to the angle, follows the direction smoothly
    /* 0x40 */ s16 direction;
    /* 0x42 */ s16 ground;
    /* 0x44 */ s16 offsetY;
    /* 0x46 */ s16 script;
    /* 0x48 */ s16 drawnGround; // lower near the horizon
    /* 0x4A */ s16 walkmesh;
    /* 0x4C */ s16 facing;
    /* 0x4E */ s16 unused4E; // only written
    /* 0x50 */ u8 model;
    /* 0x51 */ u8 flags;
    /* 0x52 */ u8 calledModel; // its script was started by this one
    /* 0x53 */ u8 frame;
    /* 0x54 */ u8 callDepth;
    /* 0x55 */ u8 walkSpeed;
    /* 0x56 */ u8 waitFrames;
    /* 0x57 */ u8 priority;  // of the running script, 0 when there is none
    /* 0x58 */ u8 speed;     // of the animation, 16 for a frame in each step
    /* 0x59 */ u8 frameTime; // what is left of the last step
    /* 0x5A */ u8 unused5A[2];
    /* 0x5C */ s8 sinkSpeed;
    /* 0x5D */ s8 animation; // 0 follows the movement
    /* 0x5E */ s8 kawaiType; // KawaiType
    /* 0x5F */ s8 fallSpeed;
    /* 0x60 */ WorldStoredTriangle triangles[NUM_STORED_TRIANGLES];
    /* 0x90 */ POLY_FT4 shadow[2];
} WorldActor; // size: 0xE0

// Where a quad lies on the ground, from the camera. The packet has room for it after the texture coordinates
#define GROUND_X(quad) ((quad)->pad1)
#define GROUND_Z(quad) ((quad)->pad2)

#define ABS(x) ((x) < 0 ? -(x) : (x))
#define PAD_ARROWS (PAD_UP | PAD_RIGHT | PAD_DOWN | PAD_LEFT)
#define DISTANCE(a, b) ((a) - (b) > 0 ? (a) - (b) : (b) - (a))
#define FULL_TURN 0x1000
#define HALF_TURN 0x800

// Sounds of ToggleAmbientSound
#define SOUND_BUGGY 492
#define SOUND_TINY_BRONCO 493

#define NUM_WORLD_POINTS 3 // positions which the scripts store

// Kinds of the ground, the low 5 bits of WorldTriangle.ground
enum {
    TERRAIN_GRASS,
    TERRAIN_FOREST,
    TERRAIN_SEA = 3,
    TERRAIN_MARSH = 7,
    TERRAIN_DESERT = 8,
    TERRAIN_SNOW = 10,
    TERRAIN_BRIDGE = 13,
    TERRAIN_ROPE_BRIDGE = 14, // swings
    TERRAIN_INLET = 18, // where the submarine is boarded and left
    TERRAIN_QUICKSAND = 24,
    TERRAIN_JUNGLE = 25,
    TERRAIN_CRATER = 27, // the Highwind flies in, nobody can get off
    TERRAIN_QUICKSAND_EDGE = 28
};

#define CHUNK_SHIFT 13
#define CHUNK_SIZE (1 << CHUNK_SHIFT)
#define CHUNK_COLUMNS 36
#define CHUNK_ROWS 28
#define WORLD_WIDTH (CHUNK_COLUMNS * CHUNK_SIZE)
#define WORLD_HEIGHT (CHUNK_ROWS * CHUNK_SIZE)

// A block of the map file holds 4 x 4 chunks.
#define BLOCK_BYTES 0xB800
#define BLOCK_SECTORS 23
#define BLOCK_COLUMNS 9
#define BLOCK_ROWS 7
#define BLOCK_LOADING_FRAMES 5

extern WorldActor* g_WorldPlayer;
extern WorldActor g_WorldSystemActor; // runs the scripts without a model
extern WorldActor* g_WorldActors;     // the first of the list

typedef struct {
    // Bit fields give other code
    s32 x;  // in the low 19 bits, then 5 bits of the model and 8 of the direction
    s32 yz; // z in the low 18 bits
} WorldSavedActor;

enum { LOADS_MAP, LOADS_MODEL = 2, LOADS_PARTY }; // kinds of loading; a higher one stops the others

enum { WORLD_MAP_OVERWORLD, WORLD_MAP_OVERWORLD_LATE, WORLD_MAP_UNDERWATER, WORLD_MAP_SNOW };
enum {
    WORLD_STATE_STARTING, // counts up from a negative number
    WORLD_STATE_RUNNING,
    WORLD_STATE_MENU,
    WORLD_STATE_ENDING,
    WORLD_STATE_SINKING,
    WORLD_STATE_SURFACING,
    WORLD_STATE_UNDERWATER, // the map to load next
    WORLD_STATE_SURFACE,
    WORLD_STATE_FIELD,
    WORLD_STATE_LEAVING
};
enum { WAIT_OFF, WAIT_START, WAIT_BLINKING, WAIT_STILL, WAIT_END }; // of the sign for slow loading

#define OVERWORLD_CEILING 2000
#define HIGHWIND_CEILING 4000

#define WORLD_OT_SIZE 0x1000
#define WORLD_OT_FAR 2500
#define DRAW_DISTANCE 30000
#define SEA_LEVEL (-3000)
#define MAX_TRIANGLES 0xD00 // of one frame
#define PALETTE_WORDS 0x200

typedef struct {
    /* 0x0000 */ DRAWENV draw;
    /* 0x005C */ DISPENV display;
    /* 0x0070 */ OT_TYPE ot[WORLD_OT_SIZE];
    /* 0x4070 */ POLY_GT3* triangles;
} WorldBuffer; // size: 0x4074

// WmSetFadeIn and WmSetFadeOut fade the screen
enum { FADE_SCREEN, FADE_SNOW1, FADE_SNOW2, NUM_FADES };
#define FADE_BLACK 1 // others fade to white

enum { MUSIC_OVERWORLD = 1, MUSIC_CHOCOBO, MUSIC_HIGHWIND, MUSIC_BATTLE, MUSIC_CHOCOBO_BATTLE };
#define FIRST_LATE_TRACK 6 // the music of the last days goes on

enum { UI_MAP_SMALL, UI_MAP_LARGE, UI_MAP_OFF }; // g_WorldUiMode
#define NUM_MARKERS 6

extern WorldBuffer* g_WorldBuffer;
extern OT_TYPE* g_WorldOt; // the nearest entry of this frame
extern s32 g_WorldState;
extern s32 g_WorldBoarding;
extern s32 g_WorldFrameSteps;
extern s32 g_WorldMapId;
extern s32 g_WorldUiMode;
extern s32 g_WorldUiModeSaved;
extern s32 g_WorldUiScale; // 8 for the small map, 24 for the large one

s32 WmAddMutexPriority(s16 priority);
s32 WmRandom(void);
s32 WmIsPcEntityMoving(void);
s32 WmGetCurrRenderBufferId(void);
s32 WmGetWmId(void);
s32 WmGetPcEntityTerrainId(void);
s32 WmGetCameraView(void);
s32 WmGetModelIdFromPcEntity(void);
void WmSetPcEntityAsActiveEntity(void);
s32 WmSetActiveEntityWithModelId(s32 model);
void WmGetPosFromActiveEntity(VECTOR* position);
void WmGetPosFromPcEntity(VECTOR* position);
void WmDebugError(s32 code);
void WmExtractLoopCoordsTopBottomParts(VECTOR* position, SVECTOR* inChunk, s16* chunkX, s16* chunkZ);
void WorldSetInputOn(s32 on, s32 reason);
s32 WorldGetControlMode(void);
s32 WorldIsHighwindRefitted(void);
void WorldResumeMapLoading(void);
s32 WmGetModelIdFromActiveEntity(void);
s16 WmGetRotFromVector(s32 x, s32 z);
s32 WmIsModelIdInMask(s32 mask, u8 model);
s32 WmIsPcEntityModelInMask(s32 mask);
s32 WorldPlayerIsFlying(void);
void WmRotateVectorByYAngle(SVECTOR* vector, s16 angle);
void WmSetFadeOut(s32 speed, s32 kind);
void WmSubmarineFloatToPlanet(void);
s32 WorldGetFogDistance(void);
s32 WorldGetCameraRoll(void);
void WorldGetCameraTarget(VECTOR* position);
s32 WorldGetEnterState(void);
s32 WorldIsPlayerOnChocobo(void);

#define NUM_BRIDGE_VERTICES 12

typedef struct {
    /* 0x0 */ s16 x;
    /* 0x2 */ s16 z;
    /* 0x4 */ s16 angle;
    /* 0x6 */ s16 swing;
    /* 0x8 */ s8 vertices[NUM_BRIDGE_VERTICES]; // -1 ends the list
} WorldBridge;                                  // size: 0x14

typedef struct {
    s16 x;
    s16 y;
    u16 triangle;
    u16 field;
    u8 directions[4]; // always the same
} WorldEntrance;      // size: 0xC

#define NUM_WORLD_LIGHTS 16

typedef struct {
    /* 0x00 */ VECTOR position;
    /* 0x10 */ CVECTOR color; // cd: is it on?
    /* 0x14 */ CVECTOR skyTop;
    /* 0x18 */ CVECTOR skyBottom;
    /* 0x1C */ s32 range;  // how far behind the radius the light ends, in units of 1024
    /* 0x20 */ s32 radius; // where it starts to fade, in the same units
} WorldLight;              // size: 0x24

extern WorldLight g_WorldLights[NUM_WORLD_LIGHTS];

// Every word is an offset in bytes from the header
typedef struct {
    /* 0x00 */ u32 rest; // only in the short file, which follows a preload
    /* 0x04 */ u32 textures;
    /* 0x08 */ u32 palettes; // then a list of images
    /* 0x0C */ u32 animations;
    /* 0x10 */ u32 scripts;
    /* 0x14 */ u32 music[7];
} WorldDataHeader;

#define SECTION(file, offset) ((u32*)(file) + ((offset) >> 2))

extern WorldEntrance g_WorldEntrances[]; // two for each field that has an entrance on the map
extern s32 g_WorldDataFiles[];
extern s32 g_WorldRestFiles[];      // what is loaded when the textures are there already
extern s32 g_WorldMapQuarters[];    // groups of four blocks, one for each position
extern s32 g_WorldCharacterFiles[]; // pairs of sector and size
extern s32 g_WorldMapFiles[];
extern s32 g_WorldScriptFiles[];
extern Yamada g_WorldFieldTableFile;

// g_WorldPlayerStep: a submarine that has dived or surfaced goes one step forward
enum { STEP_NONE, STEP_FORWARD, STEP_REQUESTED };
enum { VIEW_HIGH, VIEW_FAR, VIEW_BEHIND, VIEW_AIRSHIP };

typedef struct WorldBlock {
    struct WorldBlock* next;
    s16 id;
    s16 index;
} WorldBlock;

extern WorldBlock g_WorldBlocks[];
extern u8* g_WorldBlockData; // a place of BLOCK_BYTES for each of g_WorldBlocks
extern WorldBlock* g_WorldFreeBlocks;
extern VECTOR g_WorldScriptPoints[NUM_WORLD_POINTS];
extern WorldActor* g_WorldActiveActor;
extern WorldActor* g_WorldScriptActor;
extern s32 g_WorldScriptMoved; // only one step in each frame
extern s32 g_WorldScriptSkipsWaits;
extern u16* g_WorldScriptCode;
extern VECTOR g_WorldSavedPosition;
extern s32 g_WorldPartyJoined[2]; // models of the members who came
extern s32 g_WorldPartyLeft[2];
extern s16 g_WorldPlayerEvent; // of the ground below the player
extern s32 g_WorldCameraAngle;
extern s32 g_WorldCameraTransitionPitch;
extern s32 g_WorldCameraRoll;
extern s32 g_WorldCameraRotation;
extern s32 g_WorldCameraTargetAngle;
extern s32 g_WorldCameraTilt;
extern s32 g_WorldCameraView;
extern s32 g_WorldCanRise;
extern s32 g_WorldControlMode;
extern s32 g_WorldFlightCeiling;
extern s32 g_WorldGroundHeight;
extern s32 g_WorldInputDelay;
extern s32 g_WorldInputOn;
extern s32 g_WorldPlayerDirection;
extern s32 g_WorldPreloadedTextures;
extern s32 g_WorldScreenShift;
extern s32 g_WorldScreenTargetShift;
extern s32 g_WorldSkyVisible;
extern s32 g_WorldTiltInput;

WorldActor* WmInsertInEntityStructList(void);
s32 WmGetDistanceBetweenPoints(VECTOR* a, VECTOR* b);
s32 WmGetPcCharModelIdFromParty(void);
s32 WmScriptPopStack(void);
s32 WorldPlayerIsReady(void);
void PlayMusicTrack(s32 track);
void ToggleAmbientSound(s32 sound);
void WmInitActiveEntityStruct(s32 model);
void WmSetActiveEntityAsPcEntity(void);
void WmSetActiveEntityDirectionAndRot(s16 direction);
void WmSetActiveEntityPos(VECTOR* position);
void WmSetCamRot(s32 angle);
void WmSetCamView(s32 view);
void WmSetMusicVolume(u32 volume);
void WmSetPcEntityPosAndAltPos(VECTOR* position);
void WorldActorStartScript(s32 model, s32 function);
void WorldActorStepBack(void);
void WorldLightSelect(u32 index, s32 on);
void WorldPlayerEnter(s32 active);
void WorldPlayerGetOff(void);
void WorldPlayerSetFlying(s32 flies);
void WorldTrackRequestRestart(void);
void WorldStartEvent(s32 event);

FieldModel* WmGetModelDataByModelId(s16 model);
s16 WorldGetDirectionToLight(VECTOR* position);
void WmUiMapSetMode(s16 mode);
void WorldSetEncounters(s32 on);
void WorldSetMusicForced(s32 on);

s16 WmUiMapGetMode(void);
s32 WorldBridgeIsBlocked(void);
s32 WorldModelIsChocobo(u8 model);
void WorldSetPlayerDirection(s16 direction);

void WorldPlayerBoard(void);

void WorldSetControlMode(s32 mode);

extern s32 g_WorldCameraDistance;
extern s32 g_WorldInputReason;
extern s32 g_WorldScreenDistance;
extern s32 g_WorldShaking;

void WmSetGteColourSettings(void);
void WorldCameraFollow(VECTOR* position, s32 mode);

extern s32 g_WorldMapLoadingOn;
extern s32 g_WorldPlayerReady;
extern s32 g_WorldPlayerStep;
extern s32 g_WorldPlayerStepDistance;
extern s32 g_WorldTrackRestart;

void WorldPlayerStepBack(void);

typedef struct {
    u16 width;
    u16 height;
    u16 x;
    u16 y;
    s32 offset;
} WorldTexture;

typedef struct {
    s32 size;
    u8 count;
    WorldTexture textures[1];
} WorldTextures;

typedef struct {
    u16 id;
    u16 start;
} WorldScriptFunction;

typedef struct {
    WorldScriptFunction functions[256]; // sorted by the id
    u16 code[0x3600];
} WorldScripts;

// Shared by several files
extern WorldLight* g_WorldActiveLight;
extern s32 g_WorldBlockTimer; // frames until its triangles are unpacked
extern WorldBuffer g_WorldBuffers[2];
extern s32 g_WorldBuggyPitch;
extern s32 g_WorldBuggyRoll;
extern s32 g_WorldCameraDistances[];
extern s32 g_WorldCameraPitch;
extern s32 g_WorldCameraPitches[];
extern s32 g_WorldCameraPreviousView;
extern s32 g_WorldCameraTiltSpeed;
extern s32 g_WorldCameraTransitionDistance;
extern s32 g_WorldCameraTurnSpeed;
extern s32 g_WorldCameraZoomSpeed;
extern s32 g_WorldCharacterLoading; // or of the members
extern s32 g_WorldChocoboKind;
extern s32 g_WorldChunksFilled;
extern s32 g_WorldDanceSteps;
extern s32 g_WorldDiveSpeed;
extern s32 g_WorldFallStep;
extern s32 g_WorldFogDistance;
extern WorldBlock* g_WorldFreeBlockRequests;
extern s32 g_WorldHighwindRefitted;
extern WorldBlock* g_WorldLoadedBlocks;
extern s32 g_WorldLoadingBlock;
extern s32 g_WorldPreviousMusic;
extern s32 g_WorldProgress;
extern s32 g_WorldRise; // the way between the ground and the height of the flight
extern s32 g_WorldRiseSpeed;
extern WorldSavedActor* g_WorldSavedActors;
extern POLY_G4 g_WorldSky[2];
extern CVECTOR g_WorldSkyBottom;
extern DR_MODE g_WorldSkyModes[2];
extern CVECTOR g_WorldSkyTop;
extern MATRIX g_WorldViewOffset;
extern MATRIX g_WorldViewRotation;
extern WorldBlock* g_WorldWaitingBlockRequests;
extern WorldBlock* g_WorldWaitingBlocks;
extern s32 g_WorldWaitingFrames;

void WmAbortMapLoading(void);
void WmApplyModelLightingById(s16 id, s16 color);
WorldBlock* WmAssignRegionToNode(WorldBlock* request);
void WmCreateSkyboxOverlayRenderBuffers(void);
s16 WmDialogGetAskResult(void);
s32 WmFadeIsStopped(void);
s16 WmGetActiveEntityTotalRot(void);
s32 WmGetCurrentMusicTrack(void);
s32 WmGetHorizonCurveDrop(s32 x, s32 z);
s32 WmGetPcEntityOriginalY(void);
s32 WmGetPcEntityWalkmeshKind(void);
s32 WmGetPcEntityWalkmeshRegion(void);
void WmGetPos2FromPcEntity(VECTOR* position);
s32 WmGetRealCamRot(void);
s16 WmGetRotFromEntityToEntity(VECTOR* from, VECTOR* to);
s32 WmIsActiveEntitySeparateFromPcEntity(void);
void WmLoadTexturesToVram(WorldTextures* file);
void WmMoveActiveEntity(s32 dx, s32 dz);
void WmPrepareForRender(void);
void WmRemoveMutexPriority(s16 priority);
void WmScriptInitVariables(WorldScripts* scripts);
void WmSetActiveEntityDirection(s16 angle);
void WmSetFadeIn(s32 speed, s32 kind);
void WmSetPcEntityY(s32 y);
void WmSetTranslationVectorInScreenSpace(SVECTOR* point);
void WmUnlinkActiveEntityFromAll(void);
void WmUnlinkEntityFromAll(WorldActor* actor);
s32 WorldGetBoarding(void);
s32 WorldIsInputOn(void);
void WorldPlayerSetTilt(s16 tilt, s16 turn, s16 roll);
void WorldPrimitivesInit(void);
void WorldResetStepsAfterEntering(void);
void WorldStartBattle(s32 scene);
s32 WorldTrackIsMoving(void);

#endif
