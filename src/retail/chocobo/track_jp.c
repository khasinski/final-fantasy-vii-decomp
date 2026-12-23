//! PSYQ=3.3 CC1=2.7.2 UNROLL=true

#include <game.h>
#include <libgte.h>
#include <psxsdk/inline_c.h>
#include "track_range.h"

void ChocoboDrawTrackTris(void) {
    ChocoboTri* tri;
    POLY_G3* p;
    OT_TYPE* ot;
    s32 flag;
    VECTOR unused;
    s32 opz;
    ChocoboGpuBuffer** gfx;
    s32 i;
    s32 n;

    n = 0;
    for (i = 0; i < (*&g_ChocoboTrackHolder.track)->nTris; i++) {
        gfx = &g_ChocoboCurBuf;
        tri = &(*&g_ChocoboTrackHolder.track)->tris[i];
        gte_ldv3c(tri->v);
        gte_rtpt();
        p = &(*gfx)->polys[n];
        *(u32*)&p->r0 = tri->rgb[0];
        setPolyG3(p);
        gte_readflg(flag);
        if (flag < 0) {
            continue;
        }
        gte_nclip();
        *(u32*)&p->r1 = tri->rgb[1];
        *(u32*)&p->r2 = tri->rgb[2];
        gte_stopz(&opz);
        if (opz < 0) {
            continue;
        }
        if (n > 0xF8) {
            return;
        }
        gte_stsxy3_g3(p);
        ot = &(*gfx)->ot2[1];
        addPrim(ot, p);
        n++;
    }
}

// The track is a ring, so the visible part can wrap round its end.
void ChocoboDrawTrackSegments(void) {
    s32 count = g_ChocoboTrackHolder.track->count;
    s32 start = (g_ChocoboFirstSegment + count) % count;
    s32 end = (g_ChocoboTrackHolder.unk4 + count) % count;

    g_ChocoboSegmentPrims = 0;
    if (end < start) {
        ChocoboDrawTrackSegmentRange(0, end);
        ChocoboDrawTrackSegmentRange(start, count);
    } else {
        ChocoboDrawTrackSegmentRange(start, end);
    }
}
