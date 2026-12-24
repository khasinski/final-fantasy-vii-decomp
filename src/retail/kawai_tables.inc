// Both minigames carry the same 8-bit angle and lighting tables as the
// PREVIEWS field renderer, down to the pointer to face texture data.
typedef struct {
    s16 sinCos[256][2];
    SVECTOR normals[240];
    void* faceTextures;
} KawaiTables;

KawaiTables KAWAI_TABLES = {
    {
#include "../PREVIEWS/overlays/field/field_kawai_sin_cos.inc"
    },
    {
#include "../PREVIEWS/overlays/field/field_kawai_normals.inc"
    },
    FACE_TEXTURE_DATA, // where FIELD loads the texture data of the faces, not used by the minigames
};
