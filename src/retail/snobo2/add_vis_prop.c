//! PSYQ=3.5

#include <common.h>
#include <libgte.h>

typedef struct {
    /* 0x00 */ s16 type;
    /* 0x02 */ s16 variant;
    /* 0x04 */ u32 pad04;
    /* 0x08 */ void* verts;
    /* 0x0C */ MATRIX mat;
} SnoboVisibleProp;

typedef struct {
    /* 0x00 */ u8 pad00[0x24];
    /* 0x24 */ s16 variant;
    /* 0x26 */ s16 type;
    /* 0x28 */ u8 pad28[0x0E];
    /* 0x36 */ s16 propCount;
    /* 0x38 */ u32 pad38;
    /* 0x3C */ void* verts;
    /* 0x40 */ u32 pad40;
    /* 0x44 */ MATRIX mat;
} SnoboAddPropWork;

extern SnoboVisibleProp g_SnoboVisibleProps[];

void SnoboAddVisibleProp(SnoboAddPropWork* work) {
    SnoboVisibleProp* prop = &g_SnoboVisibleProps[work->propCount];

    prop->type = work->type;
    prop->variant = work->variant;
    prop->verts = work->verts;
    prop->mat = work->mat;
    work->propCount++;
}
