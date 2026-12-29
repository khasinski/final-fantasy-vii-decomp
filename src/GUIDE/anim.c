//! PSYQ=3.5 O=1
#include "anim.h"

#define SPRITE_NO_SHADING 0x40
#define SPRITE_NO_ROTATION 0x08000000
#define SPRITE_BLEND 0x40000000

extern s32 g_Width, g_Height;

void GsSortSprite(GuideSprite* sprite, GsOT* table, u16 depth);
void GsSortFastSprite(GuideSprite* sprite, GsOT* table, u16 depth);

AnimPicture* GuideAnimPicture(GuideAnim* anim, s32 index) {
    s32 i;
    AnimPicture* picture;

    picture = (AnimPicture*)&anim->file->frames[anim->frameCount];
    for (i = 0; i < index; i++) {
        picture = (AnimPicture*)&picture->sprites[picture->count];
    }
    return picture;
}

void GuideDrawAnim(GuideAnim* anim) {
    GuideSprite sprite;
    AnimPicture* picture;
    AnimSprite* sprites;
    s32 i, count;

    if (anim->wait == 0) {
        picture = GuideAnimPicture(anim, anim->picture);
        count = picture->count;
        sprites = picture->sprites;
        for (i = count - 1; i >= 0; i--) {
            sprites[i].sprite.x =
                anim->x - g_Width / 2 + sprites[i].x + sprites[i].sprite.centerX + anim->frames[anim->frame].x;
            sprites[i].sprite.y =
                anim->y - g_Height / 2 + sprites[i].y + sprites[i].sprite.centerY + anim->frames[anim->frame].y;
            if (anim->brightness != -1) {
                sprites[i].sprite.r = sprites[i].sprite.g = sprites[i].sprite.b = anim->brightness;
                sprites[i].sprite.attribute &= ~SPRITE_NO_SHADING;
            }
            if (anim->brightness == 128) {
                sprites[i].sprite.attribute |= SPRITE_NO_SHADING;
            }
            if (-g_Width / 2 - 256 < sprites[i].sprite.x && sprites[i].sprite.x < g_Width &&
                sprites[i].sprite.y > -240 && sprites[i].sprite.y < 240) {
                sprite = sprites[i].sprite;
                if (sprite.scaleX == 0x1000 && sprite.scaleY == 0x1000 && sprite.rotate == 0) {
                    sprite.x -= sprites[i].sprite.centerX;
                    sprite.y -= sprites[i].sprite.centerY;
                    GsSortFastSprite(&sprite, &g_OrderingTables[g_Buffer], anim->priority);
                } else {
                    sprite.scaleY--;
                    GsSortSprite(&sprite, &g_OrderingTables[g_Buffer], anim->priority);
                }
            }
        }
    }
}

void GuideDrawAnimFast(GuideAnim* anim) {
    AnimPicture* picture;
    AnimSprite* sprites;
    s32 i, count;

    if (anim->wait == 0) {
        picture = GuideAnimPicture(anim, anim->picture);
        count = picture->count;
        sprites = picture->sprites;
        for (i = count - 1; i >= 0; i--) {
            sprites[i].sprite.x = anim->x - g_Width / 2 + sprites[i].x + anim->frames[anim->frame].x;
            sprites[i].sprite.y = anim->y - g_Height / 2 + sprites[i].y + anim->frames[anim->frame].y;
            if (anim->brightness != -1) {
                sprites[i].sprite.r = sprites[i].sprite.g = sprites[i].sprite.b = anim->brightness;
                sprites[i].sprite.attribute &= ~SPRITE_NO_SHADING;
            }
            if (anim->brightness == 128) {
                sprites[i].sprite.attribute |= SPRITE_NO_SHADING;
            }
            if (-g_Width / 2 - 256 < sprites[i].sprite.x && sprites[i].sprite.x < g_Width &&
                sprites[i].sprite.y > -240 && sprites[i].sprite.y < 240) {
                GsSortFastSprite(&sprites[i].sprite, &g_OrderingTables[g_Buffer], anim->priority);
            }
        }
    }
}

// Draws a picture through copies of its sprites, turned and scaled around its middle.
void GuideDrawAnimScaled(GuideAnim* anim, AnimSprite* copy, s32 index, s32 x, s32 y, s32 scaleX, s32 scaleY,
                         s32 rotate) {
    AnimPicture* picture = anim->pictures[index];
    s32 count = picture->count;
    AnimSprite* sprites = picture->sprites;
    AnimSprite* sprite = sprites;
    s32 i;
    s32 left = 10000;
    s32 top = 10000;
    s32 right = -10000;
    s32 bottom = -10000;
    s32 width, height;

    for (i = 0; i < count; i++) {
        if (left > sprite->x) {
            left = sprite->x;
        }
        if (right < sprite->x + sprite->sprite.width) {
            right = sprite->x + sprite->sprite.width;
        }
        if (top > sprite->y) {
            top = sprite->y;
        }
        if (bottom < sprite->y + sprite->sprite.height) {
            bottom = sprite->y + sprite->sprite.height;
        }
        sprite++;
    }
    width = right - left;
    height = bottom - top;
    for (i = 0; i < count; i++) {
        *copy = *sprites;
        copy->sprite.scaleX = scaleX;
        copy->sprite.scaleY = scaleY;
        copy->sprite.centerX = width / 2 - copy->x;
        copy->sprite.centerY = height / 2 - copy->y;
        if (count != 1) {
            copy->sprite.x = anim->x - g_Width / 2 + copy->x + copy->sprite.centerX + x;
            copy->sprite.y = anim->y - g_Height / 2 + copy->y + copy->sprite.centerY + y;
        } else {
            copy->sprite.x = anim->x - g_Width / 2 + copy->x + copy->sprite.centerX * scaleX / 4095 + x;
            copy->sprite.y = anim->y - g_Height / 2 + copy->y + copy->sprite.centerY * scaleY / 4095 + y;
        }
        copy->sprite.rotate = rotate;
        copy->sprite.attribute = (copy->sprite.attribute & ~SPRITE_NO_ROTATION) | SPRITE_BLEND;
        GsSortSprite(&copy->sprite, &g_OrderingTables[g_Buffer], anim->priority);
        copy++;
        sprites++;
    }
}

void GuideSetAnimClut(GuideAnim* anim, s32 x, s32 y) {
    AnimPicture* picture;
    AnimSprite* sprites;
    s32 i, j, count;

    for (i = 0; i < anim->pictureCount; i++) {
        picture = GuideAnimPicture(anim, i);
        count = picture->count;
        sprites = picture->sprites;
        for (j = 0; j < count; j++) {
            sprites[j].sprite.clutX = x;
            sprites[j].sprite.clutY = y;
        }
    }
}

void GuideSetAnimTexture(GuideAnim* anim, s32 texture) {
    AnimPicture* picture;
    AnimSprite* sprites;
    s32 i, j, count;

    for (i = 0; i < anim->pictureCount; i++) {
        picture = GuideAnimPicture(anim, i);
        count = picture->count;
        sprites = picture->sprites;
        for (j = 0; j < count; j++) {
            sprites[j].sprite.tpage = texture;
        }
    }
}

void GuideReplaceAnimTexture(GuideAnim* anim, s32 old, s32 texture) {
    AnimPicture* picture;
    AnimSprite* sprites;
    s32 i, j, count;

    for (i = 0; i < anim->pictureCount; i++) {
        picture = GuideAnimPicture(anim, i);
        count = picture->count;
        sprites = picture->sprites;
        for (j = 0; j < count; j++) {
            if (sprites[j].sprite.tpage == old) {
                sprites[j].sprite.tpage = texture;
            }
        }
    }
}

void GuideAdvanceAnim(GuideAnim* anim, s32 mode) {
    if (mode == ANIM_ONCE_AND_STOP && anim->frame >= anim->frameCount - 1) {
        anim->wait = 1;
    } else if (anim->wait != 0) {
        anim->wait--;
    } else if (anim->time > 1) {
        anim->time--;
    } else {
        switch (mode) {
        case ANIM_ONCE:
            if (anim->frame < anim->frameCount - 1) {
                anim->frame++;
            }
            break;
        case ANIM_LOOP:
            anim->frame = (anim->frame + 1) % anim->frameCount;
            break;
        case ANIM_ONCE_AND_STOP:
            if (anim->frame < anim->frameCount - 1) {
                anim->frame++;
            } else {
                anim->wait = 1;
            }
            break;
        case ANIM_REVERSE:
            anim->frame = (anim->frameCount + anim->frame - 1) % anim->frameCount;
            break;
        }
        anim->picture = anim->frames[anim->frame].picture;
        anim->time = anim->frames[anim->frame].time;
    }
    anim->ticks++;
}

void GuideSetAnimFrame(GuideAnim* anim, s16 frame) {
    anim->frame = frame;
    anim->picture = anim->frames[frame].picture;
    anim->time = anim->frames[anim->frame].time;
}

void GuideMoveAnim(GuideAnim* anim, s16 x, s16 y) {
    anim->x = x;
    anim->y = y;
}

void GuideInitAnim(GuideAnim* anim, AnimFile* file) {
    s32 i;
    AnimPicture* picture;

    anim->file = file;
    anim->pictureCount = file->pictureCount;
    anim->frameCount = file->frameCount;
    picture = (AnimPicture*)&file->frames[anim->frameCount];
    for (i = 0; i < anim->pictureCount; i++) {
        anim->pictures[i] = picture;
        picture = (AnimPicture*)&picture->sprites[picture->count];
    }
    anim->frames = file->frames;
    anim->frame = 0;
    anim->picture = anim->frames[0].picture;
    anim->time = anim->frames[0].time;
    anim->priority = 0;
    anim->y = 0;
    anim->x = 0;
    anim->wait = 0;
    anim->brightness = -1;
    anim->ticks = 0;
    anim->draw = GuideDrawAnim;
    anim->drawScaled = GuideDrawAnimScaled;
    anim->move = GuideMoveAnim;
    anim->advance = GuideAdvanceAnim;
    anim->setClut = GuideSetAnimClut;
    anim->setTexture = GuideSetAnimTexture;
    anim->replaceTexture = GuideReplaceAnimTexture;
    anim->setFrame = GuideSetAnimFrame;
}
