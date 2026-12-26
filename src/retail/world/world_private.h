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
#define WORLD_DATA 0x8013A7CC                      // the unpacked file: the number of offsets, WorldDataHeader
#define WORLD_MODELS 0x8013A800                    // right after the header in that file
#define WORLD_CHARACTER_FILE ((u_long*)0x8014A600) // the model of the leader is unpacked here
#define WORLD_CHARACTER_PACKETS ((u8*)0x8014FC00)
#define WORLD_BLOCK_DATA ((u8*)0x80156000)
#define WORLD_REST_DATA 0x80190000 // the short file, when the field loaded the other images
#define WORLD_PACKETS_END ((u8*)0x801BD7FF)

#define NUM_STORED_TRIANGLES 6

typedef struct WorldTriangle WorldTriangle; // in world_chunk.h

typedef struct {
    WorldTriangle* tri;
    s16 x; // of the chunk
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
    MODEL_NEVER_SINKS = 25,   // stands on the ground of a forest, others are lower there
    MODEL_RUBY_WEAPON = 29,   // not in the first release
    MODEL_EMERALD_WEAPON,     // under water, not in the first release
    MODEL_FIRST_CHOCOBO = 41, // two more, each with a place of its own on the track
    MODEL_SECOND_CHOCOBO
};
#define NUM_MODELS 64
#define NUM_COLLIDING_MODELS 26
#define MODEL_ZOLOM 100 // not an actor
#define CHARACTER_MASK (1 << MODEL_CLOUD | 1 << MODEL_TIFA | 1 << MODEL_CID)
#define MODEL_SUBMARINE_MASK (1 << MODEL_SUBMARINE)
#define NUM_SNOW_FLAGS 3
#define NUM_MAP_MODELS 32 // those before the members; the masks of the models have a bit for each of them
#define NUM_WORLD_MODELS 43
#define MODEL_MEMBERS NUM_MAP_MODELS // the members of the party, then two chocobos
// Parameters of the effects of the model engine, and what KawaiBuildBoneMatrices applies: KAWAI_MOVE_BONES and
// so on
#define PACKET ((u8*)0x1F800000)
#define PACKET_BONES (*(s32*)0x1F800000)
// g_WorldControlMode
enum {
    CONTROL_PLAYER,
    CONTROL_CAMERA_MOVES, // with the speeds of the script
    CONTROL_CAMERA_FIXED  // does not follow the player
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
// g_WorldEnterState: the request waits for the landing, then ENTER_LEAVES lasts until the player gets off a frame later
enum { ENTER_NONE, ENTER_REQUESTED, ENTER_LEAVES };

// Functions of the scripts, of the system and of each model
enum {
    FUNCTION_START,
    FUNCTION_END,
    FUNCTION_MAIN, // starts again when it returns
    FUNCTION_TOUCHED,
    FUNCTION_TOUCHED_OK, // while the button is held
    FUNCTION_LEFT        // the player got off, or the actor has come along the track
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
    /* 0x08 */ struct WorldActor* rider; // the one on it, or the propellers of the Highwind
    /* 0x0C */ VECTOR pos;
    /* 0x1C */ VECTOR previous;          // pos of the last frame
    /* 0x2C */ WorldScriptCall calls[4]; // scripts that wait for the running one
    /* 0x3C */ s16 angle;                // follows the direction smoothly
    /* 0x3E */ u16 turn;                 // added to the angle: the way around an obstacle, also smooth
    /* 0x40 */ s16 direction;            // where it looks
    /* 0x42 */ s16 ground;               // height of the ground below
    /* 0x44 */ s16 offsetY;              // only for the drawing
    /* 0x46 */ s16 script;               // the next word of the code, 0 when none runs
    /* 0x48 */ s16 drawnGround;          // lower near the horizon
    /* 0x4A */ s16 walkmesh;             // ground and flags of the triangle below
    /* 0x4C */ s16 walkDirection;        // of the steps in the scripts, which can also go backwards
    /* 0x4E */ s16 unused4E;             // only written
    /* 0x50 */ u8 model;
    /* 0x51 */ u8 flags;
    /* 0x52 */ u8 calledModel; // its script was started by this one
    /* 0x53 */ u8 frame;
    /* 0x54 */ u8 callDepth;
    /* 0x55 */ u8 walkSpeed; // 16 times as fast with ACTOR_FAST
    /* 0x56 */ u8 waitFrames;
    /* 0x57 */ u8 priority;      // of the running script, 0 for FUNCTION_START to FUNCTION_MAIN and when there is none
    /* 0x58 */ u8 frameDuration; // of the animation, in sixteenths of a step; below 16 it stops
    /* 0x59 */ u8 frameTime;     // steps since the last frame
    /* 0x5A */ u8 unused5A[2];
    /* 0x5C */ s8 sinkSpeed;                                        // of offsetY
    /* 0x5D */ s8 animation;                                        // 0 follows the movement, below 0 the first one
    /* 0x5E */ s8 kawaiType;                                        // KawaiType
    /* 0x5F */ s8 riseSpeed;                                        // of pos.vy, falls when it is negative
    /* 0x60 */ WorldStoredTriangle triangles[NUM_STORED_TRIANGLES]; // the last ones it stood on
    /* 0x90 */ POLY_FT4 shadow[2];
} WorldActor; // size: 0xE0

#define DEFAULT_FRAME_DURATION 32 // two steps for each frame of an animation

// Where a quad lies on the ground, from the camera target. The packet has room for it after the texture coordinates
#define GROUND_X(quad) ((quad)->pad1)
#define GROUND_Z(quad) ((quad)->pad2)

#define ABS(x) ((x) < 0 ? -(x) : (x))
#define PAD_ARROWS (PAD_UP | PAD_RIGHT | PAD_DOWN | PAD_LEFT)
#define DISTANCE(a, b) ((a) - (b) > 0 ? (a) - (b) : (b) - (a))
#define FULL_TURN 0x1000
#define HALF_TURN 0x800

// Sounds of ToggleAmbientSound
#define SOUND_BUGGY SFX_1EC
#define SOUND_TINY_BRONCO SFX_1ED

#define NUM_WORLD_POINTS 3 // positions which the scripts store

// Kinds of the ground, the low 5 bits of WorldTriangle.ground
enum {
    TERRAIN_GRASS,
    TERRAIN_FOREST,
    TERRAIN_SEA = 3,
    TERRAIN_FORD, // shallow water, which the buggy can cross
    TERRAIN_MARSH = 7,
    TERRAIN_DESERT = 8,
    TERRAIN_SNOW = 10,
    TERRAIN_RIVERSIDE, // between the ford and the dry ground
    TERRAIN_BRIDGE = 13,
    TERRAIN_ROPE_BRIDGE = 14, // swings
    TERRAIN_INLET = 18,       // where the submarine is boarded and left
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
#define BLOCK_SHIFT (CHUNK_SHIFT + 2)
#define BLOCK_SIZE (1 << BLOCK_SHIFT)
#define BLOCK_BYTES 0xB800
#define BLOCK_SECTORS 23
#define BLOCK_COLUMNS 9
#define BLOCK_ROWS 7
#define BLOCK_PAUSE 5 // after a block until the next one is read, times g_WorldFrameSteps: in frames

extern WorldActor* g_WorldPlayer;
extern WorldActor g_WorldSystemActor; // runs the scripts without a model
extern WorldActor* g_WorldActors;     // the first of the list

typedef struct {
    // Bit fields give other code
    s32 xModelDir; // x in the low 19 bits, then 5 bits of the model and 8 of the direction
    s32 yz;        // z in the low 18 bits, then y
} WorldSavedActor;

enum { LOADS_MAP, LOADS_MODEL = 2, LOADS_PARTY }; // kinds of loading; a higher one stops the lower

enum { WORLD_MAP_OVERWORLD, WORLD_MAP_UNUSED, WORLD_MAP_UNDERWATER, WORLD_MAP_SNOW }; // the map of 1 is an empty file
enum {
    WORLD_STATE_STARTING, // counts up from FIRST_FRAME, then WORLD_STATE_RUNNING follows at once
    WORLD_STATE_RUNNING,
    WORLD_STATE_MENU,
    WORLD_STATE_ENDING,
    WORLD_STATE_SINKING,
    WORLD_STATE_SURFACING,
    WORLD_STATE_UNDERWATER, // the map to load next
    WORLD_STATE_SURFACE,
    WORLD_STATE_FIELD, // starts the map again, as if the player came from a field
    WORLD_STATE_LEAVING
};
enum { WAIT_OFF, WAIT_START, WAIT_BLINKING, WAIT_STILL, WAIT_END }; // of the sign for slow loading

#define OVERWORLD_CEILING 2000
#define HIGHWIND_CEILING 4000

#define WORLD_OT_SIZE 0x1000
#define WORLD_OT_FAR 2500 // the sky; what is farther away is not drawn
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

// WorldSetFadeIn and WorldSetFadeOut fade the screen
enum { FADE_SCREEN, FADE_SNOW1, FADE_SNOW2, NUM_FADES };
#define FADE_BLACK 1 // others fade to white

enum { MUSIC_OVERWORLD = 1, MUSIC_CHOCOBO, MUSIC_HIGHWIND, MUSIC_BATTLE, MUSIC_CHOCOBO_BATTLE };
#define NUM_WORLD_TRACKS 7
#define FIRST_LATE_TRACK 6 // the music of the last days goes on

enum { UI_MAP_SMALL, UI_MAP_LARGE, UI_MAP_OFF }; // g_WorldUiMode
#define NUM_MARKERS 6

extern WorldBuffer* g_WorldBuffer;
extern OT_TYPE* g_WorldOt; // the nearest entry of this frame
extern s32 g_WorldState;
extern s32 g_WorldBoarding; // 1: a vehicle takes off, -1: it lands, 0: neither
extern s32 g_WorldFrameSteps;
extern s32 g_WorldMapId;
extern s32 g_WorldUiMode;
extern s32 g_WorldUiModeSaved;
extern s32 g_WorldUiScale; // 8 for the small map, 24 for the large one

s32 WorldAddMutexPriority(s16 priority);
s32 WorldRandom(void);
s32 WorldIsPcEntityMoving(void);
s32 WorldGetCurrRenderBufferId(void);
s32 WorldGetMapId(void);
s32 WorldGetPcEntityTerrainId(void);
s32 WorldGetCameraView(void);
s32 WorldGetModelIdFromPcEntity(void);
void WorldSetPcEntityAsActiveEntity(void);
s32 WorldSetActiveEntityWithModelId(s32 model);
void WorldGetPosFromActiveEntity(VECTOR* position);
void WorldGetPosFromPcEntity(VECTOR* position);
void WorldDebugError(s32 code);
void WorldExtractLoopCoordsTopBottomParts(VECTOR* position, SVECTOR* inChunk, s16* chunkX, s16* chunkZ);
void WorldSetInputOn(s32 on, s32 reason);
s32 WorldGetControlMode(void);
s32 WorldIsHighwindRefitted(void);
void WorldResumeMapLoading(void);
s32 WorldGetModelIdFromActiveEntity(void);
s16 WorldGetRotFromVector(s32 x, s32 z);
s32 WorldIsModelIdInMask(s32 mask, u8 model);
s32 WorldIsPcEntityModelInMask(s32 mask);
s32 WorldPlayerIsFlying(void);
void WorldRotateVectorByYAngle(SVECTOR* vector, s16 angle);
void WorldSetFadeOut(s32 speed, s32 kind);
void WorldSubmarineFloatToPlanet(void);
s32 WorldGetFogDistance(void);
s32 WorldGetCameraRoll(void);
void WorldGetCameraTarget(VECTOR* position);
s32 WorldGetEnterState(void);
s32 WorldIsPlayerOnChocobo(void);

#define NUM_BRIDGE_VERTICES 12

typedef struct {
    /* 0x0 */ s16 x; // of the middle, in the chunk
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

// Every word is an offset in bytes from the header. The short file, which follows a preload, lacks some of the images
typedef struct {
    /* 0x00 */ u32 models;
    /* 0x04 */ u32 textures;
    /* 0x08 */ u32 palettes; // then a list of images
    /* 0x0C */ u32 animations;
    /* 0x10 */ u32 scripts;
    /* 0x14 */ u32 music[NUM_WORLD_TRACKS];
} WorldDataHeader;

#define SECTION(file, offset) ((u32*)(file) + ((offset) >> 2))

extern WorldEntrance g_WorldEntrances[]; // two places for each entrance of the map
extern s32 g_WorldDataFiles[];
extern s32 g_WorldRestFiles[];      // what is loaded when the textures are there already
extern s32 g_WorldMapQuarters[];    // groups of four blocks, one for each position
extern s32 g_WorldCharacterFiles[]; // pairs of sector and size
extern s32 g_WorldMapFiles[];
extern s32 g_WorldScriptFiles[];
extern Yamada g_WorldFieldTableFile;

// g_WorldPlayerStep: a submarine that has dived or surfaced goes forward when its place is not free
enum { STEP_NONE, STEP_FORWARD, STEP_REQUESTED };
enum { VIEW_HIGH, VIEW_LOW, VIEW_BEHIND, VIEW_AIRSHIP }; // VIEW_LOW: near, but never turned; nothing selects it

typedef struct WorldBlock {
    struct WorldBlock* next;
    s16 id;    // column + row * BLOCK_COLUMNS
    s16 index; // of a request: its place in g_WorldBlocks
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
extern s32 g_WorldCameraRotation; // only written
extern s32 g_WorldCameraTargetAngle;
extern s32 g_WorldCameraTilt;
extern s32 g_WorldCameraView;
extern s32 g_WorldCanRise;
extern s32 g_WorldControlMode;
extern s32 g_WorldFlightCeiling;
extern s32 g_WorldCameraTargetHeight; // height of what the camera looks at, follows the player
extern s32 g_WorldInputDelay;         // always 0
extern s32 g_WorldInputOn;
extern s32 g_WorldPlayerDirection;
extern s32 g_WorldPreloadedTextures;
extern s32 g_WorldScreenShift;
extern s32 g_WorldScreenTargetShift;
extern s32 g_WorldSkyVisible;
extern s32 g_WorldTiltInput;

WorldActor* WorldInsertInEntityStructList(void);
s32 WorldGetDistanceBetweenPoints(VECTOR* a, VECTOR* b);
s32 WorldGetPcCharModelIdFromParty(void);
s32 WorldScriptPopStack(void);
s32 WorldPlayerIsReady(void);
void PlayMusicTrack(s32 track);
void ToggleAmbientSound(s32 sound);
void WorldInitActiveEntityStruct(s32 model);
void WorldSetActiveEntityAsPcEntity(void);
void WorldSetActiveEntityDirectionAndRot(s16 direction);
void WorldSetActiveEntityPos(VECTOR* position);
void WorldSetCamRot(s32 angle);
void WorldSetCamView(s32 view);
void WorldSetMusicVolume(u32 volume);
void WorldSetPcEntityPosAndAltPos(VECTOR* position);
void WorldActorStartScript(s32 model, s32 function);
void WorldActorStepBack(void);
void WorldLightSelect(u32 index, s32 on);
void WorldPlayerEnter(s32 active);
void WorldPlayerGetOff(void);
void WorldPlayerSetFlying(s32 flies);
void WorldTrackRequestRestart(void);
void WorldStartEvent(s32 event);

FieldModel* WorldGetModelDataByModelId(s16 model);
s16 WorldGetDirectionToLight(VECTOR* position);
void WorldUiMapSetMode(s16 mode);
void WorldSetEncounters(s32 on);
void WorldSetMusicForced(s32 on);

s16 WorldUiMapGetMode(void);
s32 WorldBridgeIsBlocked(void);
s32 WorldModelIsChocobo(u8 model);
void WorldSetPlayerDirection(s16 direction);

void WorldPlayerBoard(void);

void WorldSetControlMode(s32 mode);

extern s32 g_WorldCameraDistance;
extern s32 g_WorldInputReason;
extern s32 g_WorldScreenDistance;
extern s32 g_WorldShaking;

void WorldSetGteColourSettings(void);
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

typedef union {
    struct {
        s32 size;
        u8 count;
        WorldTexture textures[1];
    } header;
    u8 bytes[1];
} WorldTextures;

typedef struct {
    u16 id;
    u16 start;
} WorldScriptFunction;

typedef struct {
    WorldScriptFunction functions[256]; // sorted by the id
    u16 code[0x3600];                   // 0x3A00 in the first release
} WorldScripts;

// Shared by several files
extern WorldLight* g_WorldActiveLight;
extern s32 g_WorldBlockTimer; // full while a block is read, then runs down until the next one
extern WorldBuffer g_WorldBuffers[2];
#define NUM_ARC_TANGENTS 512 // for the ratios from 0 to 2, in steps of 1 / 256
extern u16 g_WorldArcTangents[NUM_ARC_TANGENTS];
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
extern s32 g_WorldChunksFilled; // 0 until WorldChunksFill has run for the first time
extern s32 g_WorldSkippedBattleFrames;
extern s32 g_WorldDiveSpeed;
extern s32 g_WorldHeightStep;
extern s32 g_WorldFogDistance;
extern WorldBlock* g_WorldFreeBlockRequests;
extern s32 g_WorldHighwindRefitted;
extern WorldBlock* g_WorldLoadedBlocks;
extern s32 g_WorldLoadingBlock; // place of the block being read, -1 when there is none
extern s32 g_WorldPreviousMusic;
extern s32 g_WorldProgress;
extern s32 g_WorldRise; // 0 on the ground to 256 at the height of the flight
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

void WorldAbortMapLoading(void);
void WorldApplyModelLightingById(s16 id, s16 color);
WorldBlock* WorldAssignRegionToNode(WorldBlock* request);
void WorldCreateSkyboxOverlayRenderBuffers(void);
s16 WorldDialogGetAnswer(void);
s32 WorldFadeIsStopped(void);
s16 WorldGetActiveEntityTotalRot(void);
s32 WorldGetCurrentMusicTrack(void);
s32 WorldGetHorizonCurveDrop(s32 x, s32 z);
s32 WorldGetPcEntityOriginalY(void);
s32 WorldGetPcEntityWalkmeshKind(void);
s32 WorldGetPcEntityWalkmeshRegion(void);
void WorldGetPos2FromPcEntity(VECTOR* position);
s32 WorldGetRealCamRot(void);
s16 WorldGetRotBetweenPoints(VECTOR* from, VECTOR* to);
s32 WorldIsActiveEntitySeparateFromPcEntity(void);
void WorldLoadTexturesToVram(WorldTextures* file);
void WorldMoveActiveEntity(s32 dx, s32 dz);
void WorldPrepareForRender(void);
void WorldRemoveMutexPriority(s16 priority);
void WorldScriptInitVariables(WorldScripts* scripts);
void WorldSetActiveEntityDirection(s16 angle);
void WorldSetFadeIn(s32 speed, s32 kind);
void WorldSetPcEntityY(s32 y);
void WorldSetTranslationVectorInViewSpace(SVECTOR* point);
void WorldActiveActorFree(void);
void WorldUnlinkEntityFromAll(WorldActor* actor);
s32 WorldGetBoarding(void);
s32 WorldIsInputOn(void);
void WorldPlayerSetTilt(s16 tilt, s16 turn, s16 roll);
void WorldPrimitivesInit(void);
void WorldResetStepsAfterEntering(void);
void WorldStartBattle(s32 scene);
s32 WorldTrackIsMoving(void);

#endif
