//! PSYQ=3.3

#include "highway_private.h"
#include "retail_files.h"
#include <gtemac.h>

VECTOR g_HighwayCameraPos = {0, 0, 0, 0};
VECTOR g_HighwayCameraEye = {0, 0, 0, 0};
VECTOR g_HighwayCameraTarget = {0, 0, 0, 0};
VECTOR g_HighwayCameraTargetOffset = {0, 0, 0, 0};
VECTOR g_HighwayCameraEyeOffset = {0, 0, 0, 0};
s32 g_HighwayLeftWallOtBias = 0;
s32 g_HighwayRightWallOtBias = 0;
SVECTOR g_HighwayCameraBaseRotation = {0, 0, 0, 0};
VECTOR g_HighwayCameraBaseOffset = {0, 0, 0, 0};

// The files are in the field folder of the first release.
#ifdef RETAIL_JP
#define HIGHWAY_DISC_FILE(name) {LBA_FIELD_##name, SIZE_FIELD_##name}
#else
#define HIGHWAY_DISC_FILE(name) {LBA_MINI_##name, SIZE_MINI_##name}
#endif

Yamada g_HighwayAssetFiles[3] = {
    HIGHWAY_DISC_FILE(H_TEX_BIN),
    HIGHWAY_DISC_FILE(H_KAWAI_BIN),
    HIGHWAY_DISC_FILE(H_XBIN_BIN),
};

// Places inside H_XBIN.BIN.
u_long g_HighwayMusicAddr = HIGHWAY_FILE_ADDR;
HighwayModelInfo* g_HighwayModelInfoAddr = (HighwayModelInfo*)0x8012200C;
JetTriangle* g_HighwayTrianglesAddr = (JetTriangle*)0x80123104;
JetTexturedTriangle* g_HighwayTexturedTrisAddr = (JetTexturedTriangle*)0x8018D1CC;
HighwayCourse g_HighwayCourses[2] = {
    {
        (u8*)0x8019023C,
        {
            (HighwayPropScript*)0x80191160,
            (HighwayPropScript*)0x801917A8,
            (HighwayPropScript*)0x80191C94,
            (HighwayPropScript*)0x801920D8,
            (HighwayPropScript*)0x80192468,
            (HighwayPropScript*)0x801927BC,
            (HighwayPropScript*)0x801929A8,
            (HighwayPropScript*)0x80192B28,
            (HighwayPropScript*)0x80192CF0,
            (HighwayPropScript*)0x80192E4C,
        },
        (HighwayTrackCommand*)0x80192F9C,
        (u8*)0x801932C0,
        (HighwayEvent*)0x801933D0,
    },
    {
        (u8*)0x80193460,
        {
            (HighwayPropScript*)0x80194384,
            (HighwayPropScript*)0x80194978,
            (HighwayPropScript*)0x80194D74,
            (HighwayPropScript*)0x801951A0,
            (HighwayPropScript*)0x80195548,
            (HighwayPropScript*)0x801957F4,
            (HighwayPropScript*)0x8019595C,
            (HighwayPropScript*)0x80195AF4,
            (HighwayPropScript*)0x80195CD4,
            (HighwayPropScript*)0x80195E48,
        },
        (HighwayTrackCommand*)0x80195FB0,
        (u8*)0x801962BC,
        (HighwayEvent*)0x801963CC,
    },
};
s32* g_HighwayPathLengths = (s32*)0x80196454;
s32* g_HighwayPathOffsets = (s32*)0x8019647C;
u8* g_HighwayPathData = (u8*)0x801964A4;
// No code reads these four. The second one is the start of the file.
u8* g_HighwayAssetAddresses[4] = {
    (u8*)0x8019B37C,
    (u8*)0x80120000,
    (u8*)0x80195FA0,
    (u8*)0x801A1FA0,
};
// The pictures inside H_TEX.BIN, which is in the same memory before H_XBIN.BIN. HighwayTexturesInit loads all of them.
#define H_TEX_PICTURE(offset) (u_long*)(HIGHWAY_FILE_ADDR + (offset))

u_long* g_HighwayTimAddr[52] = {
    H_TEX_PICTURE(0x0), H_TEX_PICTURE(0x2040), H_TEX_PICTURE(0x4080), H_TEX_PICTURE(0x60C0),
    H_TEX_PICTURE(0x8100), H_TEX_PICTURE(0xC320), H_TEX_PICTURE(0xE360), H_TEX_PICTURE(0x103A0),
    H_TEX_PICTURE(0x123E0), H_TEX_PICTURE(0x14420), H_TEX_PICTURE(0x16460), H_TEX_PICTURE(0x184A0),
    H_TEX_PICTURE(0x188E0), H_TEX_PICTURE(0x18D20), H_TEX_PICTURE(0x19160), H_TEX_PICTURE(0x195A0),
    H_TEX_PICTURE(0x199E0), H_TEX_PICTURE(0x19E20), H_TEX_PICTURE(0x1A260), H_TEX_PICTURE(0x1A6A0),
    H_TEX_PICTURE(0x2A8C0), H_TEX_PICTURE(0x3AAE0), H_TEX_PICTURE(0x4AD00), H_TEX_PICTURE(0x5AF20),
    H_TEX_PICTURE(0x5B160), H_TEX_PICTURE(0x5BAA0), H_TEX_PICTURE(0x5BCE0), H_TEX_PICTURE(0x5C520),
    H_TEX_PICTURE(0x5C960), H_TEX_PICTURE(0x5CDA0), H_TEX_PICTURE(0x5D5E0), H_TEX_PICTURE(0x5DE20),
    H_TEX_PICTURE(0x5E660), H_TEX_PICTURE(0x66E00), H_TEX_PICTURE(0x67040), H_TEX_PICTURE(0x67280),
    H_TEX_PICTURE(0x674C0), H_TEX_PICTURE(0x67800), H_TEX_PICTURE(0x67B80), H_TEX_PICTURE(0x68840),
    H_TEX_PICTURE(0x69500), H_TEX_PICTURE(0x69D40), H_TEX_PICTURE(0x6A580), H_TEX_PICTURE(0x6A9C0),
    H_TEX_PICTURE(0x6AE00), H_TEX_PICTURE(0x6B240), H_TEX_PICTURE(0x6B680), H_TEX_PICTURE(0x6BAC0),
    H_TEX_PICTURE(0x6BF00), H_TEX_PICTURE(0x6C340), H_TEX_PICTURE(0x6C780), H_TEX_PICTURE(0x6CBC0),
};

// Variables of the field scripts in the savemap, all numbers low byte first
#define BANK1_HIGHWAY_HP 0x174 // the five gauges
#define BANK2_HIGHWAY_ARCADE 0x73
#define BANK3_HIGHWAY_SCORE 0x6B
#define BANK3_HIGHWAY_HIGH_SCORE 0x6D

#define SAVE_GAUGE(i, gauge)                                                                                           \
    {                                                                                                                  \
        Savemap.memory_bank_1[i++] = g_HighwayGauges[gauge].hp;                                                        \
        Savemap.memory_bank_1[i++] = g_HighwayGauges[gauge].hp >> 8;                                                   \
    }

// Main loop: runs one frame per iteration and swaps the two buffers until the race ends.
void MINI_Highway(void) {
    // Unused locals account for the original stack frame. Their types do not survive in the code.
    s32 unused[6];
    HighwayBuffer* next;
    s32 i;

    g_HighwayActive = 1;
    g_HighwayScore = 0;
    g_HighwayHighScore = 0;
    i = BANK1_HIGHWAY_HP;
    g_HighwayArcadeMode = Savemap.memory_bank_2[BANK2_HIGHWAY_ARCADE];
    g_HighwayHighScore = Savemap.memory_bank_3[BANK3_HIGHWAY_HIGH_SCORE + 1] << 8;
    g_HighwayHighScore += Savemap.memory_bank_3[BANK3_HIGHWAY_HIGH_SCORE];
    HighwayLoadAssets();
    HighwayBuffersInit();
    HighwayInit();
    HighwayAudioInit();
    HighwayPlaySfx(SFX_AMB_HIGHWAY_ENGINE, HIGHWAY_SFX_PLAYER_ENGINE, 0);
    HighwayPlaySfx(SFX_HIGHWAY_ENEMY_ENGINE, HIGHWAY_SFX_ENEMY_ENGINE, 0);
    while (!g_HighwayExit) {
        g_KawaiOt = &g_HighwayBufferPtr->ot[g_HighwayOtOffset + 75];
        HighwayInputUpdate();
        HighwayEventsUpdate();
        HighwayTrackAdvance();
        HighwayRidersUpdate(g_HighwayTrackPos, g_HighwayBufferPtr);
        if (g_HighwayFadeMode) {
            g_HighwayFadeMode = HighwayDrawFade(g_HighwayBufferPtr, g_HighwayFadeMode);
        }
        HighwayDrawRoad(g_HighwayBufferPtr);
        HighwayBackdropsDraw(g_HighwayBufferPtr);
        HighwayObjectsUpdate(g_HighwayBufferPtr);
        if (g_HighwayArcadeMode == 1) {
            HighwayDrawScore(g_HighwayBufferPtr);
        } else {
            HighwayDrawGauges(g_HighwayBufferPtr);
        }
        HighwayCameraUpdate(g_HighwayTrackPos);
        DrawSync(0);
        VSync(2);
        ResetGraph(1);
        PutDrawEnv(&g_HighwayBufferPtr->draw);
        PutDispEnv(&g_HighwayBufferPtr->disp);
        ClearImage(&g_HighwayBufferPtr->draw.clip, 0, 0, 0);
        DrawOTag(&g_HighwayBufferPtr->bgOt[LEN(g_HighwayBufferPtr->bgOt) - 1]);
        DrawOTag(&g_HighwayBufferPtr->ot[LEN(g_HighwayBufferPtr->ot) - 1]);
        DrawOTag(&g_HighwayBufferPtr->hudOt[LEN(g_HighwayBufferPtr->hudOt) - 1]);
        next = g_HighwayBuffers;
        g_KawaiBufferIndex[0] ^= 1;
        if (g_HighwayBufferPtr == next) {
            next++;
        }
        g_HighwayBufferPtr = next;
        ClearOTagR(g_HighwayBufferPtr->ot, LEN(g_HighwayBufferPtr->ot));
        ClearOTagR(g_HighwayBufferPtr->bgOt, LEN(g_HighwayBufferPtr->bgOt));
        ClearOTagR(g_HighwayBufferPtr->hudOt, LEN(g_HighwayBufferPtr->hudOt));
        HighwayPrimCursorsReset(&g_HighwayBufferPtr->prims);
    }
    if (g_HighwayArcadeMode == 1) {
        if (g_HighwayScore > g_HighwayHighScore) {
            g_HighwayHighScore = g_HighwayScore;
        }
        Savemap.memory_bank_3[BANK3_HIGHWAY_SCORE + 1] = g_HighwayScore >> 8;
        Savemap.memory_bank_3[BANK3_HIGHWAY_HIGH_SCORE + 1] = (g_HighwayHighScore & 0xFF00) >> 8;
        Savemap.memory_bank_3[BANK3_HIGHWAY_HIGH_SCORE] = g_HighwayHighScore;
        Savemap.memory_bank_3[BANK3_HIGHWAY_SCORE] = g_HighwayScore;
    } else {
        SAVE_GAUGE(i, 0);
        SAVE_GAUGE(i, 1);
        SAVE_GAUGE(i, 3);
        SAVE_GAUGE(i, 2);
        Savemap.memory_bank_1[i++] = g_HighwayGauges[4].hp;
        Savemap.memory_bank_1[i] = g_HighwayGauges[4].hp >> 8;
    }
}

void HighwayRecordVSync(void) { g_HighwayLastVSync = VSync(1); }

// Texture coordinates with their CLUT and page, word by word.
#define COPY_QUAD_UV(poly, uv)                                                                                         \
    (*(u32*)&(poly)->u0 = *(u32*)&(uv)->u0, *(u32*)&(poly)->u1 = *(u32*)&(uv)->u1,                                     \
     *(u32*)&(poly)->u2 = *(u32*)&(uv)->u2, *(u32*)&(poly)->u3 = *(u32*)&(uv)->u3)

// Packed screen positions as the GTE stores them.
#define SET_QUAD_SXY(poly, sxy0, sxy1, sxy2, sxy3)                                                                     \
    (*(u32*)&(poly)->x0 = (sxy0), *(u32*)&(poly)->x1 = (sxy1), *(u32*)&(poly)->x2 = (sxy2),                            \
     *(u32*)&(poly)->x3 = (sxy3))

#define SET_MIDPOINT(out, a, b)                                                                                        \
    ((out)->vx = ((a)->vx + (b)->vx) >> 1, (out)->vy = ((a)->vy + (b)->vy) >> 1, (out)->vz = ((a)->vz + (b)->vz) >> 1)

#define ROAD_POLY_CODE (0x2C << 24) // of a POLY_FT4, above the colour
#define ROAD_OT_BIAS 85             // sorts the road behind what stands on it; pieces that are split get it twice
#define ROAD_HALVES_DEPTH 1000
#define ROAD_EIGHTHS_DEPTH 300
#define ROAD_NEAR_DEPTH 40 // nearer pieces are not drawn
#define WALL_NEAR_DEPTH 70

#define SET_MAX4(z, a, b, c, d)                                                                                        \
    {                                                                                                                  \
        z = a;                                                                                                         \
        if (z < b) {                                                                                                   \
            z = b;                                                                                                     \
        }                                                                                                              \
        if (z < c) {                                                                                                   \
            z = c;                                                                                                     \
        }                                                                                                              \
        if (z < d) {                                                                                                   \
            z = d;                                                                                                     \
        }                                                                                                              \
    }

// The walls lean outwards by 30.
#define SET_ROAD_EDGES(edge, width)                                                                                    \
    {                                                                                                                  \
        edge[0].vx = -(width >> 1);                                                                                    \
        edge[1].vx = width >> 1;                                                                                       \
        edge[2].vx = -(width >> 1) - 30;                                                                               \
        edge[3].vx = (width >> 1) + 30;                                                                                \
    }

// Screen positions of the edges and of the points between them
#define PREVIOUS_SXY(i) g_HighwayScratchpad->previousEdge.sxy[i]
#define CURRENT_SXY(i) g_HighwayScratchpad->currentEdge.sxy[i]
#define MIDPOINT_SXY(i) *g_HighwaySubdivSxy[i]

// The next macros use the variables of HighwayDrawRoad.
#define PROJECT_ROAD_EDGES(out, field)                                                                                 \
    {                                                                                                                  \
        for (j = 0; j < 4; j++, edge++, vtx++) {                                                                       \
            out = &g_HighwayScratchpad->field;                                                                         \
            gte_ldv0(edge);                                                                                            \
            gte_rtps();                                                                                                \
            gte_stsxy(&out->sxy[j]);                                                                                   \
            gte_stszotz(&out->sz[j]);                                                                                  \
            gte_stsv(vtx);                                                                                             \
        }                                                                                                              \
    }

#define PROJECT_MIDPOINTS(count)                                                                                       \
    {                                                                                                                  \
        vtx = g_HighwayScratchpad->vertices;                                                                           \
        sxy = g_HighwayScratchpad->screenXY;                                                                           \
        for (j = 0; j < count; j++, sxy++, vtx++) {                                                                    \
            gte_ldv0(vtx);                                                                                             \
            gte_rtps();                                                                                                \
            gte_stsxy(sxy);                                                                                            \
        }                                                                                                              \
    }

#define ADD_ROAD_PIECE(uv, sxy0, sxy1, sxy2, sxy3)                                                                     \
    {                                                                                                                  \
        COPY_QUAD_UV(poly, uv);                                                                                        \
        SET_QUAD_SXY(poly, sxy0, sxy1, sxy2, sxy3);                                                                    \
        *(u32*)&poly->r0 = code;                                                                                       \
        addPrim(ot, poly);                                                                                             \
        poly++;                                                                                                        \
    }

#define ADD_WALL_PIECE(uv, otBias, sxy0, sxy1, sxy2, sxy3)                                                             \
    {                                                                                                                  \
        *(u32*)&poly->r0 = code;                                                                                       \
        COPY_QUAD_UV(poly, uv);                                                                                        \
        SET_QUAD_SXY(poly, sxy0, sxy1, sxy2, sxy3);                                                                    \
        addPrim(db->ot + z + otBias, poly);                                                                            \
        poly++;                                                                                                        \
    }

// Draw the road and its walls. Pieces near the camera are split against the distortion of the textures: into eight
// parts below ROAD_EIGHTHS_DEPTH, into halves below ROAD_HALVES_DEPTH.
void HighwayDrawRoad(HighwayBuffer* db) {
    HighwayRoadSegment* seg;
    HighwayRoadSegment* rec;
    HighwayScratchpadProj* prev;
    HighwayScratchpadProj* cur;
    POLY_FT4* poly;
    SVECTOR* vtx;
    SVECTOR* prevVtx;
    SVECTOR* curVtx;
    SVECTOR* edge;
    s32* sxy;
    HighwayQuadUv* uv;
    HighwayQuadUv* wallUv;
    HighwayQuadUv* upperUv;
    HighwayQuadUv* lowerUv;
    OT_TYPE* farOt;
    OT_TYPE* ot;
    s32 i;
    s32 visLeft;
    s32 visRight;
    s32 last;
    s32 code;
    s32 idx;
    s32 prevIdx;
    s32 j;
    s32 k;
    s32 z;
    s32 avg;
    s32 adjacent;
    s32 n;
    // Unused locals account for the original stack frame. Their types do not survive in the code.
    s32 unused[32];

    seg = &g_HighwayRoad[g_HighwayTrackSegment % LEN(g_HighwayRoad)];
    poly = db->prims.ft4Cursor;
    seg->m.t[0] = seg->pos.vx - g_HighwayCameraPos.vx;
    seg->m.t[1] = seg->pos.vy - g_HighwayCameraPos.vy;
    seg->m.t[2] = seg->pos.vz - g_HighwayCameraPos.vz;
    last = 0;
    gte_CompMatrix(&g_HighwayCameraMatrices->view, &seg->m, g_HighwayWorldMatrix);
    gte_SetRotMatrix(g_HighwayWorldMatrix);
    gte_SetTransMatrix(g_HighwayWorldMatrix);
    vtx = seg->vertices;
    edge = g_HighwayCameraMatrices->roadEdge;
    SET_ROAD_EDGES(edge, seg->width);
    PROJECT_ROAD_EDGES(prev, previousEdge);

    for (i = 1; i < LEN(g_HighwayRoad); i++) {
        idx = (g_HighwayTrackSegment + i) % LEN(g_HighwayRoad);
        seg = &g_HighwayRoad[idx];
        if (g_HighwayRoad[idx].attributes[HIGHWAY_ROAD_HIDDEN]) {
            continue;
        }
        seg->m.t[0] = seg->pos.vx - g_HighwayCameraPos.vx;
        seg->m.t[1] = seg->pos.vy - g_HighwayCameraPos.vy;
        seg->m.t[2] = seg->pos.vz - g_HighwayCameraPos.vz;
        gte_CompMatrix(&g_HighwayCameraMatrices->view, &seg->m, g_HighwayWorldMatrix);
        gte_SetRotMatrix(g_HighwayWorldMatrix);
        gte_SetTransMatrix(g_HighwayWorldMatrix);
        vtx = seg->vertices;
        edge = g_HighwayCameraMatrices->roadEdge;
        SET_ROAD_EDGES(edge, seg->width);
        PROJECT_ROAD_EDGES(cur, currentEdge);
        rec = &g_HighwayRoad[idx];
        code = 0x80 - (cur->sz[0] >> 5);
        code = code + (code << 8) + (code << 16) + ROAD_POLY_CODE;
        for (k = 0; k < rec->nodeCount; k++) {
            HighwayDrawNode(db, rec->nodes[k], 200, 0);
        }
        visLeft = HighwaySVectorInsidePlanes(&rec->vertices[2]);
        visRight = HighwaySVectorInsidePlanes(&rec->vertices[3]);
        if (SquareRoot0(rec->vertices[0].vx * rec->vertices[0].vx + rec->vertices[0].vy * rec->vertices[0].vy +
                        rec->vertices[0].vz * rec->vertices[0].vz) < 1000) {
            visRight = 1;
        }
        adjacent = i - 1 == last;
        if (visLeft | visRight | adjacent) {
            uv = &g_HighwayRoadUv[g_HighwayRoad[idx].attributes[HIGHWAY_ROAD_TEXTURE]];
            wallUv = &g_HighwayWallUv[g_HighwayRoad[idx].attributes[HIGHWAY_WALL_TEXTURE]];
            upperUv = &g_HighwayWallUvUpper[g_HighwayRoad[idx].attributes[HIGHWAY_WALL_TEXTURE]];
            lowerUv = &g_HighwayWallUvLower[g_HighwayRoad[idx].attributes[HIGHWAY_WALL_TEXTURE]];
            avg = (cur->sz[0] + cur->sz[1]) >> 1;
            if (avg > ROAD_HALVES_DEPTH) {
                SET_MAX4(z, prev->sz[0], prev->sz[1], cur->sz[0], cur->sz[1]);
                farOt = &db->ot[z];
                if (z < LEN(db->ot) - ROAD_OT_BIAS) {
                    *(u32*)&poly->r0 = code;
                    COPY_QUAD_UV(poly, uv);
                    SET_QUAD_SXY(poly, PREVIOUS_SXY(0), PREVIOUS_SXY(1), CURRENT_SXY(0), CURRENT_SXY(1));
                    addPrim(&farOt[ROAD_OT_BIAS], poly);
                    poly++;
                }
                SET_MAX4(z, prev->sz[2], prev->sz[0], cur->sz[2], cur->sz[0]);
                if (z < LEN(db->ot) - g_HighwayLeftWallOtBias) {
                    ADD_WALL_PIECE(wallUv, g_HighwayLeftWallOtBias, PREVIOUS_SXY(2), CURRENT_SXY(2), PREVIOUS_SXY(0),
                                   CURRENT_SXY(0));
                }
                SET_MAX4(z, prev->sz[3], prev->sz[1], cur->sz[3], cur->sz[1]);
                if (z < LEN(db->ot) - g_HighwayRightWallOtBias) {
                    ADD_WALL_PIECE(wallUv, g_HighwayRightWallOtBias, PREVIOUS_SXY(3), CURRENT_SXY(3), PREVIOUS_SXY(1),
                                   CURRENT_SXY(1));
                }
            } else if (avg < ROAD_EIGHTHS_DEPTH) {
                gte_SetRotMatrix(&g_HighwayCameraSpaceMatrix);
                gte_SetTransMatrix(&g_HighwayCameraSpaceMatrix);
                prevIdx = idx - 1;
                if (prevIdx < 0) {
                    prevIdx += LEN(g_HighwayRoad);
                }
                SET_MAX4(z, prev->sz[0], prev->sz[1], cur->sz[0], cur->sz[1]);
                z += ROAD_OT_BIAS;
                ot = db->ot + z + ROAD_OT_BIAS;
                if (z - ROAD_OT_BIAS > ROAD_NEAR_DEPTH) {
                    prevVtx = g_HighwayRoad[prevIdx].vertices;
                    curVtx = g_HighwayRoad[idx].vertices;
                    SET_MIDPOINT(g_HighwaySubdivVerts[0], &prevVtx[1], &prevVtx[0]);
                    SET_MIDPOINT(g_HighwaySubdivVerts[1], &prevVtx[0], &curVtx[0]);
                    SET_MIDPOINT(g_HighwaySubdivVerts[2], &prevVtx[1], &curVtx[1]);
                    SET_MIDPOINT(g_HighwaySubdivVerts[3], g_HighwaySubdivVerts[1], g_HighwaySubdivVerts[2]);
                    SET_MIDPOINT(g_HighwaySubdivVerts[4], g_HighwaySubdivVerts[0], &prevVtx[0]);
                    SET_MIDPOINT(g_HighwaySubdivVerts[5], g_HighwaySubdivVerts[0], &prevVtx[1]);
                    SET_MIDPOINT(g_HighwaySubdivVerts[6], g_HighwaySubdivVerts[1], g_HighwaySubdivVerts[3]);
                    SET_MIDPOINT(g_HighwaySubdivVerts[7], g_HighwaySubdivVerts[2], g_HighwaySubdivVerts[3]);
                    SET_MIDPOINT(g_HighwaySubdivVerts[8], &curVtx[1], &curVtx[0]);
                    SET_MIDPOINT(g_HighwaySubdivVerts[9], &curVtx[1], g_HighwaySubdivVerts[8]);
                    SET_MIDPOINT(g_HighwaySubdivVerts[10], &curVtx[0], g_HighwaySubdivVerts[8]);
                    PROJECT_MIDPOINTS(11);
                    n = rec->attributes[HIGHWAY_ROAD_TEXTURE] * 8;
                    uv = &g_HighwayRoadUvEighths[n++];
                    ADD_ROAD_PIECE(uv, PREVIOUS_SXY(0), MIDPOINT_SXY(4), MIDPOINT_SXY(1), MIDPOINT_SXY(6));
                    uv = &g_HighwayRoadUvEighths[n++];
                    ADD_ROAD_PIECE(uv, MIDPOINT_SXY(4), MIDPOINT_SXY(0), MIDPOINT_SXY(6), MIDPOINT_SXY(3));
                    uv = &g_HighwayRoadUvEighths[n++];
                    ADD_ROAD_PIECE(uv, MIDPOINT_SXY(0), MIDPOINT_SXY(5), MIDPOINT_SXY(3), MIDPOINT_SXY(7));
                    uv = &g_HighwayRoadUvEighths[n++];
                    COPY_QUAD_UV(poly, uv);
                    *(u32*)&poly->r0 = code;
                    SET_QUAD_SXY(poly, MIDPOINT_SXY(5), PREVIOUS_SXY(1), MIDPOINT_SXY(7), MIDPOINT_SXY(2));
                    addPrim(ot, poly);
                    poly++;
                    uv = &g_HighwayRoadUvEighths[n++];
                    ADD_ROAD_PIECE(uv, MIDPOINT_SXY(1), MIDPOINT_SXY(6), CURRENT_SXY(0), MIDPOINT_SXY(10));
                    uv = &g_HighwayRoadUvEighths[n++];
                    ADD_ROAD_PIECE(uv, MIDPOINT_SXY(6), MIDPOINT_SXY(3), MIDPOINT_SXY(10), MIDPOINT_SXY(8));
                    uv = &g_HighwayRoadUvEighths[n++];
                    ADD_ROAD_PIECE(uv, MIDPOINT_SXY(3), MIDPOINT_SXY(7), MIDPOINT_SXY(8), MIDPOINT_SXY(9));
                    uv = &g_HighwayRoadUvEighths[n++];
                    ADD_ROAD_PIECE(uv, MIDPOINT_SXY(7), MIDPOINT_SXY(2), MIDPOINT_SXY(9), CURRENT_SXY(1));
                }
                SET_MAX4(z, prev->sz[2], prev->sz[0], cur->sz[2], cur->sz[0]);
                if (z > WALL_NEAR_DEPTH) {
                    prevVtx = g_HighwayRoad[prevIdx].vertices;
                    curVtx = g_HighwayRoad[idx].vertices;
                    SET_MIDPOINT(g_HighwaySubdivVerts[0], &prevVtx[0], &prevVtx[2]);
                    SET_MIDPOINT(g_HighwaySubdivVerts[1], &curVtx[0], &curVtx[2]);
                    PROJECT_MIDPOINTS(2);
                    ADD_WALL_PIECE(upperUv, g_HighwayLeftWallOtBias, PREVIOUS_SXY(2), CURRENT_SXY(2), MIDPOINT_SXY(0),
                                   MIDPOINT_SXY(1));
                    ADD_WALL_PIECE(lowerUv, g_HighwayLeftWallOtBias, MIDPOINT_SXY(0), MIDPOINT_SXY(1),
                                   PREVIOUS_SXY(0), CURRENT_SXY(0));
                }
                // The comparisons are those of the left wall, an error of the original.
                z = prev->sz[3];
                if (z < prev->sz[0]) {
                    z = prev->sz[1];
                }
                if (z < cur->sz[2]) {
                    z = cur->sz[3];
                }
                if (z < cur->sz[0]) {
                    z = cur->sz[1];
                }
                if (z > WALL_NEAR_DEPTH) {
                    SVECTOR* pv;
                    SVECTOR* cv;

                    pv = g_HighwayRoad[prevIdx].vertices;
                    cv = g_HighwayRoad[idx].vertices;
                    SET_MIDPOINT(g_HighwaySubdivVerts[0], &pv[1], &pv[3]);
                    SET_MIDPOINT(g_HighwaySubdivVerts[1], &cv[1], &cv[3]);
                    PROJECT_MIDPOINTS(2);
                    ADD_WALL_PIECE(upperUv, g_HighwayRightWallOtBias, PREVIOUS_SXY(3), CURRENT_SXY(3),
                                   MIDPOINT_SXY(0), MIDPOINT_SXY(1));
                    ADD_WALL_PIECE(lowerUv, g_HighwayRightWallOtBias, MIDPOINT_SXY(0), MIDPOINT_SXY(1),
                                   PREVIOUS_SXY(1), CURRENT_SXY(1));
                }
            } else {
                gte_SetRotMatrix(&g_HighwayCameraSpaceMatrix);
                gte_SetTransMatrix(&g_HighwayCameraSpaceMatrix);
                prevIdx = idx - 1;
                if (prevIdx < 0) {
                    prevIdx += LEN(g_HighwayRoad);
                }
                SET_MAX4(z, prev->sz[0], prev->sz[1], cur->sz[0], cur->sz[1]);
                ot = db->ot + z + 2 * ROAD_OT_BIAS;
                prevVtx = g_HighwayRoad[prevIdx].vertices;
                curVtx = g_HighwayRoad[idx].vertices;
                SET_MIDPOINT(g_HighwaySubdivVerts[0], &prevVtx[1], &prevVtx[0]);
                SET_MIDPOINT(g_HighwaySubdivVerts[1], &curVtx[0], &curVtx[1]);
                PROJECT_MIDPOINTS(2);
                n = rec->attributes[HIGHWAY_ROAD_TEXTURE] * 2;
                uv = &g_HighwayRoadUvHalves[n++];
                ADD_ROAD_PIECE(uv, PREVIOUS_SXY(0), MIDPOINT_SXY(0), CURRENT_SXY(0), MIDPOINT_SXY(1));
                uv = &g_HighwayRoadUvHalves[n++];
                ADD_ROAD_PIECE(uv, MIDPOINT_SXY(0), PREVIOUS_SXY(1), MIDPOINT_SXY(1), CURRENT_SXY(1));
                SET_MAX4(z, prev->sz[2], prev->sz[0], cur->sz[2], cur->sz[0]);
                if (z < LEN(db->ot) - g_HighwayLeftWallOtBias) {
                    ADD_WALL_PIECE(wallUv, g_HighwayLeftWallOtBias, PREVIOUS_SXY(2), CURRENT_SXY(2), PREVIOUS_SXY(0),
                                   CURRENT_SXY(0));
                }
                SET_MAX4(z, prev->sz[3], prev->sz[1], cur->sz[3], cur->sz[1]);
                if (z < LEN(db->ot) - g_HighwayRightWallOtBias) {
                    ADD_WALL_PIECE(wallUv, g_HighwayRightWallOtBias, PREVIOUS_SXY(3), CURRENT_SXY(3), PREVIOUS_SXY(1),
                                   CURRENT_SXY(1));
                }
            }
        }
        if (visLeft | visRight) {
            last = i;
        }
        prev->sxy[0] = cur->sxy[0];
        prev->sxy[1] = cur->sxy[1];
        prev->sxy[2] = cur->sxy[2];
        prev->sxy[3] = cur->sxy[3];
        prev->sz[0] = cur->sz[0];
        prev->sz[1] = cur->sz[1];
        prev->sz[2] = cur->sz[2];
        prev->sz[3] = cur->sz[3];
    }
    db->prims.ft4Cursor = poly;
}

// The callers pass 0 for the unused parameter.
void HighwayDrawNode(HighwayBuffer* db, JetNode* node, s32 otIndex, s32 unused) {
    JetModelDrawArgs args;
    POLY_FT3* prim;
    JetTexturedTriangle* triangle;
    MATRIX* m;
    s32 visible;
    s32 i;

    m = g_HighwayWorldMatrix;
    COPY_MATRIX(m, &node->m);
    if (node->parent != &g_HighwayRootNode) {
        CompMatrix(&node->parent->m, m, m);
    }
    g_HighwayWorldMatrix->t[0] -= g_HighwayCameraPos.vx;
    g_HighwayWorldMatrix->t[1] -= g_HighwayCameraPos.vy;
    g_HighwayWorldMatrix->t[2] -= g_HighwayCameraPos.vz;
    gte_CompMatrix(&g_HighwayCameraMatrices->view, g_HighwayWorldMatrix, g_HighwayWorldMatrix);
    gte_SetRotMatrix(g_HighwayWorldMatrix);
    gte_SetTransMatrix(g_HighwayWorldMatrix);
    visible = HighwaySphereInsidePlanes((VECTOR*)g_HighwayWorldMatrix->t, node->model->radius);
    visible = g_HighwayWorldMatrix->t[2] < g_HighwayFogFar + 1000 ? visible & 1 : 0;
    if (!visible) {
        return;
    }
    if (node->model->texturedTriCount) {
        triangle = node->model->texturedTris;
        prim = db->prims.ft3Cursor;
        for (i = 0; i < node->model->texturedTriCount; i++) {
            prim = HighwayDrawDepthFT3(triangle, prim, &db->ot[(s16)otIndex]);
            triangle++;
        }
        db->prims.ft3Cursor = prim;
    } else {
        args.tris = node->model->tris;
        args.prim = db->prims.g3Cursor;
        args.ot = &db->ot[(s16)otIndex];
        args.model = node->model;
        db->prims.g3Cursor = HighwayDrawModelTris(&args);
    }
}

void HighwayDrawTexturedBackdrop(HighwayBuffer* db, JetNode* node, s16 height) {
    POLY_FT3* prim;
    JetTexturedTriangle* triangle;
    s32 i;

    g_HighwayWorldMatrix->t[0] = 0;
    g_HighwayWorldMatrix->t[1] = height;
    g_HighwayWorldMatrix->t[2] = 0;
    if (!g_HighwayCameraRolled) {
        gte_SetRotMatrix(&g_HighwayCameraMatrices->levelView);
    } else {
        gte_SetRotMatrix(&g_HighwayCameraMatrices->view);
    }
    gte_SetTransMatrix(g_HighwayWorldMatrix);
    prim = db->prims.ft3Cursor;
    triangle = node->model->texturedTris;
    for (i = 0; i < node->model->texturedTriCount; i++) {
        prim = HighwayDrawBackdropFT3(triangle, prim, db->bgOt);
        triangle++;
    }
    db->prims.ft3Cursor = prim;
}

void HighwayDrawShadedBackdrop(HighwayBuffer* db, JetNode* node, s16 height) {
    JetModelDrawArgs args;

    g_HighwayWorldMatrix->t[0] = 0;
    g_HighwayWorldMatrix->t[1] = height;
    g_HighwayWorldMatrix->t[2] = 0;
    if (!g_HighwayCameraRolled) {
        gte_SetRotMatrix(&g_HighwayCameraMatrices->levelView);
    } else {
        gte_SetRotMatrix(&g_HighwayCameraMatrices->view);
    }
    gte_SetTransMatrix(g_HighwayWorldMatrix);
    args.tris = node->model->tris;
    args.prim = db->prims.g3Cursor;
    args.ot = db->bgOt;
    args.model = node->model;
    db->prims.g3Cursor = HighwayDrawBackdropTris(&args);
}

// The original passes `db`, but the function does not use it.
MATRIX* HighwayNodeViewMatrix(HighwayBuffer* db, JetNode* node, MATRIX* m) {
    COPY_MATRIX(m, &node->m);
    if (node->parent != &g_HighwayRootNode) {
        CompMatrix(&node->parent->m, m, m);
    }
    m->t[0] -= g_HighwayCameraPos.vx;
    m->t[1] -= g_HighwayCameraPos.vy;
    m->t[2] -= g_HighwayCameraPos.vz;
    gte_CompMatrix(&g_HighwayCameraMatrices->view, m, m);
    gte_SetRotMatrix(m);
    gte_SetTransMatrix(m);
    if (HighwayVectorInsidePlanes((VECTOR*)m->t)) {
        return m;
    }
    return NULL;
}

void HighwayDrawScore(HighwayBuffer* db) {
    HighwayDrawNumberSmall(db, g_HighwayHighScore, 0x55, 0x18, 1);
    HighwayDrawSprite(db, 2, 0x12, 0x14, 0x6C, 0x14, 0, 0x20, 0x6C, 0x14, 0);
    HighwayDrawNumber(db, g_HighwayScore, 0xF8, 0x1A, 1);
    HighwayDrawSprite(db, 1, 0xC8, 0x14, 0x6D, 0x1B, 0, 0, 0x6D, 0x1B, 0);
    if (g_HighwayBanner == HIGHWAY_BANNER_1) {
        HighwayDrawSprite(db, 1, 0x64, 0x50, 0x76, 0x3A, 0, 0x3C, 0x76, 0x3A, 0);
    }
    if (g_HighwayBanner == HIGHWAY_BANNER_FINISH) {
        HighwayDrawSprite(db, 1, 0x64, 0x50, 0x75, 0x38, 0x82, 0x3C, 0x75, 0x38, 0);
    }
    if (g_HighwayBanner == HIGHWAY_BANNER_3) {
        HighwayDrawSprite(db, 1, 0x64, 0x50, 0x73, 0x3E, 0, 0x81, 0x73, 0x3E, 0);
    }
}

void HighwayInit(void) {
    s32 i;

    SetDrawMode(&g_HighwayTextureMode300, 0, 1, GetTPage(1, 1, 0x300, 0), NULL);
    HighwayNodesInit();
    HighwayScratchpadInit();
    HighwayModelsReset();
    for (i = 0; i < LEN(g_HighwayModelTable); i++) {
        g_HighwayModelTable[i] = HighwayModelBuild(i);
    }
    HighwayInputReset();
    HighwayRidersInit();
    HighwayTrackReset();
    HighwayFrustumInit();
    HighwayCameraInit();
    HighwayRaceInit();
    HighwayBackdropsInit();
    HighwayKawaiModelsInit();
    HighwayObjectsInit();
    g_HighwayCameraMatrices->roadEdge[0].vy = 0;
    g_HighwayCameraMatrices->roadEdge[0].vz = 0;
    g_HighwayCameraMatrices->roadEdge[1].vy = 0;
    g_HighwayCameraMatrices->roadEdge[1].vz = 0;
    g_HighwayCameraMatrices->roadEdge[2].vy = -90;
    g_HighwayCameraMatrices->roadEdge[2].vz = 0;
    g_HighwayCameraMatrices->roadEdge[3].vy = -90;
    g_HighwayCameraMatrices->roadEdge[3].vz = 0;
    for (i = 0; i < LEN(g_HighwayRoad); i++) {
        g_HighwayRoad[i].attributes[HIGHWAY_WALL_TEXTURE] = i % 8;
        HighwayTrackGenerateSegment();
        g_HighwayTrackSegment++;
    }
}

void HighwayBuffersInit(void) {
    SetDefDrawEnv(&g_HighwayBuffers[0].draw, 0, 0, 320, 240);
    SetDefDispEnv(&g_HighwayBuffers[0].disp, 0, 240, 320, 240);
    SetDefDrawEnv(&g_HighwayBuffers[1].draw, 0, 240, 320, 240);
    SetDefDispEnv(&g_HighwayBuffers[1].disp, 0, 0, 320, 240);
#if !defined(RETAIL_JP) && !defined(RETAIL_JP_INT) && !defined(RETAIL_USA)
    g_HighwayBuffers[0].disp.screen.y = 24;
    g_HighwayBuffers[1].disp.screen.y = 24;
#endif
    g_HighwayBuffers[0].draw.isbg = 0;
    g_HighwayBuffers[1].draw.isbg = 0;
    setRGB0(&g_HighwayBuffers[0].draw, 0, 0, 0);
    setRGB0(&g_HighwayBuffers[1].draw, 0, 0, 0);
    SetGeomOffset(160, 120);
    SetGeomScreen(300);
    SetDispMask(1);
    SetBackColor(0x80, 0x80, 0x80);
    SetFarColor(0, 0, 0);
    SetFogNearFar(6500, 11500, 300);
    HighwayPrimsInit(&g_HighwayBuffers[0].prims);
    HighwayPrimsInit(&g_HighwayBuffers[1].prims);
    HighwayPrimCursorsReset(&g_HighwayBuffers[0].prims);
    HighwayPrimCursorsReset(&g_HighwayBuffers[1].prims);
    ClearOTagR(g_HighwayBuffers[0].ot, LEN(g_HighwayBuffers[0].ot));
    ClearOTagR(g_HighwayBuffers[1].ot, LEN(g_HighwayBuffers[1].ot));
    ClearOTagR(g_HighwayBuffers[0].bgOt, LEN(g_HighwayBuffers[0].bgOt));
    ClearOTagR(g_HighwayBuffers[1].bgOt, LEN(g_HighwayBuffers[1].bgOt));
    ClearOTagR(g_HighwayBuffers[0].hudOt, LEN(g_HighwayBuffers[0].hudOt));
    ClearOTagR(g_HighwayBuffers[1].hudOt, LEN(g_HighwayBuffers[1].hudOt));
    g_HighwayBufferPtr = &g_HighwayBuffers[0];
}

void HighwayBufferReset(void) {
    ClearOTagR(g_HighwayBufferPtr->ot, LEN(g_HighwayBufferPtr->ot));
    ClearOTagR(g_HighwayBufferPtr->bgOt, LEN(g_HighwayBufferPtr->bgOt));
    ClearOTagR(g_HighwayBufferPtr->hudOt, LEN(g_HighwayBufferPtr->hudOt));
    HighwayPrimCursorsReset(&g_HighwayBufferPtr->prims);
}

void HighwayPrimsInit(HighwayPrimBuffer* prims) {
    s32 i;

    for (i = 0; i < LEN(prims->f3); i++) {
        SetPolyF3(&prims->f3[i]);
    }
    for (i = 0; i < LEN(prims->f4); i++) {
        SetPolyF4(&prims->f4[i]);
    }
    for (i = 0; i < LEN(prims->g3); i++) {
        SetPolyG3(&prims->g3[i]);
    }
    for (i = 0; i < LEN(prims->g4); i++) {
        SetPolyG4(&prims->g4[i]);
    }
    for (i = 0; i < LEN(prims->ft3); i++) {
        SetPolyFT3(&prims->ft3[i]);
    }
    for (i = 0; i < LEN(prims->ft4); i++) {
        SetPolyFT4(&prims->ft4[i]);
    }
}

void HighwayPrimCursorsReset(HighwayPrimBuffer* prims) {
    prims->f3Cursor = (POLY_F3*)prims->g3;
    prims->f4Cursor = (POLY_F4*)prims->g3;
    prims->g3Cursor = prims->g3;
    prims->g4Cursor = prims->g4;
    prims->ft3Cursor = prims->ft3;
    prims->ft4Cursor = prims->ft4;
    prims->gt3Cursor = (POLY_GT3*)&prims->ft4[LEN(prims->ft4)];
    prims->gt4Cursor = (POLY_GT4*)&prims->ft4[LEN(prims->ft4)];
}

// Like JetNodesInit.
void HighwayNodesInit(void) {
    s32 i;

    HighwayNodeInit(&g_HighwayRootNode, 0);
    g_HighwayRootNode.depth = 0;
    g_HighwayNextFreeNode = 0;
    for (i = 0; i < LEN(g_HighwayNodeFreeList); i++) {
        g_HighwayNodeFreeList[i] = i + 1;
    }
    for (i = 0; i < LEN(g_HighwayNodeListHeads); i++) {
        g_HighwayNodeListHeads[i].next = &g_HighwayNodeListTails[i];
        g_HighwayNodeListTails[i].prev = &g_HighwayNodeListHeads[i];
        g_HighwayNodeListHeads[i].prev = NULL;
        g_HighwayNodeListTails[i].next = NULL;
    }
}
