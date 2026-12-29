// The GsTMDdiv functions draw the packets of one TMD primitive and divide the polygons that are large on the screen.
#ifndef LIBGTE_TMD_DIVIDE_H
#define LIBGTE_TMD_DIVIDE_H

#include <libgte.h>
#include <libgpu.h>
#include <libgs.h>

typedef struct {
    SVECTOR v;
    u_char uv[2];
    u_short pad;
    CVECTOR c;
    DVECTOR sxy;
    u_long sz;
} RVECTOR;

typedef struct {
    RVECTOR r01, r12, r20;
    RVECTOR *r0, *r1, *r2;
    u_long* rtn;
} CRVECTOR3;

typedef struct {
    u_long ndiv;
    u_long pih, piv;
    u_short clut, tpage;
    CVECTOR rgbc;
    u_long* ot;
    RVECTOR r0, r1, r2;
    CRVECTOR3 cr[5];
} DIVPOLYGON3;

typedef struct {
    RVECTOR r01, r02, r31, r32, rc;
    RVECTOR *r0, *r1, *r2, *r3;
    u_long* rtn;
} CRVECTOR4;

typedef struct {
    u_long ndiv;
    u_long pih, piv;
    u_short clut, tpage;
    CVECTOR rgbc;
    u_long* ot;
    RVECTOR r0, r1, r2, r3;
    CRVECTOR4 cr[5];
} DIVPOLYGON4;

// The primitives as they lie in a TMD file
#define TMD_HEADER u_char out, in, flag, cd
#define TMD_BOTH_SIDES 2 // in flag

typedef struct {
    TMD_HEADER;
    CVECTOR c;
    u_short n0, v0, v1, v2;
} TMD_P_F3;

typedef struct {
    TMD_HEADER;
    CVECTOR c;
    u_short v0, v1, v2, pad;
} TMD_P_NF3;

typedef struct {
    TMD_HEADER;
    u_char tu0, tv0;
    u_short clut;
    u_char tu1, tv1;
    u_short tpage;
    u_char tu2, tv2;
    u_short pad2;
    u_short n0, v0, v1, v2;
} TMD_P_TF3;

typedef struct {
    TMD_HEADER;
    u_char tu0, tv0;
    u_short clut;
    u_char tu1, tv1;
    u_short tpage;
    u_char tu2, tv2;
    u_short pad2;
    CVECTOR c;
    u_short v0, v1, v2, pad;
} TMD_P_TNF3;

typedef struct {
    TMD_HEADER;
    CVECTOR c;
    u_short n0, v0, n1, v1, n2, v2;
} TMD_P_G3;

typedef struct {
    TMD_HEADER;
    CVECTOR c0, c1, c2;
    u_short v0, v1, v2, pad;
} TMD_P_NG3;

typedef struct {
    TMD_HEADER;
    u_char tu0, tv0;
    u_short clut;
    u_char tu1, tv1;
    u_short tpage;
    u_char tu2, tv2;
    u_short pad2;
    u_short n0, v0, n1, v1, n2, v2;
} TMD_P_TG3;

typedef struct {
    TMD_HEADER;
    u_char tu0, tv0;
    u_short clut;
    u_char tu1, tv1;
    u_short tpage;
    u_char tu2, tv2;
    u_short pad2;
    CVECTOR c0, c1, c2;
    u_short v0, v1, v2, pad;
} TMD_P_TNG3;

typedef struct {
    TMD_HEADER;
    CVECTOR c;
    u_short n0, v0, v1, v2, v3, pad;
} TMD_P_F4;

typedef struct {
    TMD_HEADER;
    CVECTOR c;
    u_short v0, v1, v2, v3;
} TMD_P_NF4;

typedef struct {
    TMD_HEADER;
    u_char tu0, tv0;
    u_short clut;
    u_char tu1, tv1;
    u_short tpage;
    u_char tu2, tv2;
    u_short pad2;
    u_char tu3, tv3;
    u_short pad3;
    u_short n0, v0, v1, v2, v3, pad;
} TMD_P_TF4;

typedef struct {
    TMD_HEADER;
    u_char tu0, tv0;
    u_short clut;
    u_char tu1, tv1;
    u_short tpage;
    u_char tu2, tv2;
    u_short pad2;
    u_char tu3, tv3;
    u_short pad3;
    CVECTOR c;
    u_short v0, v1, v2, v3;
} TMD_P_TNF4;

typedef struct {
    TMD_HEADER;
    CVECTOR c;
    u_short n0, v0, n1, v1, n2, v2, n3, v3;
} TMD_P_G4;

typedef struct {
    TMD_HEADER;
    CVECTOR c0, c1, c2, c3;
    u_short v0, v1, v2, v3;
} TMD_P_NG4;

typedef struct {
    TMD_HEADER;
    u_char tu0, tv0;
    u_short clut;
    u_char tu1, tv1;
    u_short tpage;
    u_char tu2, tv2;
    u_short pad2;
    u_char tu3, tv3;
    u_short pad3;
    u_short n0, v0, n1, v1, n2, v2, n3, v3;
} TMD_P_TG4;

typedef struct {
    TMD_HEADER;
    u_char tu0, tv0;
    u_short clut;
    u_char tu1, tv1;
    u_short tpage;
    u_char tu2, tv2;
    u_short pad2;
    u_char tu3, tv3;
    u_short pad3;
    CVECTOR c0, c1, c2, c3;
    u_short v0, v1, v2, v3;
} TMD_P_TNG4;

#define SXY(corner) ((long*)&(corner)->sxy)

// Colors and texture coordinates are copied as one word.
#define WORD(field) (*(u_long*)&(field))

extern u_long GsTON; // semi-transparency for all primitives

long RotAverage3(SVECTOR* v0, SVECTOR* v1, SVECTOR* v2, long* sxy0, long* sxy1, long* sxy2, long* p, long* flag);
long RotAverageNclip3(SVECTOR* v0, SVECTOR* v1, SVECTOR* v2, long* sxy0, long* sxy1, long* sxy2, long* p, long* otz,
                      long* flag);
long RotAverageNclip4(SVECTOR* v0, SVECTOR* v1, SVECTOR* v2, SVECTOR* v3, long* sxy0, long* sxy1, long* sxy2,
                      long* sxy3, long* p, long* otz, long* flag);
long RotAverageNclipColorCol3(SVECTOR* v0, SVECTOR* v1, SVECTOR* v2, SVECTOR* n0, SVECTOR* n1, SVECTOR* n2,
                              CVECTOR* color, long* sxy0, long* sxy1, long* sxy2, CVECTOR* c0, CVECTOR* c1,
                              CVECTOR* c2, long* otz, long* flag);
long RotAverageNclipColorDpq3(SVECTOR* v0, SVECTOR* v1, SVECTOR* v2, SVECTOR* n0, SVECTOR* n1, SVECTOR* n2,
                              CVECTOR* color, long* sxy0, long* sxy1, long* sxy2, CVECTOR* c0, CVECTOR* c1,
                              CVECTOR* c2, long* otz, long* flag);
long RotAverageNclipColorDpq3_1(SVECTOR* v0, SVECTOR* v1, SVECTOR* v2, SVECTOR* n0, SVECTOR* n1, SVECTOR* n2,
                                CVECTOR* color, long* sxy0, long* sxy1, long* sxy2, CVECTOR* c0, CVECTOR* c1,
                                CVECTOR* c2, long* otz, long* flag);
void NormalColorCol(SVECTOR* n, CVECTOR* color, CVECTOR* c);
void NormalColorDpq(SVECTOR* n, CVECTOR* color, long p, CVECTOR* c);
void NormalColorCol3(SVECTOR* n0, SVECTOR* n1, SVECTOR* n2, CVECTOR* color, CVECTOR* c0, CVECTOR* c1, CVECTOR* c2);
void NormalColorDpq3(SVECTOR* n0, SVECTOR* n1, SVECTOR* n2, CVECTOR* color, long p, CVECTOR* c0, CVECTOR* c1,
                     CVECTOR* c2);
void ReadSZfifo3(long* sz0, long* sz1, long* sz2);
void ReadSZfifo4(long* sz0, long* sz1, long* sz2, long* sz3);

PACKET* RCpolyF3A(PACKET* packet, DIVPOLYGON3* div, long level, CRVECTOR3* cr);
PACKET* RCpolyFT3A(PACKET* packet, DIVPOLYGON3* div, long level, CRVECTOR3* cr);
PACKET* RCpolyG3A(PACKET* packet, DIVPOLYGON3* div, long level, CRVECTOR3* cr);
PACKET* RCpolyGT3A(PACKET* packet, DIVPOLYGON3* div, long level, CRVECTOR3* cr);
PACKET* RCpolyF4A(PACKET* packet, DIVPOLYGON4* div, long level, CRVECTOR4* cr);
PACKET* RCpolyFT4A(PACKET* packet, DIVPOLYGON4* div, long level, CRVECTOR4* cr);
PACKET* RCpolyG4A(PACKET* packet, DIVPOLYGON4* div, long level, CRVECTOR4* cr);
PACKET* RCpolyGT4A(PACKET* packet, DIVPOLYGON4* div, long level, CRVECTOR4* cr);

#endif
