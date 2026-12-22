//! PSYQ=3.6 CC1=2.6.3 COMM=true

#include <common.h>

typedef struct {
    u32 vertices;
    s32 vertexCount;
    u32 normals;
    s32 normalCount;
    u32 primitives;
    s32 primitiveCount;
    s32 scale;
} SnowTmdObject;

typedef struct {
    u32 id;
    u32 flags;
    s32 objectCount;
    SnowTmdObject objects[1];
} SnowTmd;

// Offsets in this TMD variant are relative to the object table.
// Bit 31 marks a table whose pointers have already been fixed up.
void SnowRelocateTmd(SnowTmd* model) {
    SnowTmdObject* obj;
    s32 count;
    u32 baseWord;

    if (!(model->flags & 0x80000000)) {
        obj = model->objects;
        baseWord = (u32)obj >> 2;
        for (count = model->objectCount; --count != -1; ++obj) {
            obj->vertices += baseWord << 2;
            obj->normals += baseWord << 2;
            obj->primitives += baseWord << 2;
        }
        model->flags |= 0x80000000;
    }
}
