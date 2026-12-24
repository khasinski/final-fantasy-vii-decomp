#ifndef LIBGTE_H
#define LIBGTE_H
#include <types.h>

void InitGeom();
void PushMatrix(void);
void PopMatrix(void);

typedef struct {
    short m[3][3]; // 3 x 3 matrix coefficient value
    long t[3];     // Parallel transfer volume
} MATRIX;          // size = 0x20

typedef struct {
    long vx, vy, vz; // Vector coordinates
    long pad;        // System reserved
} VECTOR;            // size = 0x10

typedef struct {
    short vx, vy, vz; // Vector coordinates
    short pad;        // System reserved
} SVECTOR;            // size = 0x8

typedef struct {
    u_char r, g, b; // Color palette
    u_char cd;      // GPU code
} CVECTOR;

typedef struct {    // 2D short vector
	short vx, vy;
} DVECTOR;

MATRIX* RotMatrix(SVECTOR* r, MATRIX* m);
void SetGeomOffset(long ofx, long ofy);
int RotTransPers(SVECTOR*, int*, int*, int*);
void SetGeomScreen(long h);
void SetRotMatrix(MATRIX* m);
MATRIX* TransMatrix(MATRIX* m, VECTOR* v);
MATRIX* ScaleMatrix(MATRIX* m,VECTOR* v);
MATRIX* CompMatrix(MATRIX* m0, MATRIX* m1, MATRIX* m2);
MATRIX* TransposeMatrix(MATRIX* m0, MATRIX* m1);
void SetTransMatrix(MATRIX* m);
long RotTransPers4(
    SVECTOR* v0, SVECTOR* v1, SVECTOR* v2,
    SVECTOR* v3, // Pointers to vectors (input)
    long* v10, long* v11, long* v12,
    long* v13, // Pointers to screen coordinates
    long* p,   // Pointer to interpolated value for depth cueing
    long* flag // Pointer to flag
);
long RotTransPers3(SVECTOR* v0, SVECTOR* v1, SVECTOR* v2, long* sxy0, long* sxy1, long* sxy2, long* p, long* flag);
long RotAverage4(SVECTOR* v0, SVECTOR* v1, SVECTOR* v2, SVECTOR* v3, long* sxy0, long* sxy1, long* sxy2,
                 long* sxy3, long* p, long* flag);
long RotAverageNclip3(SVECTOR* v0, SVECTOR* v1, SVECTOR* v2, long* sxy0, long* sxy1, long* sxy2,
                      long* p, long* otz, long* flag);
long RotAverageNclip4(
    SVECTOR* v0, SVECTOR* v1, SVECTOR* v2,
    SVECTOR* v3, // Pointer to vectors (input)
    long* sxy0, long* sxy1, long* sxy2,
    long* sxy3, // Pointer to coordinates (output)
    long* p,    // Pointer to interpolation value (output)
    long* otz,  // Pointer to OTZ value (output)
    long* flag  // Pointer to flag (output)
);
void DpqColor(CVECTOR* v0, long p, CVECTOR* v1);
void NormalColorCol(SVECTOR* v0, // Pointer to normal vector (input)
                    CVECTOR* v1, // Pointer to primary color vector (input)
                    CVECTOR* v2  // Pointer to color vector (output)
);
MATRIX* RotMatrixX(long r, MATRIX* m);
MATRIX* RotMatrixY(long r,   // Rotation angle(input)
                   MATRIX* m // Pointer to rotation matrix (input/output)
);
MATRIX* RotMatrixZ(long r, MATRIX* m);
MATRIX* RotMatrixZYX(SVECTOR* r, MATRIX* m);
MATRIX* ScaleMatrixL(MATRIX* m, VECTOR* v);
MATRIX* MulMatrix(MATRIX* m0, MATRIX* m1);
MATRIX* MulMatrix0(MATRIX* m0, MATRIX* m1, MATRIX* m2);
MATRIX* MulMatrix2(MATRIX* m0, MATRIX* m1);
VECTOR* ApplyMatrix(MATRIX* m, SVECTOR* v0, VECTOR* v1);
long ApplyMatrixLV(MATRIX* m, VECTOR* v0, VECTOR* v1);
void OuterProduct12(VECTOR* v0, VECTOR* v1, VECTOR* v2);
long RotTrans(SVECTOR* v0, VECTOR* v1, int* flag);
void RotTransSV(SVECTOR* v0, SVECTOR* v1, long* flag);
VECTOR* ApplyRotMatrix(SVECTOR* v0, VECTOR* v1);
long VectorNormal(VECTOR* v0, VECTOR* v1);
long VectorNormalS(VECTOR* v0, SVECTOR* v1);
long VectorNormalSS(SVECTOR* v0, SVECTOR* v1);
long ReadGeomScreen(void);
void ReadGeomOffset(long* ofx, long* ofy);
void SetBackColor(long rbk, long gbk, long bbk);
void SetColorMatrix(MATRIX* m);
void SetLightMatrix(MATRIX* m);
void SetTransMatrix(MATRIX* m);
void SetFarColor(long rfc, long gfc, long bfc); // Color values (input)
void SetFogNear(long a, long h); // Distance between visual point and screen
void SetFogNearFar(long a, long b, long h);
void LoadAverageShort12(SVECTOR* v0, SVECTOR* v1, long p0, long p1, SVECTOR* v2);
void gteMIMefunc(SVECTOR* otp, SVECTOR* dfp, long n, long p); // otp += dfp * p

extern long SquareRoot0(long a);
extern void OuterProduct0(VECTOR* v0, VECTOR* v1, VECTOR* v2);
extern long SquareRoot12(long a);
extern int rcos(int a);
extern int rsin(int a);
extern long ratan2(long y, long x);

typedef struct {
    int vert;
    int nvert;
    int norm;
    int nnorm;
    int prim;
    int nprim;
    int scaling;
} TmdObj;

typedef struct {
    int id;
    int flags;
    int nobj;
    TmdObj obj[1];
} TMD;

// Triangle or quad of a TMD model, as ReadTMD returns it.
typedef struct {
    u_long id;
    u_char r0, g0, b0, p0;
    u_char r1, g1, b1, p1;
    u_char r2, g2, b2, p2;
    u_char r3, g3, b3, p3;
    u_short tpage, clut;
    u_char u0, v0, u1, v1;
    u_char u2, v2, u3, v3;
    SVECTOR x0, x1, x2, x3; // vertices
    SVECTOR n0, n1, n2, n3; // normals
    SVECTOR* v_ofs;
    SVECTOR* n_ofs;
    u_short vert0, vert1;
    u_short vert2, vert3;
    u_short norm0, norm1;
    u_short norm2, norm3;
} TMD_PRIM;

extern int OpenTMD(u_long* tmd, int obj_no);
extern TMD_PRIM* ReadTMD(TMD_PRIM* tmdprim);

#endif
