// Moves the first bone of a model file up or down; returns its new height.
s32 BattleModelUpdateBoneHeight(BattleModelBones* model, s32 delta) {
    u8* base = model->data;
    BattleModelBone* bone = (BattleModelBone*)(base + model->boneOffset);
    s32 height = delta + bone->height;

    *(volatile s16*)&bone->height = height;
    return height;
}
