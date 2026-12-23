#ifndef RIDE_H
#define RIDE_H

#include <game.h>

// What the roller coaster (JET) and the motorcycle game (HIGHWAY) have in common: ride_*.inc, and project.inc for their
// assembly. The private header of the module sets before it includes this one:
// RIDE_HIGHWAY       only in HIGHWAY, for the few lines that JET does not have
// RIDE_NODES, RIDE_MODELS, RIDE_MODEL_IDS  sizes of the pools and of g_RideModelTable
// RIDE_PROJECTION    distance of the screen from the eye
// RIDE_PATH_X(x, dx) X of a place on a path, dx behind the point x of the file

#define COPY_MATRIX(to, from)                                                                                          \
    (to)->m[0][0] = (from)->m[0][0];                                                                                   \
    (to)->m[0][1] = (from)->m[0][1];                                                                                   \
    (to)->m[0][2] = (from)->m[0][2];                                                                                   \
    (to)->m[1][0] = (from)->m[1][0];                                                                                   \
    (to)->m[1][1] = (from)->m[1][1];                                                                                   \
    (to)->m[1][2] = (from)->m[1][2];                                                                                   \
    (to)->m[2][0] = (from)->m[2][0];                                                                                   \
    (to)->m[2][1] = (from)->m[2][1];                                                                                   \
    (to)->m[2][2] = (from)->m[2][2];                                                                                   \
    (to)->t[0] = (from)->t[0];                                                                                         \
    (to)->t[1] = (from)->t[1];                                                                                         \
    (to)->t[2] = (from)->t[2]

typedef struct {
    /* 0x00 */ SVECTOR v0;
    /* 0x08 */ SVECTOR v1;
    /* 0x10 */ SVECTOR v2;
    /* 0x18 */ CVECTOR c0;
    /* 0x1C */ CVECTOR c1;
    /* 0x20 */ CVECTOR c2;
} RideTriangle; // size: 0x24

// HIGHWAY draws these with HighwayDrawDepthFT3. The words with the texture go to the packet as they are.
typedef struct {
    /* 0x00 */ SVECTOR v0;
    /* 0x08 */ SVECTOR v1;
    /* 0x10 */ SVECTOR v2;
    /* 0x18 */ s32 reserved18;
    /* 0x1C */ u32 uv0Clut;
    /* 0x20 */ u32 uv1TPage;
    /* 0x24 */ u32 uv2;
} RideTexturedTriangle; // size: 0x28

typedef struct {
    /* 0x00 */ s16 polyCount;
    /* 0x02 */ s16 unused2; // only cleared
    /* 0x04 */ s16 triCount;
    /* 0x06 */ s16 texturedTriCount;
    /* 0x08 */ s16 unused8; // only cleared
    /* 0x0A */ s16 : 16;
    /* 0x0C */ RideTriangle* tris;
    /* 0x10 */ RideTexturedTriangle* texturedTris;
    /* 0x14 */ s16 boundsMaxX;
    /* 0x16 */ s16 boundsMinX;
    /* 0x18 */ s16 boundsMaxZ;
    /* 0x1A */ s16 boundsMinZ;
    /* 0x1C */ s16 radius;
    /* 0x1E */ s16 : 16;
} RideModel; // size: 0x20

// Argument block for the GTE renderers in project.s.
typedef struct {
    /* 0x0 */ RideTriangle* tris;
    /* 0x4 */ POLY_G3* prim;
    /* 0x8 */ OT_TYPE* ot;
    /* 0xC */ RideModel* model;
} RideModelDrawArgs; // size: 0x10

// A model with its place in the scene. The nodes of every depth below the root node form a list, between a head and a
// tail that RideNodesInit links.
typedef struct RideNode {
    /* 0x00 */ RideModel* model;
    /* 0x04 */ MATRIX m;
    /* 0x24 */ struct RideNode* parent;
    /* 0x28 */ s16 modelId;
    /* 0x2A */ s16 index;
    /* 0x2C */ u16 depth;
    /* 0x2E */ char pad2E[2];
    /* 0x30 */ struct RideNode* prev;
    /* 0x34 */ struct RideNode* next;
} RideNode; // size: 0x38

typedef struct {
    /* 0x00 */ s16 triCount;
    /* 0x02 */ s16 texturedTriCount;
    /* 0x04 */ SVECTOR boundsMin;
    /* 0x0C */ SVECTOR boundsMax;
#ifdef RIDE_HIGHWAY
    /* 0x14 */ s16 radius;
    /* 0x16 */ s16 : 16;
#endif
} RideModelInfo; // size: 0x14, in HIGHWAY 0x18

// ride_nodes.inc
extern RideNode g_RideNodeListHeads[10];
extern RideNode g_RideNodeListTails[10];
extern RideNode g_RideNodePool[RIDE_NODES];
extern s16 g_RideNodeFreeList[RIDE_NODES];
extern s16 g_RideNextFreeNode;
extern RideNode g_RideRootNode;

void RideNodesInit(void);
void RideNodeInit(RideNode* node, s16 index);
RideNode* RideNodeAlloc(
    s16 modelId, s32 unused1, s32 unused2, s32 unused3, RideNode* parent, s32 x, s32 y, s32 z, s16 rotX, s16 rotY,
    s16 rotZ);
#ifdef RIDE_HIGHWAY
void RideNodeSetTransform(RideNode* node, SVECTOR* rot, VECTOR* pos);
RideNode* RideNodeAllocYXZ(s16 modelId, RideNode* parent, VECTOR* pos, SVECTOR* rot);
#endif
void RideNodeFree(RideNode* node);
s16 RideNodeIndexAlloc(void);
void RideNodeIndexFree(s16 index);
void RideNodeLink(RideNode* node, RideNode* parent);
void RideNodeUnlink(RideNode* node);

// ride_models.inc
extern RideModelInfo* g_RideModelInfo;
extern RideModel* g_RideModelTable[RIDE_MODEL_IDS];
extern RideModel g_RideModelPool[RIDE_MODELS];
extern u32 g_RideModelCount;
extern RideTriangle* g_RideTriangles;
extern s32 g_RideTriangleCursor;
extern RideTexturedTriangle* g_RideTexturedTris;
extern s32 g_RideTexturedTriCursor;

void RideModelsReset(void);
RideModel* RideModelBuild(s32 infoIndex);
RideModel* RideModelAlloc(void);
RideTriangle* RideTrianglesAlloc(s32 count);
RideTexturedTriangle* RideTexturedTrisAlloc(s32 count);

// ride_frustum.inc
extern VECTOR g_RideLeftPlaneNormal;
extern VECTOR g_RideRightPlaneNormal;
extern s32 g_RideLeftPlaneInsideRef;
extern s32 g_RideRightPlaneInsideRef;
extern s32 g_RideLeftPlaneDistance;
extern s32 g_RideRightPlaneDistance;
extern s32 g_RideLeftNormalLength;
extern s32 g_RideRightNormalLength;

void RideFrustumInit(void);
s32 RideVectorInsidePlanes(VECTOR* point);
s32 RideSVectorInsidePlanes(SVECTOR* point);
s32 RideLeftPlaneHalfSpace(s32 x, s32 y, s32 z);
s32 RideRightPlaneHalfSpace(s32 x, s32 y, s32 z);
s32 RideSphereInsidePlanes(VECTOR* center, s16 radius);
s32 RideSphereInsideLeftPlane(s32 x, s32 y, s32 z, s16 radius);
s32 RideSphereInsideRightPlane(s32 x, s32 y, s32 z, s16 radius);

// ride_path.inc
void RidePathSample(u32 pathPosition, SVECTOR* path, VECTOR* position, u8 keepYZ);

#endif
