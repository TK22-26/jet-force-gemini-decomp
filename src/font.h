#ifndef _FONT_H_
#define _FONT_H_

#include "common.h"
#include "enums.h"

enum WindowFlags {
    DIALOGUE_BOX_UNUSED_01 = 0x0001,
    DIALOGUE_BOX_VERTS = 0x4000,
    WINDOW_CLOSED = 0x7FFF,
    WINDOW_OPEN = 0x8000,
    DIALOGUE_BOX_UNK_02 = 0xBFFF,
    DIALOGUE_BOX_UNUSED_02 = 0xFFFE
};

typedef enum TextFonts {
    FONT_COLOURFUL,
    FONT_SMALL,
    FONT_LARGE,
    FONT_UNK_FF = 255
} TextFonts;

// typedef enum HorizontalAlignmentFlags {
//     HORZ_ALIGN_LEFT   = 0,
//     HORZ_ALIGN_RIGHT  = 1,
//     HORZ_ALIGN_CENTER = 4
// } HorizontalAlignmentFlags;

// typedef enum VerticalAlignmentFlags {
//     VERT_ALIGN_TOP    = 0,
//     VERT_ALIGN_BOTTOM = 2,
//     VERT_ALIGN_MIDDLE = 8
// } VerticalAlignmentFlags;

// typedef enum AlignmentFlags {
//     ALIGN_TOP_LEFT      = VERT_ALIGN_TOP    | HORZ_ALIGN_LEFT,
//     ALIGN_TOP_CENTER    = VERT_ALIGN_TOP    | HORZ_ALIGN_CENTER,
//     ALIGN_TOP_RIGHT     = VERT_ALIGN_TOP    | HORZ_ALIGN_RIGHT,
//     ALIGN_MIDDLE_LEFT   = VERT_ALIGN_MIDDLE | HORZ_ALIGN_LEFT,
//     ALIGN_MIDDLE_CENTER = VERT_ALIGN_MIDDLE | HORZ_ALIGN_CENTER,
//     ALIGN_MIDDLE_RIGHT  = VERT_ALIGN_MIDDLE | HORZ_ALIGN_RIGHT,
//     ALIGN_BOTTOM_LEFT   = VERT_ALIGN_BOTTOM | HORZ_ALIGN_LEFT,
//     ALIGN_BOTTOM_CENTER = VERT_ALIGN_BOTTOM | HORZ_ALIGN_CENTER,
//     ALIGN_BOTTOM_RIGHT  = VERT_ALIGN_BOTTOM | HORZ_ALIGN_RIGHT
// } AlignmentFlags;

/* Size: 0x10 bytes. Asset 0x3A holds four of these. */
typedef struct FontHeader {
    /* 0x00 */ u8 width; // Glyph texture width
    /* 0x01 */ u8 height; // Glyph texture height
    /* 0x02 */ u8 charWidth; // Advance of a space or unprintable character
    /* 0x03 */ u8 lineHeight;
    /* 0x04 */ s32 glyphOffset; // Offset of the first glyph in asset 0x3B
    /* 0x08 */ s16 glyphSize; // Bytes per glyph, including FontGlyphHeader
    /* 0x0A */ u16 format; // FontFormats
    /* 0x0C */ Gfx *dList; // Set by fontCreateDisplayList
} FontHeader;

typedef enum FontFormats {
    FONT_FORMAT_IA4,
    FONT_FORMAT_IA8,
    FONT_FORMAT_RGBA32,
    FONT_FORMAT_RGBA16,
    FONT_FORMAT_RGBA16_I4, // Colour texture with a second I4 texture
    FONT_FORMAT_I4,
    FONT_FORMAT_I8,
    FONT_FORMAT_I4_ALT
} FontFormats;

/* Size: 0x10 bytes. Stored in front of each glyph's texture data. */
typedef struct FontGlyphHeader {
    /* 0x00 */ u16 texture; // Texture offset from the start of the glyph
    /* 0x02 */ u16 texture2; // Second texture offset, FONT_FORMAT_RGBA16_I4 only
    /* 0x04 */ u8 ulx;
    /* 0x05 */ u8 uly;
    /* 0x06 */ u8 lrx;
    /* 0x07 */ u8 lry;
    /* 0x08 */ u8 advance;
    /* 0x09 */ u8 pad09[7];
} FontGlyphHeader;

#define FONT_NONE 0xFF
#define FONT_CACHE_LINE_COUNT 256
#define FONT_CACHE_LINE_SIZE 0x80

/* Size: 0x10 bytes. One for each FONT_CACHE_LINE_SIZE block of the cache. */
typedef struct FontCacheLine {
    /* 0x00 */ u8 font;
    /* 0x01 */ u8 character;
    /* 0x02 */ u16 offset; // Offset of this block in the cache
    /* 0x04 */ u8 timer; // Frames until the block can be reused
    /* 0x05 */ u8 continued; // Number of blocks after this one in the glyph
    /* 0x06 */ u16 texture;
    /* 0x08 */ u16 texture2;
    /* 0x0A */ u8 ulx;
    /* 0x0B */ u8 uly;
    /* 0x0C */ u8 lrx;
    /* 0x0D */ u8 lry;
    /* 0x0E */ u8 advance;
    /* 0x0F */ u8 pad0F;
} FontCacheLine;

extern char *combineBuffer;
extern char *printBuffer;
extern char *convertBuffer;
extern DialogueBoxBackground Window[];
extern u8 fontInUse;
extern u8 buttonMode;
extern s16 D_80103FB2_BE7F2; //Window->y2
extern s16 D_80103FB4_BE7F4; //Window->width
extern DialogueBoxBackground D_80103FD0_BE810; //Window[1]
//Window noise?
extern s32 D_800A6EA8_A7AA8;
extern s32 D_800A6EAC_A7AAC;
extern s32 D_800A6EB0_A7AB0;
// Descending powers of 10
extern s32 D_800A6EB4_A7AB4[9];
// s32 D_800A6EB4_A7AB4[9] = {
//     1000000000, 100000000, 10000000, 1000000, 100000, 10000, 1000, 100, 10,
// };

extern Gfx D_800A6E30_A7A30[7];
extern Gfx D_800A6E68_A7A68[2]; // Draw modes for single texture fonts
extern Gfx D_800A6E78_A7A78[2]; // Draw modes for FONT_FORMAT_RGBA16_I4
extern Gfx D_800A6E88_A7A88[2]; // Draw modes for FONT_FORMAT_I4_ALT
extern Gfx D_A6E98[]; // Physical address of a display list
extern s8 D_800A6EE0_A7AE0[]; // Window edge rectangles, five bytes each
extern u8 *cache;
extern FontCacheLine *cacheLine;
extern u8 *dxTable[];
extern u8 squash;
extern DialogueTextElement String[]; //Sizeof(32)?
//dDialogueBoxBegin?
extern char D_800A6F04_A7B04[100];
extern FontHeader *Font;


#define WINDOW_COUNT 8
#define POS_CENTRED -0x8000
#define DIALOGUE_NUM_NULL 0xFF

void fontSetWindow0(s32 width, s32 height);
void fontSetButtonMode(s32 mode);
void fontSetWindowNoise(u8 arg0, u8 arg1, u8 arg2);
void fontUseFont(s32 font);
void fontColour(s32 red, s32 green, s32 blue, s32 alpha, s32 opacity);
void fontBackground(s32 red, s32 green, s32 blue, s32 alpha);
void fontPrintXY(Gfx **displayList, s32 xpos, s32 ypos, char *text, AlignmentFlags alignmentFlags);
void fontPrintWindowXY(Gfx **displayList, s32 windowId, s32 xpos, s32 ypos, char *text, AlignmentFlags alignmentFlags);
s32 fontStringWidth(char *text, s32 font, s32 convertString);
void fontWindowSize(s32 windowId, s32 x1, s32 y1, s32 x2, s32 y2);
void fontWindowUseFont(s32 windowId, s32 font);
void fontWindowColour(s32 windowId, s32 red, s32 green, s32 blue, s32 alpha);
void fontWindowColour(s32 windowId, s32 red, s32 green, s32 blue, s32 alpha);
void fontWindowFontColour(s32 windowId, s32 red, s32 green, s32 blue, s32 alpha, s32 opacity);
void fontWindowFontBackground(s32 windowId, s32 red, s32 green, s32 blue, s32 alpha);
void *fontWindowAddStringXY(s32 windowId, s32 posX, s32 posY, char *text, s32 number, s32 flags);
void fontWindowFlushStrings(s32 windowId);
void fontWindowEnable(s32 windowId);
void fontWindowDisable(s32 windowId);
void fontStringAddNumber(char **outString, s32 number);
void fontWindowsDraw(Gfx **dList, Mtx **mat, Vertex **verts);
void fontDrawFilledRect(Gfx **dList, s32 ulx, s32 uly, s32 lrx, s32 lry);
void fontWindowDraw(Gfx **dList, Mtx **mat, Vertex **verts, s32 dialogueBoxID);
void fontStringInsertNumber(char *input, char *output, s32 number);
void fontCreateDisplayList(FontHeader *font);
void fontConvertString(char *inString, char *outString);
char *fontGetLine(s32 font, char *text, s32 maxWidth, char **outString);
u8 fontYSpacing(s32 font);

void fontWindowDrawString(Gfx **dList, DialogueBoxBackground *box, char *text, AlignmentFlags alignmentFlags);
FontCacheLine *fontGetCachedGlyph(u8 character);

#endif
