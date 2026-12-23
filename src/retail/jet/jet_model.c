//! PSYQ=3.3 FORCE_MEM=true FORCE_ADDR=true COMM=true

#include "jet_private.h"

s32 g_JetTriangleCursor;
u32 g_JetModelCount;
JetTriangle* g_JetTriangles;
JetModel g_JetModelPool[140];
s32 g_JetTexturedTriCursor;
JetTexturedTriangle* g_JetTexturedTris;
JetModelInfo* g_JetModelInfo;

static JetModel* JetModelAlloc(void);
static JetTexturedTriangle* JetTexturedTrisAlloc(s32 count);
static JetTriangle* JetTrianglesAlloc(s32 count);

void JetModelsReset(void) {
    g_JetTriangleCursor = 0;
    g_JetTexturedTriCursor = 0;
    g_JetModelCount = 0;
    g_JetTriangles = g_JetXbinAdr.triangles;
    g_JetTexturedTris = g_JetXbinAdr.texturedTris;
    g_JetModelInfo = g_JetXbinAdr.modelInfo;
}

JetModel* JetModelBuild(s32 infoIndex) {
    JetModel* model;
    s32 numTri;
    s32 numTexturedTris;

    model = JetModelAlloc();
    numTri = g_JetModelInfo[infoIndex].triCount;
    numTexturedTris = g_JetModelInfo[infoIndex].texturedTriCount;
    model->boundsMinX = g_JetModelInfo[infoIndex].boundsMin.vx;
    model->boundsMaxX = g_JetModelInfo[infoIndex].boundsMax.vx;
    model->boundsMinZ = g_JetModelInfo[infoIndex].boundsMin.vz;
    model->boundsMaxZ = g_JetModelInfo[infoIndex].boundsMax.vz;
    model->reserved2 = 0;
    model->triCount = numTri;
    model->texturedTriCount = numTexturedTris;
    model->reserved8 = 0;
    model->polyCount = numTri + numTexturedTris;
    model->tris = JetTrianglesAlloc(numTri);
    model->texturedTris = JetTexturedTrisAlloc(numTexturedTris);
    return model;
}

static JetModel* JetModelAlloc(void) {
    JetModel* base;
    s32 index;

    index = g_JetModelCount;
    base = g_JetModelPool;
    g_JetModelCount = index + 1;
    return &base[index];
}

static JetTriangle* JetTrianglesAlloc(s32 count) {
    JetTriangle* base;
    s32 index;

    index = g_JetTriangleCursor;
    g_JetTriangleCursor = index + count;
    base = g_JetTriangles;
    return &base[index];
}

static JetTexturedTriangle* JetTexturedTrisAlloc(s32 count) {
    JetTexturedTriangle* base;
    s32 index;

    index = g_JetTexturedTriCursor;
    g_JetTexturedTriCursor = index + count;
    base = g_JetTexturedTris;
    return &base[index];
}
