//! PSYQ=3.3 CC1=2.6.3 COMM=true
#include "battle/battle_menu.h"
#include <psxsdk/inline_o.h>

// The second word of g_BattleStage. The compiler must not know that, see undefined_syms_manual.txt.
extern s32 g_BattleStageLayoutOffset;

void BattleBackdropAddTiles(u16* layout, SPRT* sprite, u16 clut, u_long* ot);
void BattleTileSheetLink(BattleTileSheet* parent, BattleTileSheet* sheet);
void BattleTileSheetSetSize(u16* layout, BattleTileSheet* sheet);

static BattleTileSheet g_BattleBackdrop;
static SPRT g_BattleBackdropSprites[2][BACKDROP_MAX_SPRITES];
static DR_OFFSET g_BattleBackdropOffsetPrims[2];
static DR_OFFSET g_BattleBackdropRestoreOffsetPrims[2];
static DR_MODE g_BattleBackdropModePrims[2];
static DR_MODE g_BattleBackdropRestoreModePrims[2];
static s16 g_BattleBackdropOffset[2];
static u16 g_BattleBackdropRestoreOffset[2];
static u_long g_BattleBackdropOt[2];
u8 g_BattlePositionGrid[10][10];

// The backdrop is the first section of the stage file.
void BattleBackdropInit(s32 enable, s16 tpage, s16 clut) {
    if (enable) {
        BattleTileSheetSetSize((u16*)&g_BattleStage.bytes[g_BattleStageLayoutOffset], &g_BattleBackdrop);
        BattleTileSheetLink(NULL, &g_BattleBackdrop);
        g_BattleBackdrop.tpage = tpage;
        g_BattleBackdrop.clut = clut;
    }
}

// Draws the backdrop behind the stage, scrolled with the camera. The ordering table has one entry,
// so what is added last is drawn first.
void BattleBackdropDraw(s32 enable) {
    s32* dbIndex;
    u_long* ot;
    DR_OFFSET* restoreOffset;
    DR_OFFSET* offset;
    DR_MODE* restoreMode;
    DR_MODE* mode;
    SPRT(*sprites)[BACKDROP_MAX_SPRITES];
    s32 pitch;
    s32 y;

    if (enable) {
        ot = g_BattleBackdropOt;
        dbIndex = (s32*)&g_DbIndex;
        ClearOTagR(&ot[*dbIndex], 1);
        g_BattleBackdropRestoreOffset[0] = 0;
        g_BattleBackdropRestoreOffset[1] = 240 - *dbIndex * 240;
        restoreOffset = g_BattleBackdropRestoreOffsetPrims;
        SetDrawOffset(&restoreOffset[*dbIndex], g_BattleBackdropRestoreOffset);
        AddPrim(&ot[*dbIndex], &restoreOffset[*dbIndex]);
        restoreMode = g_BattleBackdropRestoreModePrims;
        SetDrawMode(&restoreMode[*dbIndex], g_CurrentDb->draw.dfe, g_CurrentDb->draw.dtd, g_CurrentDb->draw.tpage,
                    &g_CurrentDb->draw.tw);
        AddPrim(&ot[*dbIndex], &restoreMode[*dbIndex]);
        sprites = g_BattleBackdropSprites;
        BattleBackdropAddTiles((u16*)&g_BattleStage.bytes[g_BattleStageLayoutOffset], sprites[*dbIndex],
                               g_BattleBackdrop.clut, &ot[*dbIndex]);
        mode = g_BattleBackdropModePrims;
        SetDrawMode(&mode[*dbIndex], 0, 0, g_BattleBackdrop.tpage, NULL);
        AddPrim(&ot[*dbIndex], &mode[*dbIndex]);
        g_BattleBackdropOffset[0] = (0x1000 - ratan2(g_BattleCameraTarget.vx - g_BattleCameraPos.vx,
                                                     g_BattleCameraTarget.vz - g_BattleCameraPos.vz)) /
                                    2;
        pitch = (0x1000 - ratan2(g_BattleCameraTarget.vy - g_BattleCameraPos.vy, 10000)) * 240;
        y = g_BattleBackdropRestoreOffset[1] - 340;
        g_BattleBackdropOffset[1] = y + pitch / 0x1000;
        offset = g_BattleBackdropOffsetPrims;
        SetDrawOffset(&offset[*dbIndex], (u16*)g_BattleBackdropOffset);
        AddPrim(&ot[*dbIndex], &offset[*dbIndex]);
        // the address of ot[*dbIndex]; the compiler adds in another order if it is written so
        BattleEventLogPush((s32)ot - -(*dbIndex * 4));
    }
}

// Repeats the picture until it is 2048 pixels wide.
void BattleBackdropAddTiles(u16* layout, SPRT* sprite, u16 clut, u_long* ot) {
    BattleTileSheet sheet;
    u16* tiles;
    s16 left;
    u16 x, y;
    u16 uv;

    sheet.cols = *layout++;
    sheet.rows = *layout++;
    sheet.tileW = *layout++;
    sheet.tileH = *layout++;
    tiles = layout;
    sheet.width = sheet.cols * sheet.tileW;
    sheet.height = sheet.rows * sheet.tileH;
    for (left = 0; left < 2048; left += sheet.width) {
        layout = tiles;
        for (y = 0; y < sheet.height; y += sheet.tileH) {
            for (x = 0; x < sheet.width; x += sheet.tileW) {
                layout++;
                uv = *layout++;
                setSprt(sprite);
                sprite->r0 = sprite->g0 = sprite->b0 = 0x80;
                sprite->x0 = x + left;
                sprite->y0 = y;
                sprite->u0 = uv >> 8;
                sprite->v0 = uv;
                sprite->w = sheet.tileW;
                sprite->h = sheet.tileH;
                sprite->clut = clut;
                AddPrim(ot, sprite);
                sprite++;
            }
        }
    }
}

void BattleBackdropNop1(void) {}

void BattleBackdropNop2(void) {}

void BattleBackdropNop3(void) {}

// Unused. Copies a matrix a member at a time, the rotation by columns.
static void BattleCopyMatrix(MATRIX* dst, MATRIX* src) {
    dst->m[0][0] = src->m[0][0];
    dst->m[1][0] = src->m[1][0];
    dst->m[2][0] = src->m[2][0];
    dst->m[0][1] = src->m[0][1];
    dst->m[1][1] = src->m[1][1];
    dst->m[2][1] = src->m[2][1];
    dst->m[0][2] = src->m[0][2];
    dst->m[1][2] = src->m[1][2];
    dst->m[2][2] = src->m[2][2];
    dst->t[0] = src->t[0];
    dst->t[1] = src->t[1];
    dst->t[2] = src->t[2];
}

// Hangs a sheet under its parent, at the parent's origin.
// BUG: BattleBackdropInit has no parent for it, so the child is written through a NULL pointer.
void BattleTileSheetLink(BattleTileSheet* parent, BattleTileSheet* sheet) {
    parent->child = sheet;
    sheet->parent = parent;
    sheet->scale.vx = sheet->scale.vy = sheet->scale.vz = FP12_ONE;
    sheet->scale.pad = 0;
    sheet->pos.vx = sheet->pos.vy = sheet->pos.vz = 0;
    sheet->pos.pad = 0;
    sheet->rot.vx = sheet->rot.vy = sheet->rot.vz = 0;
    sheet->rot.pad = 0;
}

// Unused
void BattleSetViewMatrix(MATRIX* m, SVECTOR* pos, SVECTOR* rot) {
    s32 unused[4];

    RotMatrix(rot, m);
    gte_SetRotMatrix(m);
    gte_ldv0(pos);
    gte_rtv0();
    gte_stlvnl(m->t);
    m->t[0] = -m->t[0];
    m->t[1] = -m->t[1];
    m->t[2] = -m->t[2];
}

void BattleLookAt(MATRIX* m, SVECTOR* eye, SVECTOR* target, VECTOR* up) {
    VECTOR d;
    VECTOR x;
    VECTOR y;
    VECTOR z;
    s32 element;

    d.vx = target->vx - eye->vx;
    d.vy = target->vy - eye->vy;
    d.vz = target->vz - eye->vz;
    VectorNormal(&d, &z);

    if (z.vz == up->vz) {
        z.vz++;
    }

    gte_ldopv1(&z);
    gte_ldopv2(up);
    gte_op12();
    gte_stlvnl(&d);
    VectorNormal(&d, &x);

    gte_ldopv1(&z);
    gte_ldopv2(&x);
    gte_op12();
    gte_stlvnl(&d);
    VectorNormal(&d, &y);

    element = x.vx;
    m->m[0][0] = element;
    element = x.vy;
    m->m[0][1] = element;
    element = x.vz;
    m->m[0][2] = element;
    element = y.vx;
    m->m[1][0] = element;
    element = y.vy;
    m->m[1][1] = element;
    element = y.vz;
    m->m[1][2] = element;
    element = z.vx;
    m->m[2][0] = element;
    element = z.vy;
    m->m[2][1] = element;
    element = z.vz;
    m->m[2][2] = element;

    gte_SetRotMatrix(m);
    gte_ldv0(eye);
    gte_rtv0();
    gte_stlvnl(m->t);
    m->t[0] = -m->t[0];
    m->t[1] = -m->t[1];
    m->t[2] = -m->t[2];
}

// Unused. BattleLookAt without the last step: the translation is the rotated position of the eye and not its negative.
void BattleLookAtNoNegate(MATRIX* m, SVECTOR* eye, SVECTOR* target, VECTOR* up) {
    VECTOR d;
    VECTOR x;
    VECTOR y;
    VECTOR z;
    s32 element;

    d.vx = target->vx - eye->vx;
    d.vy = target->vy - eye->vy;
    d.vz = target->vz - eye->vz;
    VectorNormal(&d, &z);

    if (z.vz == up->vz) {
        z.vz++;
    }

    gte_ldopv1(&z);
    gte_ldopv2(up);
    gte_op12();
    gte_stlvnl(&d);
    VectorNormal(&d, &x);

    gte_ldopv1(&z);
    gte_ldopv2(&x);
    gte_op12();
    gte_stlvnl(&d);
    VectorNormal(&d, &y);

    element = x.vx;
    m->m[0][0] = element;
    element = x.vy;
    m->m[0][1] = element;
    element = x.vz;
    m->m[0][2] = element;
    element = y.vx;
    m->m[1][0] = element;
    element = y.vy;
    m->m[1][1] = element;
    element = y.vz;
    m->m[1][2] = element;
    element = z.vx;
    m->m[2][0] = element;
    element = z.vy;
    m->m[2][1] = element;
    element = z.vz;
    m->m[2][2] = element;

    gte_SetRotMatrix(m);
    gte_ldv0(eye);
    gte_rtv0();
    gte_stlvnl(m->t);
}

// Unused, like the other functions that draw a sheet with polygons: the backdrop is made of sprites
s32 BattleTileSheetUpdateMatrix(MATRIX* view, BattleTileSheet* sheet) {
    s32 flag;
    VECTOR* trans;

    RotMatrix(&sheet->rot, &sheet->m);
    trans = (VECTOR*)sheet->m.t;
    trans->vx = sheet->pos.vx;
    sheet->m.t[1] = sheet->pos.vy;
    sheet->m.t[2] = sheet->pos.vz;
    ScaleMatrix(&sheet->m, &sheet->scale);
    MulMatrix2(view, &sheet->m);
    SetRotMatrix(view);
    SetTransMatrix(view);
    RotTrans(&sheet->pos, trans, &flag);
    return flag;
}

// A layout starts with the size in tiles and the size of a tile.
void BattleTileSheetSetSize(u16* layout, BattleTileSheet* sheet) {
    sheet->cols = *layout++;
    sheet->rows = *layout++;
    sheet->tileW = layout[0];
    sheet->tileH = layout[1];
    sheet->width = sheet->cols * sheet->tileW;
    sheet->height = sheet->rows * sheet->tileH;
    sheet->cols++;
    sheet->rows++;
}

#define TILE_FLIP_Y 1

#define TILE_FLIP_X 2

#define TILE_SEMI_TRANS 4

// Unused. Each tile of the layout is a word of flags and the u, v of its texture.
// The loops have rows and columns swapped, which makes no difference: only the number of tiles counts.
void BattleTileSheetInitPolys(u16* layout, POLY_FT4* poly, BattleTileSheet* sheet) {
    u16* tile = layout + 4;
    s32 x, y;
    u16 flags;
    u16 uv;
    u16 u, v;
    u8 value;

    for (y = 0; y < sheet->cols - 1; y++) {
        for (x = 0; x < sheet->rows - 1; x++) {
            // One variable for the three constants: gcc moves a color of its own out of the loop
            value = 9;
            setlen(poly, value);
            value = 0x2C;
            setcode(poly, value);
            value = 0x80;
            poly->r0 = poly->g0 = poly->b0 = value;
            flags = *tile++;
            if (flags & TILE_SEMI_TRANS) {
                setSemiTrans(poly, 1);
            }
            uv = *tile++;
            u = uv >> 8;
            v = uv & 0xFF;
            switch (flags & (TILE_FLIP_X | TILE_FLIP_Y)) {
            case 0:
                poly->u0 = u;
                poly->v0 = v;
                poly->u1 = u + sheet->tileW - 1;
                poly->v1 = v;
                poly->u2 = u;
                poly->v2 = v + sheet->tileH - 1;
                poly->u3 = u + sheet->tileW - 1;
                poly->v3 = v + sheet->tileH - 1;
                break;
            case TILE_FLIP_Y:
                poly->u0 = u;
                poly->v0 = v + sheet->tileH - 1;
                poly->u1 = u + sheet->tileW - 1;
                poly->v1 = v + sheet->tileH - 1;
                poly->u2 = u;
                poly->v2 = v;
                poly->u3 = u + sheet->tileW - 1;
                poly->v3 = v;
                break;
            case TILE_FLIP_X:
                poly->u0 = u + sheet->tileW - 1;
                poly->v0 = v;
                poly->u1 = u;
                poly->v1 = v;
                poly->u2 = u + sheet->tileW - 1;
                poly->v2 = v + sheet->tileH - 1;
                poly->u3 = u;
                poly->v3 = v + sheet->tileH - 1;
                break;
            case TILE_FLIP_X | TILE_FLIP_Y:
                poly->u0 = u + sheet->tileW - 1;
                poly->v0 = v + sheet->tileH - 1;
                poly->u1 = u;
                poly->v1 = v + sheet->tileH - 1;
                poly->u2 = u + sheet->tileW - 1;
                poly->v2 = v;
                poly->u3 = u;
                poly->v3 = v;
                break;
            }
            poly->tpage = sheet->tpage;
            poly->clut = sheet->clut;
            poly++;
        }
    }
}

// Unused. The corners of the tiles, with the middle of the sheet at the origin
void BattleTileSheetInitVertices(SVECTOR* vertex, BattleTileSheet* sheet) {
    s32 i;
    s32 j;
    s16 x;
    s16 left = -(sheet->width / 2);
    s16 y = -(sheet->height / 2);

    for (j = 0; j < sheet->rows; j++) {
        x = left;
        for (i = 0; i < sheet->cols; i++) {
            vertex->vx = x;
            vertex->vy = y;
            vertex->vz = 0;
            vertex++;
            x += sheet->tileW;
        }
        y += sheet->tileH;
    }
}

// Unused. Projects the vertices in place, then adds the tiles to an ordering table of 1 << otLen entries.
POLY_FT4* BattleTileSheetDraw(u_long* ot, s32 otLen, POLY_FT4* poly, SVECTOR* vertices, BattleTileSheet* sheet) {
    SVECTOR* vertex;
    s32 i;
    s32 j;
    s16 shift;

    vertex = vertices;
    for (j = 0; j < sheet->rows; j++) {
        for (i = 0; i < sheet->cols; i++) {
            gte_ldv0(vertex);
            gte_rtps();
            gte_stsxy(vertex);
            gte_stszotz(&vertex->vz);
            vertex++;
        }
    }
    vertex = vertices;
    shift = 14 - otLen;
    for (j = 0; j < sheet->rows - 1; j++) {
        for (i = 0; i < sheet->cols - 1; i++) {
            if (vertex->vz > 0 && vertex->vz < 0x3FFF) {
                poly->x0 = vertex[0].vx;
                poly->y0 = vertex[0].vy;
                poly->x1 = vertex[1].vx;
                poly->y1 = vertex[1].vy;
                poly->x2 = vertex[sheet->cols].vx;
                poly->y2 = vertex[sheet->cols].vy;
                poly->x3 = vertex[sheet->cols + 1].vx;
                poly->y3 = vertex[sheet->cols + 1].vy;
                vertex->vz = vertex->vz >> shift;
                addPrim(&ot[vertex->vz], poly);
            }
            poly++;
            vertex++;
        }
        vertex++;
    }
    return poly;
}

void BattleTileSheetNop(void) {}

// Sorts the units that can be picked into a 10x10 grid by where they stand. Nothing reads the grid.
void BattleBuildPositionGrid(void) {
    s16 i;
    s16 j;
    s16 k;
    s16 maxX;
    s16 maxZ;
    s16 minX;
    s16 minZ;
    s16 x;
    s16 z;
    u8* row;
    u8* cell;

    for (k = 0; k < 10; k++) {
        for (j = 0; j < 10; j++) {
            g_BattlePositionGrid[j][k] = 0xFF;
        }
    }
    minX = minZ = 30000;
    maxX = maxZ = -30000;
    for (i = 0; i < NUM_BATTLE_UNIT; i++) {
        if (TARGET_IN_MASK(i)) {
            x = g_BattleHomePositions[i].vx;
            z = g_BattleHomePositions[i].vz;
            if (maxZ < z) {
                maxZ = z;
            }
            if (x > maxX) {
                maxX = x;
            }
            if (z < minZ) {
                minZ = z;
            }
            if (x < minX) {
                minX = x;
            }
        }
    }
    maxZ = maxZ - minZ + 1;
    maxX = maxX - minX + 1;
    maxZ /= 9;
    maxX /= 9;
    for (i = 0; i < NUM_BATTLE_UNIT; i++) {
        if (TARGET_IN_MASK(i)) {
            z = g_BattleHomePositions[i].vz;
            x = g_BattleHomePositions[i].vx;
            z = (s16)(z - minZ) / maxZ;
            x = (s16)(x - minX) / maxX;
            // g_BattlePositionGrid[z][x]; this way the compiler does not move the address out of the loop
            row = g_BattlePositionGrid[0];
            cell = z * 10 + row;
            cell[x] = i;
            row = NULL;
        }
    }
}
