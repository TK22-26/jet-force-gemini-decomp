// RunLink resolves these imports on load. Keep the original header prototypes.
#define viGetCurrentSize rl_viGetCurrentSize
#define mmAlloc rl_mmAlloc
#define piRomLoad rl_piRomLoad
#define piRomLoadSection rl_piRomLoadSection

#include "common.h"
#include "gameVi.h"
#include "memory.h"
#include "pi.h"

#define ASSET_FONT_HEADERS 0x3A
#define ASSET_FONT_GLYPHS 0x3B

#define WINDOW_COUNT 8
#define STRING_COUNT 32
#define FONT_COUNT 4
#define FONT_GLYPH_COUNT 256
#define FONT_CACHE_LINE_COUNT 256
#define FONT_CACHE_LINE_SIZE 0x80
#define FONT_BUFFER_SIZE 0x200
#define FONT_NONE 0xFF

typedef struct FontHeader {
    /* 0x00 */ u8 width;
    /* 0x01 */ u8 height;
    /* 0x02 */ u8 pad02[2];
    /* 0x04 */ s32 glyphOffset;
    /* 0x08 */ s16 glyphSize;
    /* 0x0A */ u16 format;
    /* 0x0C */ Gfx *dList; // Set by fontCreateDisplayList
} FontHeader; /* size = 0x10 */

typedef struct FontCacheLine {
    /* 0x00 */ u8 font;
    /* 0x01 */ u8 character;
    /* 0x02 */ s16 offset;
    /* 0x04 */ u8 timer;
    /* 0x05 */ u8 continued;
    /* 0x06 */ u8 pad06[10];
} FontCacheLine; /* size = 0x10 */

typedef struct FontGlyphHeader {
    /* 0x00 */ u8 pad00[8];
    /* 0x08 */ u8 width;
} FontGlyphHeader;

extern DialogueBoxBackground rl_Window[WINDOW_COUNT];
extern DialogueTextElement rl_String[STRING_COUNT];
extern u8 *rl_cache;
extern FontCacheLine *rl_cacheLine;
extern FontHeader *rl_Font;
extern char *rl_combineBuffer;
extern char *rl_convertBuffer;
extern char *rl_printBuffer;
extern u8 *rl_dxTable[FONT_COUNT];
extern u8 rl_fontInUse;
extern u8 rl_squash;
extern u8 rl_buttonMode;

extern void rl_fontCreateDisplayList(FontHeader *font);

void fontInit(void) {
    s32 i;
    s32 j;
    s32 width;
    s32 height;
    FontHeader *font;
    FontGlyphHeader *glyph;

    viGetCurrentSize(&width, &height);
    for (i = 0; i < WINDOW_COUNT; i++) {
        rl_Window[i].xpos = 0;
        rl_Window[i].ypos = 0;
        rl_Window[i].x1 = 0;
        rl_Window[i].y1 = 0;
        rl_Window[i].x2 = width - 1;
        rl_Window[i].y2 = height - 1;
        rl_Window[i].width = width;
        rl_Window[i].height = height;
        rl_Window[i].backgroundColourR = 0;
        rl_Window[i].backgroundColourG = 0;
        rl_Window[i].backgroundColourB = 0;
        rl_Window[i].backgroundColourA = 0;
        rl_Window[i].textColourR = 255;
        rl_Window[i].textColourG = 255;
        rl_Window[i].textColourB = 255;
        rl_Window[i].textColourA = 0;
        rl_Window[i].textBGColourR = 255;
        rl_Window[i].textBGColourG = 255;
        rl_Window[i].textBGColourB = 255;
        rl_Window[i].textBGColourA = 0;
        rl_Window[i].opacity = 255;
        rl_Window[i].font = 0;
        rl_Window[i].flags = 0;
        rl_Window[i].textOffsetX = 0;
        rl_Window[i].textOffsetY = 0;
        rl_Window[i].textBox = NULL;
    }
    for (i = 0; i < STRING_COUNT; i++) {
        rl_String[i].number = 255;
        rl_String[i].text = NULL;
        rl_String[i].textColourR = 255;
        rl_String[i].textColourG = 255;
        rl_String[i].textColourB = 255;
        rl_String[i].textColourA = 0;
        rl_String[i].textBGColourR = 255;
        rl_String[i].textBGColourG = 255;
        rl_String[i].textBGColourB = 255;
        rl_String[i].textBGColourA = 0;
        rl_String[i].nextBox = NULL;
    }
    rl_cache = (u8 *) mmAlloc(FONT_CACHE_LINE_COUNT * FONT_CACHE_LINE_SIZE + 0x10, COLOUR_TAG_RED);
    rl_cacheLine = (FontCacheLine *) mmAlloc(FONT_CACHE_LINE_COUNT * sizeof(FontCacheLine), COLOUR_TAG_RED);
    rl_cache += 0x10;
    for (i = 0, j = 0; i < FONT_CACHE_LINE_COUNT; i++, j += FONT_CACHE_LINE_SIZE) {
        rl_cacheLine[i].font = FONT_NONE;
        rl_cacheLine[i].timer = 0;
        rl_cacheLine[i].offset = j;
        rl_cacheLine[i].continued = 0;
    }
    rl_Font = (FontHeader *) piRomLoad(ASSET_FONT_HEADERS);
    rl_combineBuffer = (char *) mmAlloc(FONT_BUFFER_SIZE, COLOUR_TAG_RED);
    rl_convertBuffer = (char *) mmAlloc(FONT_BUFFER_SIZE, COLOUR_TAG_RED);
    rl_printBuffer = (char *) mmAlloc(FONT_BUFFER_SIZE, COLOUR_TAG_RED);
    font = rl_Font;
    glyph = (FontGlyphHeader *) rl_combineBuffer;
    for (i = 0; i < FONT_COUNT; i++) {
        rl_dxTable[i] = (u8 *) mmAlloc(FONT_GLYPH_COUNT * sizeof(s32), COLOUR_TAG_RED);
        for (j = 0; j < FONT_GLYPH_COUNT; j++) {
            piRomLoadSection(ASSET_FONT_GLYPHS, glyph, font->glyphOffset + j * font->glyphSize, 0x20);
            rl_dxTable[i][j] = glyph->width;
        }
        rl_fontCreateDisplayList(font);
        font++;
    }
    rl_fontInUse = 0;
    rl_squash = 0;
    rl_buttonMode = 0;
}
