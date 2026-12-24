//! PSYQ=3.3
// Provenance: psyz (decomp/src/libgpu/tmd.c), see docs/sdk-sources.md.

#include <common.h>
#include <libgte.h>
#include <libgpu.h>

int printf(const char* fmt, ...);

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

extern unsigned int* tim;
extern u_long* v_ofs;
extern u_long* n_ofs;
extern u_long* t_prim;
extern int n_prim;

int get_tim_addr(unsigned int* addr, TIM_IMAGE* img);
int get_tmd_addr(TMD* tmd, int obj_no, u_long** t_prim, u_long** v_ofs, u_long** n_ofs);
int unpack_packet(u_long* prim, TMD_PRIM* tmdprim);

int OpenTIM(u_long* addr) {
    tim = (unsigned int*)addr;
    return 0;
}

TIM_IMAGE* ReadTIM(TIM_IMAGE* timimg) {
    u_long len = get_tim_addr(tim, timimg);
    if (len == -1) {
        return NULL;
    }
    tim += len;
    return timimg;
}

int OpenTMD(u_long* tmd, int obj_no) {
    u_long len = get_tmd_addr((TMD*)tmd, obj_no, &t_prim, &v_ofs, &n_ofs);
    n_prim = len;
    return len;
}

TMD_PRIM* ReadTMD(TMD_PRIM* tmdprim) {
    int n;
    SVECTOR* v;
    SVECTOR* norm;

    if ((n = unpack_packet(t_prim, tmdprim)) < 0) {
        return 0;
    }
    v = (SVECTOR*)(tmdprim->v_ofs = v_ofs);
    norm = (SVECTOR*)(tmdprim->n_ofs = n_ofs);

    tmdprim->n0.vx = norm[tmdprim->norm0].vx;
    tmdprim->n0.vy = norm[tmdprim->norm0].vy;
    tmdprim->n0.vz = norm[tmdprim->norm0].vz;
    tmdprim->n1.vx = norm[tmdprim->norm1].vx;
    tmdprim->n1.vy = norm[tmdprim->norm1].vy;
    tmdprim->n1.vz = norm[tmdprim->norm1].vz;
    tmdprim->n2.vx = norm[tmdprim->norm2].vx;
    tmdprim->n2.vy = norm[tmdprim->norm2].vy;
    tmdprim->n2.vz = norm[tmdprim->norm2].vz;
    t_prim = (u_long*)((u_char*)t_prim + n);
    tmdprim->n3.vx = norm[tmdprim->norm3].vx;
    tmdprim->n3.vy = norm[tmdprim->norm3].vy;
    tmdprim->n3.vz = norm[tmdprim->norm3].vz;

    tmdprim->x0.vx = v[tmdprim->vert0].vx;
    tmdprim->x0.vy = v[tmdprim->vert0].vy;
    tmdprim->x0.vz = v[tmdprim->vert0].vz;
    tmdprim->x1.vx = v[tmdprim->vert1].vx;
    tmdprim->x1.vy = v[tmdprim->vert1].vy;
    tmdprim->x1.vz = v[tmdprim->vert1].vz;
    tmdprim->x2.vx = v[tmdprim->vert2].vx;
    tmdprim->x2.vy = v[tmdprim->vert2].vy;
    tmdprim->x2.vz = v[tmdprim->vert2].vz;
    tmdprim->x3.vx = v[tmdprim->vert3].vx;
    tmdprim->x3.vy = v[tmdprim->vert3].vy;
    tmdprim->x3.vz = v[tmdprim->vert3].vz;

    return tmdprim;
}

int get_tim_addr(unsigned int* timaddr, TIM_IMAGE* img) {
    unsigned int clut_len;
    unsigned int img_len;
    if (*(int*)timaddr++ != 0x10) {
        return -1;
    }
    img->mode = *timaddr++;
    if (GetGraphDebug() == 2) {
        printf("id  =%08x\n", 0x10);
    }
    if (GetGraphDebug() == 2) {
        printf("mode=%08x\n", img->mode);
    }
    if (GetGraphDebug() == 2) {
        printf("timaddr=%08x\n", (void*)timaddr);
    }
    if (img->mode & 8) {
        clut_len = *timaddr >> 2;
        img->crect = (RECT*)(timaddr + 1);
        img->caddr = (u_long*)(timaddr + 3);
        timaddr = &timaddr[clut_len];
    } else {
        img->crect = NULL;
        img->caddr = NULL;
        clut_len = 0;
    }
    img_len = *timaddr >> 2;
    img->prect = (RECT*)(timaddr + 1);
    img->paddr = (u_long*)(timaddr + 3);
    return (int)(2 + clut_len + img_len);
}

int get_tmd_addr(TMD* tmd, int objid, u_long** t_prim_out, u_long** v_ofs_out, u_long** n_ofs_out) {
    TmdObj* obj = tmd->obj;
    if (GetGraphDebug() == 2) {
        printf("analizing TMD...\n");
    }
    if (GetGraphDebug() == 2) {
        printf("\tid=%08X, flags=%d, nobj=%d, objid=%d\n", tmd->id, tmd->flags, tmd->nobj, objid);
    }
    if (GetGraphDebug() == 2) {
        printf("\tvert=%08X, nvert=%d\n", obj[objid].vert, obj[objid].nvert);
    }
    if (GetGraphDebug() == 2) {
        printf("\tnorm=%08X, nnorm=%d\n", obj[objid].norm, obj[objid].nnorm);
    }
    if (GetGraphDebug() == 2) {
        printf("\tprim=%08X, nprim=%d\n", obj[objid].prim, obj[objid].nprim);
    }
    *v_ofs_out = (u_long*)((unsigned char*)obj + obj[objid].vert);
    *n_ofs_out = (u_long*)((unsigned char*)obj + obj[objid].norm);
    *t_prim_out = (u_long*)((unsigned char*)obj + obj[objid].prim);
    return obj[objid].nprim;
}

#undef memset
void* memset(void* dst, int val, int len);

int unpack_packet(u_long* prim, TMD_PRIM* p) {
    u_char* s = (u_char*)prim;
    memset(p, 0, 4);
    p->id = *prim;
    switch (p->id & 0xFDFFFFFF) {
    case 0x20000304:
        if (GetGraphDebug() == 2) {
            printf("F3L ");
        }
        p->r0 = s[4];
        p->g0 = s[5];
        p->b0 = s[6];
        p->r1 = s[4];
        p->g1 = s[5];
        p->b1 = s[6];
        p->r2 = s[4];
        p->g2 = s[5];
        p->b2 = s[6];
        p->vert0 = *(u_short*)(s + 10);
        p->vert1 = *(u_short*)(s + 12);
        p->vert2 = *(u_short*)(s + 14);
        p->norm0 = *(u_short*)(s + 8);
        p->norm1 = *(u_short*)(s + 8);
        p->norm2 = *(u_short*)(s + 8);
        return 0x10;
    case 0x30000406:
        if (GetGraphDebug() == 2) {
            printf("G3L ");
        }
        p->r0 = s[4];
        p->g0 = s[5];
        p->b0 = s[6];
        p->r1 = s[4];
        p->g1 = s[5];
        p->b1 = s[6];
        p->r2 = s[4];
        p->g2 = s[5];
        p->b2 = s[6];
        p->vert0 = *(u_short*)(s + 10);
        p->vert1 = *(u_short*)(s + 14);
        p->vert2 = *(u_short*)(s + 18);
        p->norm0 = *(u_short*)(s + 8);
        p->norm1 = *(u_short*)(s + 12);
        p->norm2 = *(u_short*)(s + 16);
        return 0x14;
    case 0x24000507:
        if (GetGraphDebug() == 2) {
            printf("FT3L ");
        }
        p->tpage = *(u_short*)(s + 10);
        p->clut = *(u_short*)(s + 6);
        p->u0 = s[4];
        p->v0 = s[5];
        p->u1 = s[8];
        p->v1 = s[9];
        p->u2 = s[12];
        p->v2 = s[13];
        p->vert0 = *(u_short*)(s + 18);
        p->vert1 = *(u_short*)(s + 20);
        p->vert2 = *(u_short*)(s + 22);
        p->norm0 = *(u_short*)(s + 16);
        p->norm1 = *(u_short*)(s + 16);
        p->norm2 = *(u_short*)(s + 16);
        return 0x18;
    case 0x34000609:
        if (GetGraphDebug() == 2) {
            printf("GT3L ");
        }
        p->tpage = *(u_short*)(s + 10);
        p->clut = *(u_short*)(s + 6);
        p->u0 = s[4];
        p->v0 = s[5];
        p->u1 = s[8];
        p->v1 = s[9];
        p->u2 = s[12];
        p->v2 = s[13];
        p->vert0 = *(u_short*)(s + 18);
        p->vert1 = *(u_short*)(s + 22);
        p->vert2 = *(u_short*)(s + 26);
        p->norm0 = *(u_short*)(s + 16);
        p->norm1 = *(u_short*)(s + 20);
        p->norm2 = *(u_short*)(s + 24);
        return 0x1c;
    case 0x21010304:
        if (GetGraphDebug() == 2) {
            printf("F3 ");
        }
        p->r0 = s[4];
        p->g0 = s[5];
        p->b0 = s[6];
        p->r1 = s[4];
        p->g1 = s[5];
        p->b1 = s[6];
        p->r2 = s[4];
        p->g2 = s[5];
        p->b2 = s[6];
        p->vert0 = *(u_short*)(s + 8);
        p->vert1 = *(u_short*)(s + 10);
        p->vert2 = *(u_short*)(s + 12);
        return 0x10;
    case 0x31010506:
        if (GetGraphDebug() == 2) {
            printf("G3 ");
        }
        p->r0 = s[4];
        p->g0 = s[5];
        p->b0 = s[6];
        p->r1 = s[8];
        p->g1 = s[9];
        p->b1 = s[10];
        p->r2 = s[12];
        p->g2 = s[13];
        p->b2 = s[14];
        p->vert0 = *(u_short*)(s + 16);
        p->vert1 = *(u_short*)(s + 18);
        p->vert2 = *(u_short*)(s + 20);
        return 0x18;
    case 0x25010607:
        if (GetGraphDebug() == 2) {
            printf("FT3 ");
        }
        p->tpage = *(u_short*)(s + 10);
        p->clut = *(u_short*)(s + 6);
        p->u0 = s[4];
        p->v0 = s[5];
        p->u1 = s[8];
        p->v1 = s[9];
        p->u2 = s[12];
        p->v2 = s[13];
        p->r0 = s[16];
        p->g0 = s[17];
        p->b0 = s[18];
        p->r1 = s[16];
        p->g1 = s[17];
        p->b1 = s[18];
        p->r2 = s[16];
        p->g2 = s[17];
        p->b2 = s[18];
        p->vert0 = *(u_short*)(s + 20);
        p->vert1 = *(u_short*)(s + 22);
        p->vert2 = *(u_short*)(s + 24);
        return 0x1c;
    case 0x35010809:
        if (GetGraphDebug() == 2) {
            printf("GT3 ");
        }
        p->tpage = *(u_short*)(s + 10);
        p->clut = *(u_short*)(s + 6);
        p->u0 = s[4];
        p->v0 = s[5];
        p->u1 = s[8];
        p->v1 = s[9];
        p->u2 = s[12];
        p->v2 = s[13];
        p->vert0 = *(u_short*)(s + 28);
        p->vert1 = *(u_short*)(s + 30);
        p->vert2 = *(u_short*)(s + 32);
        p->r0 = s[16];
        p->g0 = s[17];
        p->b0 = s[18];
        p->r1 = s[20];
        p->g1 = s[21];
        p->b1 = s[22];
        p->r2 = s[24];
        p->g2 = s[25];
        p->b2 = s[26];
        return 0x24;
    case 0x28000405:
        if (GetGraphDebug() == 2) {
            printf("F4L ");
        }
        p->r0 = s[4];
        p->g0 = s[5];
        p->b0 = s[6];
        p->r1 = s[4];
        p->g1 = s[5];
        p->b1 = s[6];
        p->r2 = s[4];
        p->g2 = s[5];
        p->b2 = s[6];
        p->r3 = s[4];
        p->g3 = s[5];
        p->b3 = s[6];
        p->vert0 = *(u_short*)(s + 10);
        p->vert1 = *(u_short*)(s + 12);
        p->vert2 = *(u_short*)(s + 14);
        p->vert3 = *(u_short*)(s + 16);
        p->norm0 = *(u_short*)(s + 8);
        p->norm1 = *(u_short*)(s + 8);
        p->norm2 = *(u_short*)(s + 8);
        p->norm3 = *(u_short*)(s + 8);
        return 0x14;
    case 0x38000508:
        if (GetGraphDebug() == 2) {
            printf("G4L ");
        }
        p->r0 = s[4];
        p->g0 = s[5];
        p->b0 = s[6];
        p->r1 = s[4];
        p->g1 = s[5];
        p->b1 = s[6];
        p->r2 = s[4];
        p->g2 = s[5];
        p->b2 = s[6];
        p->r3 = s[4];
        p->g3 = s[5];
        p->b3 = s[6];
        p->vert0 = *(u_short*)(s + 10);
        p->vert1 = *(u_short*)(s + 14);
        p->vert2 = *(u_short*)(s + 18);
        p->vert3 = *(u_short*)(s + 22);
        p->norm0 = *(u_short*)(s + 8);
        p->norm1 = *(u_short*)(s + 12);
        p->norm2 = *(u_short*)(s + 16);
        p->norm3 = *(u_short*)(s + 20);
        return 0x18;
    case 0x2C000709:
        if (GetGraphDebug() == 2) {
            printf("FT4L ");
        }
        p->tpage = *(u_short*)(s + 10);
        p->clut = *(u_short*)(s + 6);
        p->u0 = s[4];
        p->v0 = s[5];
        p->u1 = s[8];
        p->v1 = s[9];
        p->u2 = s[12];
        p->v2 = s[13];
        p->u3 = s[16];
        p->v3 = s[17];
        p->vert0 = *(u_short*)(s + 22);
        p->vert1 = *(u_short*)(s + 24);
        p->vert2 = *(u_short*)(s + 26);
        p->vert3 = *(u_short*)(s + 28);
        p->norm0 = *(u_short*)(s + 20);
        p->norm1 = *(u_short*)(s + 20);
        p->norm2 = *(u_short*)(s + 20);
        p->norm3 = *(u_short*)(s + 20);
        return 0x20;
    case 0x3C00080C:
        if (GetGraphDebug() == 2) {
            printf("GT4L ");
        }
        p->tpage = *(u_short*)(s + 10);
        p->clut = *(u_short*)(s + 6);
        p->u0 = s[4];
        p->v0 = s[5];
        p->u1 = s[8];
        p->v1 = s[9];
        p->u2 = s[12];
        p->v2 = s[13];
        p->u3 = s[16];
        p->v3 = s[17];
        p->vert0 = *(u_short*)(s + 22);
        p->vert1 = *(u_short*)(s + 26);
        p->vert2 = *(u_short*)(s + 30);
        p->vert3 = *(u_short*)(s + 34);
        p->norm0 = *(u_short*)(s + 20);
        p->norm1 = *(u_short*)(s + 24);
        p->norm2 = *(u_short*)(s + 28);
        p->norm3 = *(u_short*)(s + 32);
        return 0x24;
    case 0x29010305:
        if (GetGraphDebug() == 2) {
            printf("F4 ");
        }
        p->r0 = s[4];
        p->g0 = s[5];
        p->b0 = s[6];
        p->r1 = s[4];
        p->g1 = s[5];
        p->b1 = s[6];
        p->r2 = s[4];
        p->g2 = s[5];
        p->b2 = s[6];
        p->r3 = s[4];
        p->g3 = s[5];
        p->b3 = s[6];
        p->vert0 = *(u_short*)(s + 8);
        p->vert1 = *(u_short*)(s + 10);
        p->vert2 = *(u_short*)(s + 12);
        p->vert3 = *(u_short*)(s + 14);
        return 0x10;
    case 0x39010608:
        if (GetGraphDebug() == 2) {
            printf("G4 ");
        }
        p->r0 = s[4];
        p->g0 = s[5];
        p->b0 = s[6];
        p->r1 = s[8];
        p->g1 = s[9];
        p->b1 = s[10];
        p->r2 = s[12];
        p->g2 = s[13];
        p->b2 = s[14];
        p->r3 = s[16];
        p->g3 = s[17];
        p->b3 = s[18];
        p->vert0 = *(u_short*)(s + 20);
        p->vert1 = *(u_short*)(s + 22);
        p->vert2 = *(u_short*)(s + 24);
        p->vert3 = *(u_short*)(s + 26);
        return 0x1c;
    case 0x2D010709:
        if (GetGraphDebug() == 2) {
            printf("FT4 ");
        }
        p->tpage = *(u_short*)(s + 10);
        p->clut = *(u_short*)(s + 6);
        p->u0 = s[4];
        p->v0 = s[5];
        p->u1 = s[8];
        p->v1 = s[9];
        p->u2 = s[12];
        p->v2 = s[13];
        p->u3 = s[16];
        p->v3 = s[17];
        p->r0 = s[20];
        p->g0 = s[21];
        p->b0 = s[22];
        p->r1 = s[20];
        p->g1 = s[21];
        p->b1 = s[22];
        p->r2 = s[20];
        p->g2 = s[21];
        p->b2 = s[22];
        p->r3 = s[20];
        p->g3 = s[21];
        p->b3 = s[22];
        p->vert0 = *(u_short*)(s + 24);
        p->vert1 = *(u_short*)(s + 26);
        p->vert2 = *(u_short*)(s + 28);
        p->vert3 = *(u_short*)(s + 30);
        return 0x20;
    case 0x3D010A0C:
        if (GetGraphDebug() == 2) {
            printf("GT4 ");
        }
        p->tpage = *(u_short*)(s + 10);
        p->clut = *(u_short*)(s + 6);
        p->u0 = s[4];
        p->v0 = s[5];
        p->u1 = s[8];
        p->v1 = s[9];
        p->u2 = s[12];
        p->v2 = s[13];
        p->u3 = s[16];
        p->v3 = s[17];
        p->vert0 = *(u_short*)(s + 36);
        p->vert1 = *(u_short*)(s + 38);
        p->vert2 = *(u_short*)(s + 40);
        p->vert3 = *(u_short*)(s + 42);
        p->r0 = s[20];
        p->g0 = s[21];
        p->b0 = s[22];
        p->r1 = s[24];
        p->g1 = s[25];
        p->b1 = s[26];
        p->r2 = s[28];
        p->g2 = s[29];
        p->b2 = s[30];
        p->r3 = s[32];
        p->g3 = s[33];
        p->b3 = s[34];
        return 0x2c;
    default:
        printf("unsupported type (%08x)\n", p->id & 0xFDFFFFFF);
        return -1;
    }
}
