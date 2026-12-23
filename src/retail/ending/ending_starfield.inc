// The stars that fly past at the end of the staff roll.

#define ONE 0x1000 // 1.0 in the matrices of the GTE
#define STAR_DEPTH 0x4000 // where a star starts again
#define STAR_COLUMN_WIDTH 0x400
#define STAR_LEFT (-0x2000)
#define STAR_RIGHT 0x2000
// Colour of the near end of a line
#define STAR_R 0xA0
#define STAR_G 0xDC
#define STAR_B 0xFA

extern u32 g_endingStarBuf;
extern SVECTOR g_endingStarVerts[3];
// The buttons change these, but nothing reads them
extern u32 g_endingUnusedDistance;
extern s32 g_endingUnusedX;
extern u32 g_endingUnusedY;

static void EndingObjInit(EndingObj* parent, EndingObj* child);
static void EndingLookAt(MATRIX* m, SVECTOR* eye, SVECTOR* target, VECTOR* up);
static s32 EndingObjUpdateMatrixYXZ(EndingObj* obj);

s32 EndingOpInitStarfield(void) {
    s32 i;
    s32 x;
    s32 y;
    s32 r;
    SVECTOR* pos;

    srand(VSync(1));
    EndingObjInit(NULL, &g_endingCamera.obj);
    g_endingCamera.obj.pos.vx = 0;
    g_endingCamera.obj.pos.vy = 0;
    g_endingCamera.obj.pos.vz = -0x400;

    i = 0;
    x = STAR_LEFT;
    y = -0x3ED;
    for (; i < NUM_STARS; i++) {
        EndingObjInit(&g_endingCamera.obj, &g_endingStars[i].obj);
        r = rand();
        pos = &g_endingStars[i].obj.pos;
        pos->vx = x;
        x += STAR_COLUMN_WIDTH;
        pos->vy = y;
        pos->vz = r / 2 + STAR_DEPTH;
        if (x >= STAR_RIGHT) {
            x = STAR_LEFT;
            y += 0x100;
        }
    }
    for (x = 0; x < LEN(g_endingStarLines); x++) {
        for (i = 0; i < NUM_STARS; i++) {
            g_endingStarLines[x][i].r1 = STAR_R;
            g_endingStarLines[x][i].g1 = STAR_G;
            g_endingStarLines[x][i].b1 = STAR_B;
            g_endingStarLines[x][i].r0 = 0x10;
            g_endingStarLines[x][i].g0 = 0x10;
            g_endingStarLines[x][i].b0 = 0x10;
            g_endingStarLines[x][i].r0 = g_endingStarLines[x][i].g0 = g_endingStarLines[x][i].b0 = 0;
            SetLineG2(&g_endingStarLines[x][i]);
        }
    }
    SetDispMask(1);
    return 1;
}

s32 EndingOpDrawStarfield(void) {
    s32 depth;
    s32 p;
    s32 flag;
    OT_TYPE* ot;
    s32 i;
    u32 otz;
    s32 r;
    s32 g;
    s32 b;

    g_endingStarBuf ^= 1;
    if (g_endingPad0Keys & PAD_UP) {
        g_endingUnusedY -= 8;
    } else if (g_endingPad0Keys & PAD_DOWN) {
        g_endingUnusedY += 8;
    } else if (g_endingPad0Keys & PAD_RIGHT) {
        g_endingUnusedX += 8;
    } else if (g_endingPad0Keys & PAD_LEFT) {
        g_endingUnusedX -= 8;
    } else if (g_endingPad0Keys & PAD_L1) {
        g_endingUnusedDistance -= 0x10;
    } else if (g_endingPad0Keys & PAD_R1) {
        g_endingUnusedDistance += 0x10;
    }

    g_endingCamTarget.vx = g_endingCamTarget.vz = 0;
    g_endingCamTarget.vy = 0;
    g_endingCamTarget.vz = 0;
    g_endingCamUp.vx = 0;
    g_endingCamUp.vy = -ONE;
    g_endingCamUp.vz = 0;
    EndingLookAt(&g_endingCamera.obj.mtx, &g_endingCamera.obj.pos, &g_endingCamTarget, &g_endingCamUp);

    ot = g_endingStarOT[g_endingStarBuf];
    ClearOTag(ot, NUM_STARS);

    for (i = 0; i < NUM_STARS; i++) {
        if (g_endingStarBuf != 0) {
            g_endingStars[i].obj.pos.vz -= 0x20;
        } else {
            g_endingStars[i].obj.pos.vz -= 0x80;
        }

        if (g_endingStars[i].obj.pos.vz < 0) {
            g_endingStars[i].obj.pos.vz = STAR_DEPTH;
        }

        EndingObjUpdateMatrixYXZ(&g_endingStars[i].obj);
        SetRotMatrix(&g_endingStars[i].obj.mtx);
        SetTransMatrix(&g_endingStars[i].obj.mtx);
        otz = RotTransPers3(&g_endingStarVerts[0], &g_endingStarVerts[1], &g_endingStarVerts[2],
                            (void*)&g_endingStarLines[g_endingStarBuf][i].x0,
                            (void*)&g_endingStarLines[g_endingStarBuf][i].x1, (void*)&depth, (void*)&p, (void*)&flag);

        depth = g_endingStars[i].obj.pos.vz >> 6;

        r = STAR_R - depth;
        if (r < 0) {
            g_endingStarLines[g_endingStarBuf][i].r1 = 0;
        } else {
            g_endingStarLines[g_endingStarBuf][i].r1 = r;
        }

        g = STAR_G - depth;
        if (g < 0) {
            g_endingStarLines[g_endingStarBuf][i].g1 = 0;
        } else {
            g_endingStarLines[g_endingStarBuf][i].g1 = g;
        }

        b = STAR_B - depth;
        if (b < 0) {
            g_endingStarLines[g_endingStarBuf][i].b1 = 0;
        } else {
            g_endingStarLines[g_endingStarBuf][i].b1 = b;
        }
        AddPrim(&ot[otz >> 6], &g_endingStarLines[g_endingStarBuf][i]);
    }
    DrawOTag(ot);
    return 0;
}
