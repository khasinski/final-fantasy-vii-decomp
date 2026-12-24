//! PSYQ=3.3 CC1=2.7.2 COMM=true FORCE_ADDR=true

#include "../../../src/retail/submar/submar.h"
#include "../../../src/retail/submar/gte.h"

// The macro of gte.h without its temporary "$12", which src needs to match (see
// docs/submar-exceptions.md): with that one this file would match too.
#undef gte_ldlight
#define gte_ldlight(base, offset)                                                                  \
    __asm__ volatile("lwc2 $9,%1(%0); lwc2 $10,%1(%0); lwc2 $11,%1(%0)" : : "r"(base), "i"(offset))

#define MINE_CORNERS 6
#define MINE_FACES 8

typedef struct {
    /* 0x00 */ u8 pad00[0x20];
    /* 0x20 */ u_long* ot;
    /* 0x24 */ SVECTOR* mine;
    /* 0x28 */ SVECTOR* corners;
    /* 0x2C */ u32* faces;
    /* 0x30 */ s32 left;
    /* 0x34 */ u32 face;
    /* 0x38 */ u32 code;
    /* 0x3C */ s32 pad3C;
    /* 0x40 */ s32 x; // the player
    /* 0x44 */ s32 y;
    /* 0x48 */ s32 z;
    /* 0x4C */ s32 waveDist; // how far the wave of the sonar is
    /* 0x50 */ s32 waveWidth;
    /* 0x54 */ s32 dist;
    /* 0x58 */ s32 range;
    /* 0x5C */ s32 light;
    /* 0x60 */ SVECTOR cornerTable[MINE_CORNERS];
    /* 0x90 */ u32 faceTable[MINE_FACES];
} MineWork;

#define MINE_WORK ((MineWork*)0x1F800000)

// A mine is an octahedron. The three low bytes of a face are the numbers of its corners.
extern SVECTOR g_SubMineCorners[MINE_CORNERS];
extern u32 g_SubMineFaces[MINE_FACES];
extern u32 g_SubMineColors[MINE_FACES];
extern POLY_F3 g_SubMinePrims[2][SUB_MINES * MINE_FACES];

// NONMATCHING: SubDrawMines, 1396 bytes, open in all 8 versions: 0xb518 in USA and JP_INT, 0xb52c in the five PAL
// versions, 0xad44 in JP. In each of them 19 instructions differ, only in their registers: the original leaves $12 free
// in the loop over the mines, and the place of a mine and the map go one register higher.
// Ruled out:
// - The macros of inline_o.h: they change $12 to $15, and the original keeps the place of the mine in $13 to $15
//   over gte_rtpt. SubDrawModel keeps a value in $12 over the asm for mtc2, mfc2, the flags, nclip and avsz3, so
//   these do not change it either.
// - One asm per GTE register for the square, the light and the corners: the same registers, or longer code.
// - About 2000 products of 50 other forms of the statements (map index, flags, root, light, corners, types).
// - Corners packed through a structure of two halves: this does leave a register free, because the first half is
//   written into a variable without a value, but the packed corner then stays in that register (y first: 12 lines).
// - What takes $12 is therefore no variable, as far as could be tested. It must be given out after prim and before the
//   place of the mine (.greg), so it would need 22 to 28 weighted uses if it lived over the whole loop, and no
//   instruction of the function has $12. Halves in a union (alone, in a block, in an inline function, as its result or
//   as an argument that is never set) and the tag as bit fields all show their register or make the code longer.
//   A variable fixed to $12 shows it too, or frees nothing when it is unused or its value is dead.
// - A register that reload takes and skips, as in SubFireTorpedo: here only LO is taken, for the two divisions.
// - Types: the place of the mine as s16, as a local SVECTOR or VECTOR, or read through a pointer to the mine; a pointer
//   to the map or to the corner; the variables of a face declared further outside; the faces as an inline function.
//   The registers stay the same, or the code gets another length.
// - $12 kept free in the whole file: this function matches, but SubDrawTrails and SubDrawModel, its neighbours, do not.
// - The original has no frame: no instruction names $sp, so there is no local on the stack to look for. A variable that
//   is never set and gets no register costs a slot and "addiu sp", which the original does not have either.
// - Why a variable without a value cannot be it (from the dumps of cc1 -da): combine can remove all instructions of a
//   variable, and global still keeps a register free if the variable is live at the start of the loop. For that it must
//   be read before it is set. But then its last set in the loop is live over the jump back and stays visible. Seen with
//   s16 halves in a union or in bit fields, for each choice of the three corners, and in an inline function: one or two
//   registers more are taken, and the packed corner is in one of them (best: one corner, y first, 12 lines; x first:
//   13 lines and a frame of 8). A variable that is only read (an argument of an inline function, or the upper half
//   of a mask) has too few uses: it comes after the place of the mine and gets no register.
//   The numbers of global (weighted uses / length): prim 19 / 291, the place of the mine 13 / 203 to 209.
// - The sisters show no other shape: SubDrawTrails and SubDrawModel also have a work area at 0x1F800000 and no local on
//   the stack. The 8 bytes that SubDrawModel reserves come from an address that combine has removed (a pointer with
//   two uses, no instruction left), not from a declared local.
// An asm in the loop that names $12 as changed gives all bytes, but that is a guess and not used here. No macro of
// include/psxsdk explains it: those of inline_c.h that change $12 also have it in their instructions (alone only in
// gte_stflg and gte_stszotz), and those of inline_o.h change $13 to $15 too.
// "$12" added to one macro of gte.h, with all matched users compiled again (USA):
// - impossible, a matched function breaks: gte_mtc2, gte_mfc2, gte_readflag_b, gte_nclip_b, gte_avsz3_b (SubDrawModel),
//   gte_rtpt (SubDrawTrails, SubDrawDepthLines);
// - possible, but no other function needs it: gte_sqr0, gte_readmac, gte_waitzeros, gte_ldir;
// - possible, and used only here: gte_ldlight, gte_stsxy3_f3, gte_dpcl_b.
// So seven macros are left, or a second form of one of the others, and the code of the module cannot tell which one it
// was. With gte_sqr0, gte_dpcl_b or gte_ldlight, JP and PAL match too.
// Correction to "no variable" and "no macro" above: code that cc1 removes only after it has given out the registers
// leaves no instruction, but still keeps $12 free. All bytes match in all 8 versions with an unchanged macro of the SDK
// in a branch that combine finds to be never taken:
//     if ((flags & 0xFF) >> 8) { gte_stszotz(&work->pad3C); }    behind the light of a mine that explodes
// and in USA with gte_stflg, or with plain C there that changes a variable without a value (four steps; two or eight
// do not match). if (0) does nothing, because it goes away earlier. The original may have had such a dead check, but
// nothing shows which or where. The branch would be made up only for the register, so it is not used in src.
// In code that stays, gte_stflg, gte_stszotz and the gte_ReadGeomScreen and gte_FlipTRX of other SDK headers show their
// own instructions (16 to 24 bytes too many).
//
// Untested ideas for cleanup (removing the temporary "$12" clobber on gte_ldlight in src/retail/submar/gte.h):
// - Placing SubDrawMines in the same translation unit as SubDrawTrails or SubDrawModel.
// - Checking whether an official PSY-Q SDK macro (e.g. from inline_c.h / inline_o.h / gtemac.h) used in one of the
//   helper expressions naturally clobbers $12 without altering instructions or $13-$15.
// Tried later: cc1 2.6.3 (56 lines), and unions with an initializer for the colour, the corners and the range in 44
// combinations. These change the registers without an instruction more, but none leaves $12 free.

// Draws the mines that the wave of the sonar reaches now, and those that explode.
void SubDrawMines(void) {
    MineWork* work = MINE_WORK;
    POLY_F3* prim;
    s32 dist;

    work->mine = g_SubMinePlaces;
    work->corners = work->cornerTable;
    work->faces = work->faceTable;
    work->waveDist = 1;
    prim = g_SubMinePrims[g_SubBuffer];
    work->ot = g_SubOt[g_SubBuffer];
    work->left = g_SubMineCount;
    work->x = g_SubPlayer.pos.vx >> 12;
    work->y = g_SubPlayer.pos.vy >> 12;
    work->z = g_SubPlayer.pos.vz >> 12;
    work->waveWidth = g_SubSonarWidth;
    work->range = g_SubSonarRange;
    if (g_SubSonarOn) {
        dist = g_SubSonarDist + g_SubSonarSpeed;
        if (g_SubSonarRange + g_SubSonarWidth < dist) {
            dist = 1;
            g_SubSonarOn = 0;
        }
        g_SubSonarDist = dist;
        work->waveDist = dist;
    }
    work->code = 0x22000000; // POLY_F3, half transparent
    {
        u32* from = (u32*)g_SubMineCorners;
        u32* to = (u32*)work->corners;
        u32 i;

        for (i = 0; i < sizeof(g_SubMineCorners) / 4; i++) {
            *to++ = *from++;
        }
    }
    {
        u32* from = g_SubMineFaces;
        u32* to = work->faces;
        u32 i;

        for (i = 0; i < MINE_FACES; i++) {
            *to++ = *from++;
        }
    }

    do {
        SubMapCell* cell;
        s32 mineX, mineY, mineZ;
        s32 dx, dy, dz;
        s32 flags;

        mineX = work->mine->vx;
        mineY = work->mine->vy;
        mineZ = work->mine->vz;
        dx = mineX - work->x;
        dy = mineY - work->y;
        dz = mineZ - work->z;
        gte_ldir(dx, dy, dz);
        gte_sqr0();
        cell = &g_SubMapCells[work->mine->pad];
        flags = cell->flags;
        if (!(flags & SUB_CELL_MINE)) {
            continue;
        }
        if (flags & SUB_CELL_EXPLODING) {
            work->dist = 0;
            work->light = (cell->flags & 0xFF) * 32;
        } else {
            s32 xx;
            s32 dist;
            s32 range;
            s32 zeros;
            s32 shift;
            s32 behind;

            gte_readmac(xx, zeros, shift);
            xx += zeros;
            xx += shift;
            gte_mtc2(xx, 30);
            gte_waitzeros(zeros);
            zeros = (zeros >> 1) << 1;
            shift = (31 - zeros) / 2;
            SUB_ROOT_PLACE(xx, zeros);
            xx = (g_SubSqrt[xx - 64] << shift) >> 12;
            work->dist = xx;
            if (xx >= work->range) {
                continue;
            }
            behind = work->waveDist - xx;
            if (behind < 0) {
                continue;
            }
            if (work->waveWidth < behind) {
                continue;
            }
            g_SubMapCells[work->mine->pad].flags |= SUB_CELL_SONAR;
            dist = work->dist;
            range = work->range;
            work->light = ((range - dist) << 12) / range *
                          (work->waveWidth - (work->waveDist - dist)) / work->waveWidth;
        }

        for (work->face = 0; work->face < MINE_FACES; work->face++) {
            u32 face;
            s32 x, y, z;
            u32 color;
            s32 flag;
            s32 area;
            s32 depth;

            face = work->faces[work->face];
            x = work->corners[face & 0xFF].vx;
            y = work->corners[face & 0xFF].vy;
            z = work->corners[face & 0xFF].vz;
            x += mineX;
            y += mineY;
            z += mineZ;
            x = (x & 0xFFFF) | (y << 16);
            gte_mtc2(x, 0);
            gte_mtc2(z, 1);
            x = work->corners[(face >> 8) & 0xFF].vx + mineX;
            y = work->corners[(face >> 8) & 0xFF].vy + mineY;
            z = work->corners[(face >> 8) & 0xFF].vz + mineZ;
            x = (x & 0xFFFF) | (y << 16);
            gte_mtc2(x, 2);
            gte_mtc2(z, 3);
            x = work->corners[(face >> 16) & 0xFF].vx + mineX;
            y = work->corners[(face >> 16) & 0xFF].vy + mineY;
            z = work->corners[(face >> 16) & 0xFF].vz + mineZ;
            x = (x & 0xFFFF) | (y << 16);
            gte_mtc2(x, 4);
            gte_mtc2(z, 5);
            gte_rtpt();
            color = work->code | g_SubMineColors[work->face];
            gte_mtc2(color, 6);
            gte_mtc2(0, 8);
            gte_ldlight(work, OFFSET_OF(MineWork, light));
            gte_readflag_b(flag);
            gte_nclip_b();
            if (flag < 0) {
                break;
            }
            gte_stsxy3_f3(prim);
            gte_mfc2(area, 24);
            gte_avsz3_b();
            if (area > 0) {
                gte_mfc2(depth, 7);
                gte_dpcl_b();
                if (depth < SUB_OT_LENGTH) {
                    u_long* entry = &work->ot[depth];

                    prim->tag = SUB_ADDR(*entry) | SUB_LENGTH(POLY_F3);
                    *entry = SUB_ADDR(prim);
                    prim++;
                    __asm__ volatile("swc2 $22,%0" : "=m"(prim[-1].r0));
                }
            }
        }
    } while (work->mine++, --work->left != 0);
}
