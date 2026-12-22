#include "common.h"
#include "menu.h"

void rl_frontDrawRectangles(Gfx **gfx, s32 count, FrontRectangle *rect, s32 mode);

/* Each corner is an offset from either the near or far edge of the window. */
typedef struct WindowRect {
    s8 right1;
    s8 x1;
    s8 bottom1;
    s8 y1;
    s8 right2;
    s8 x2;
    s8 bottom2;
    s8 y2;
    s8 opacity;
} WindowRect;

static WindowRect sWindowBorder[] = {
    { 0, -4, 0, -4, 1,  4, 0, -3,  26 },
    { 0, -3, 0, -3, 1,  3, 0, -2,  51 },
    { 0, -2, 0, -2, 1,  2, 0, -1,  77 },
    { 0, -1, 0, -1, 1,  1, 0,  0, 102 },
    { 0, -4, 0, -3, 0, -3, 1,  3,  26 },
    { 0, -3, 0, -2, 0, -2, 1,  2,  51 },
    { 0, -2, 0, -1, 0, -1, 1,  1,  77 },
    { 0, -1, 0,  0, 0,  0, 1,  0, 102 },
    { 1,  0, 0,  0, 1,  1, 1,  0, 102 },
    { 1,  1, 0, -1, 1,  2, 1,  1,  77 },
    { 1,  2, 0, -2, 1,  3, 1,  2,  51 },
    { 1,  3, 0, -3, 1,  4, 1,  3,  26 },
    { 0, -1, 1,  0, 1,  1, 1,  1, 102 },
    { 0, -2, 1,  1, 1,  2, 1,  2,  77 },
    { 0, -3, 1,  2, 1,  3, 1,  3,  51 },
    { 0, -4, 1,  3, 1,  4, 1,  4,  26 },
    { 0,  0, 0,  0, 1,  0, 1,  0, 127 },
    { -1, -1, -1, -1, -1, -1, -1, -1, 0 }
};

static WindowRect *sWindowStyles[] = { sWindowBorder };

void fxDrawWindow(Gfx **gfx, u8 style, s32 x, s32 y, s32 width, s32 height, u32 colour) {
    FrontRectangle *rect;
    WindowRect *part;
    FrontRectangle rectangles[24];
    s32 alpha;
    s32 count;

    part = sWindowStyles[style];
    alpha = colour & 0xFF;
    rect = rectangles;
    count = 0;
    colour &= ~0xFF;
    while (part->right1 >= 0 && count < 24) {
        rect->x1 = part->x1 + x;
        if (part->right1) {
            rect->x1 += width;
        }
        rect->y1 = part->y1 + y;
        if (part->bottom1) {
            rect->y1 += height;
        }
        rect->x2 = part->x2 + x;
        if (part->right2) {
            rect->x2 += width;
        }
        rect->y2 = part->y2 + y;
        if (part->bottom2) {
            rect->y2 += height;
        }
        rect->colour = ((part->opacity * alpha) >> 7) | colour;
        count++;
        part++;
        rect++;
    }
    rl_frontDrawRectangles(gfx, count, rectangles, FALSE);
}
