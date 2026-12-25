#define NUM_STARS 256
// The colour of a star that is near; the farther, the darker
#define STAR_R 0xA0
#define STAR_G 0xDC
#define STAR_B 0xFA
#define STAR_OT_SIZE 256 // the 16 bit screen z / 256

static SVECTOR g_endingStarVerts[] = {{0, 0, 0, 0}, {0, 0, -512, 0}, {0, 0, 0, 0}};
static u32 g_endingStarBuf = 0;
// Moved with the pad. Nothing reads them.
static u32 g_endingCameraZ = 1024;
static s32 g_endingCameraX = -1536;
static u32 g_endingCameraY = 1536;

static EndingBody g_endingCamera;
static EndingBody g_endingStars[NUM_STARS];
static LINE_G2 g_endingStarLines[2][NUM_STARS];
static VECTOR g_endingCamUp;
static SVECTOR g_endingCamTarget;
static OT_TYPE g_endingStarOT[2][STAR_OT_SIZE];

static void EndingObjInit(EndingObj* parent, EndingObj* child);
static s32 EndingObjUpdateMatrixYXZ(EndingObj* obj);
static void EndingLookAt(MATRIX* m, SVECTOR* eye, SVECTOR* target, VECTOR* up);
