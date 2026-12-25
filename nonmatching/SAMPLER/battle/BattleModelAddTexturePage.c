typedef struct {
    s16 parent;
    s16 height;
} BattleModelBone;

typedef struct {
    s32 boneOffset; // from data
    u8 data[1];
} BattleModelBones;

// Moves the first bone of a model file up or down; returns its new height.
s32 BattleModelAddTexturePage(BattleModelBones* model, s32 delta) {
    u8* base = model->data;
    BattleModelBone* bone = (BattleModelBone*)(base + model->boneOffset);
    s32 height = delta + bone->height;

    *(volatile s16*)&bone->height = height;
    return height;
}
