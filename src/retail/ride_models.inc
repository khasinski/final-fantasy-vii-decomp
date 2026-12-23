// The pools of models and triangles. JET and HIGHWAY have them from one source: jet/jet_model.c and
// highway/highway_model.c. The module names the places in its data file: RIDE_TRIANGLES, RIDE_TEXTURED_TRIS and
// RIDE_MODEL_INFO.

void RideModelsReset(void) {
    g_RideTriangleCursor = 0;
    g_RideTexturedTriCursor = 0;
    g_RideModelCount = 0;
    g_RideTriangles = RIDE_TRIANGLES;
    g_RideTexturedTris = RIDE_TEXTURED_TRIS;
    g_RideModelInfo = RIDE_MODEL_INFO;
}

RideModel* RideModelBuild(s32 infoIndex) {
    RideModel* model;
    s32 numTri;
    s32 numTexturedTris;

    model = RideModelAlloc();
    numTri = g_RideModelInfo[infoIndex].triCount;
    numTexturedTris = g_RideModelInfo[infoIndex].texturedTriCount;
    model->boundsMinX = g_RideModelInfo[infoIndex].boundsMin.vx;
    model->boundsMaxX = g_RideModelInfo[infoIndex].boundsMax.vx;
    model->boundsMinZ = g_RideModelInfo[infoIndex].boundsMin.vz;
    model->boundsMaxZ = g_RideModelInfo[infoIndex].boundsMax.vz;
    model->unused2 = 0;
    model->triCount = numTri;
    model->texturedTriCount = numTexturedTris;
    model->unused8 = 0;
    model->polyCount = numTri + numTexturedTris;
    model->tris = RideTrianglesAlloc(numTri);
    model->texturedTris = RideTexturedTrisAlloc(numTexturedTris);
#ifdef RIDE_HIGHWAY
    model->radius = g_RideModelInfo[infoIndex].radius;
#endif
    return model;
}

RideModel* RideModelAlloc(void) { return &g_RideModelPool[g_RideModelCount++]; }

RideTriangle* RideTrianglesAlloc(s32 count) {
    s32 index;

    index = g_RideTriangleCursor;
    g_RideTriangleCursor += count;
    return &g_RideTriangles[index];
}

RideTexturedTriangle* RideTexturedTrisAlloc(s32 count) {
    s32 index;

    index = g_RideTexturedTriCursor;
    g_RideTexturedTriCursor += count;
    return &g_RideTexturedTris[index];
}
