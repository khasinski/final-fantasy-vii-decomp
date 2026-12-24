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
        printf("mode=%08lx\n", img->mode);
    }
    if (GetGraphDebug() == 2) {
        printf("timaddr=%p\n", (void*)timaddr);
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
