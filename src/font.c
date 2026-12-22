#include "font.h"
#include "common.h"
#include "camera.h"
#include "enums.h"
#include "gameVi.h"
#include "memory.h"
#include "pi.h"
#include "textures.h"

#define ASSET_FONT_GLYPHS 0x3B

void fontSetWindow0(s32 width, s32 height) {
    Window->x2 = width - 1;
    Window->y2 = height - 1;
    Window->width = width;
    Window->height = height;
}

void fontSetButtonMode(s32 mode) {
    buttonMode = mode;
}

void fontSetWindowNoise(u8 arg0, u8 arg1, u8 arg2) {
    D_800A6EA8_A7AA8 = arg0;
    D_800A6EAC_A7AAC = arg1;
    D_800A6EB0_A7AB0 = arg2;
}

void fontUseFont(s32 font) {
#ifdef VERSION_jpn
    fontInUse = 1;
    Window->font = 1;
#else
    fontInUse = font;
    Window->font = font;
#endif
}

void fontColour(s32 red, s32 green, s32 blue, s32 alpha, s32 opacity) {
    Window->textColourR = red;
    Window->textColourG = green;
    Window->textColourB = blue;
    Window->textColourA = alpha;
    Window->opacity = opacity;
}

void fontBackground(s32 red, s32 green, s32 blue, s32 alpha) {
    Window->textBGColourR = red;
    Window->textBGColourG = green;
    Window->textBGColourB = blue;
    Window->textBGColourA = alpha;
}

void fontPrintXY(Gfx **displayList, s32 xpos, s32 ypos, char *text, AlignmentFlags alignmentFlags) {
    fontPrintWindowXY(displayList, 0, xpos, ypos, text, alignmentFlags);
}

/**
 * Text draw function that draws text in the current window while overriding position.
 */
void fontPrintWindowXY(Gfx **displayList, s32 windowId, s32 xpos, s32 ypos, char *text, AlignmentFlags alignmentFlags) {
    if (windowId >= 0 && windowId < WINDOW_COUNT) {
        DialogueBoxBackground *temp = &Window[windowId];
        temp->xpos = (xpos == POS_CENTRED) ? temp->width >> 1 : xpos;
        temp->ypos = (ypos == POS_CENTRED) ? temp->height >> 1 : ypos;
        fontWindowDrawString(displayList, temp, text, alignmentFlags);
    }
}

// render_text_string
/**
 * Loops through a string, then draws each character onscreen.
 * Will also draw a fillrect if text backgrounds are enabled.
 */
void fontWindowDrawString(Gfx **dList, DialogueBoxBackground *box, char *text, AlignmentFlags alignmentFlags) {
    s32 savedFont;
    s32 xpos;
    s32 ypos;
    s32 ulx;
    s32 uly;
    s32 lrx;
    s32 lry;
    s32 charWidth;
    s32 s;
    s32 t;
    s32 width;
    s32 recoloured;
    s32 pad;
    FontHeader *font;
    FontCacheLine *line;
    Gfx *fontGfx;
    Gfx *gfx;
    u8 curChar;
#ifdef VERSION_jpn
    u8 leadChar;
#endif

    if (text == NULL) {
        return;
    }

    gfx = *dList;
    fontConvertString(text, printBuffer);
    text = printBuffer;
    savedFont = fontInUse;
    fontInUse = box->font;
    font = &Font[fontInUse];
    gSPDisplayList((*dList)++, D_800A6E30_A7A30);
    if (box != Window) {
        ulx = box->x1;
        uly = box->y1;
        lrx = box->x2;
        lry = box->y2;
        if (Window->x2 < ulx || Window->y2 < uly || lrx < 0 || lry < 0) {
            return;
        }
        if (ulx < 0) {
            ulx = 0;
        }
        if (uly < 0) {
            uly = 0;
        }
        if (Window->x2 < lrx) {
            lrx = Window->x2;
        }
        if (Window->y2 < lry) {
            lry = Window->y2;
        }
        gDPSetScissor(gfx++, 0, ulx, uly, lrx, lry);
    }
    xpos = box->xpos;
    ypos = box->ypos;
    width = -1;
    if (alignmentFlags & (HORZ_ALIGN_RIGHT | HORZ_ALIGN_CENTER)) {
        width = fontStringWidth(text, box->font, FALSE);
        if (alignmentFlags & HORZ_ALIGN_RIGHT) {
            xpos = (xpos - width) + 1;
        } else {
            xpos -= width >> 1;
        }
    }
    if (alignmentFlags & VERT_ALIGN_BOTTOM) {
        ypos = (ypos - font->height) + 1;
    }
    if (alignmentFlags & VERT_ALIGN_MIDDLE) {
        ypos -= font->height >> 1;
    }
    if (box->textBGColourA != 0) {
        gDPSetEnvColor(gfx++, box->textBGColourR, box->textBGColourG, box->textBGColourB, box->textBGColourA);
        if (width == -1) {
            width = fontStringWidth(text, box->font, FALSE);
        }
        lrx = xpos + width;
        lry = font->height + ypos;
        gDPSetPrimColor(gfx++, 0, 0, D_800A6EA8_A7AA8, D_800A6EAC_A7AAC, D_800A6EB0_A7AB0, 0);
        gDkrDmaDisplayList(gfx++, D_A6E98, 2);
        gDPFillRectangle(gfx++, box->x1 + xpos, ypos + box->y1, box->x1 + lrx, lry + box->y1);
        gDPPipeSync(gfx++);
    }
    gDPSetPrimColor(gfx++, 0, 0, 255, 255, 255, box->opacity);
    gDPSetEnvColor(gfx++, box->textColourR, box->textColourG, box->textColourB, box->textColourA);
    recoloured = FALSE;
    while (*text != '\0' && ypos <= box->y2) {
        curChar = *text++;
#ifdef VERSION_jpn
        charWidth = 0;
#endif
        if (curChar & 0x80) {
#ifdef VERSION_jpn
            // The first byte selects the font. Font 3 includes coloured button glyphs.
            fontInUse = curChar & 0x7F;
            font = &Font[fontInUse];
            leadChar = curChar;
            curChar = *text++;
            if (fontInUse == 0 && (curChar == 0 || curChar == 15)) {
                charWidth = dxTable[fontInUse][curChar];
#else
            curChar = *text++;
            if (curChar == 0 || curChar == 15) {
                charWidth = font->charWidth;
#endif
            } else {
#ifdef VERSION_jpn
                {
                    if (leadChar == 0x83 && curChar == 180) {
#else
                if (buttonMode) {
                    if (curChar == 2) {
#endif
                        gDPPipeSync(gfx++);
                        gDPSetEnvColor(gfx++, 0, 0, 255, 255);
                        recoloured = TRUE;
#ifdef VERSION_jpn
                    } else if (leadChar == 0x83 && curChar == 181) {
#else
                    } else if (curChar == 14) {
#endif
                        gDPPipeSync(gfx++);
                        gDPSetEnvColor(gfx++, 0, 255, 0, 255);
                        recoloured = TRUE;
#ifdef VERSION_jpn
                    } else if (leadChar == 0x83 && (curChar == 183 || curChar == 184)) {
#else
                    } else if (curChar >= 65 && curChar < 69) {
#endif
                        gDPPipeSync(gfx++);
                        gDPSetEnvColor(gfx++, 255, 255, 0, 255);
                        recoloured = TRUE;
                    } else if (recoloured) {
                        gDPPipeSync(gfx++);
                        gDPSetEnvColor(gfx++, box->textColourR, box->textColourG, box->textColourB, box->textColourA);
                        recoloured = FALSE;
                    }
                }
                ulx = box->x1 + xpos;
                uly = box->y1 + ypos;
#ifdef VERSION_jpn
                lry = font->height + uly;
                if (lry > 0 && uly < box->y2) {
#else
                lrx = font->width + ulx;
                lry = font->height + uly;
                charWidth = dxTable[fontInUse][curChar];
                if (lrx > 0 && lry > 0 && ulx < box->x2 && uly < box->y2) {
#endif
                    line = fontGetCachedGlyph(curChar);
                    if (line != NULL) {
                        ulx = ulx << 2;
                        uly = (line->uly + uly) << 2;
                        charWidth = line->advance;
                        lrx = ((line->lrx - line->ulx) << 2) + ulx;
                        lry = ((line->lry - line->uly) << 2) + uly;
                        if (lrx > 0 && lry > 0) {
                            s = line->ulx << 5;
                            t = line->uly << 5;
                            if (ulx < 0) {
                                s -= ulx << 3;
                                ulx = 0;
                            }
                            if (uly < 0) {
                                t -= uly << 3;
                                uly = 0;
                            }
                            // Point the texture load at the cached glyph, then run the rest of the font's list.
                            fontGfx = font->dList;
                            gfx->words.w0 = fontGfx->words.w0;
                            gfx->words.w1 = (u32) cache + line->texture;
                            gfx++;
                            fontGfx++;
                            if (font->format == FONT_FORMAT_RGBA16_I4) {
                                gDkrDmaDisplayList(gfx++, OS_K0_TO_PHYSICAL(fontGfx), 6);
                                fontGfx += 6;
                                gfx->words.w0 = fontGfx->words.w0;
                                gfx->words.w1 = (u32) cache + line->texture2;
                                gfx++;
                                fontGfx++;
                            }
                            gDkrDmaDisplayList(gfx++, OS_K0_TO_PHYSICAL(fontGfx), 8);
                            gSPTextureRectangle(gfx++, ulx, uly, lrx, lry, 0, s, t, 1 << 10, 1 << 10);
                        }
                    }
                }
            }
            if (squash && charWidth) {
                charWidth--;
            }
            xpos += charWidth;
        } else {
            switch (curChar) {
                case '\n': // Line Feed
                    xpos = box->textOffsetX;
                    ypos += font->lineHeight;
                    break;
                case '\t': // Tab
                    xpos += (font->charWidth * 4) - ((xpos - box->textOffsetX) % (font->charWidth * 4));
                    break;
                case '\v': // Vertical Tab
                    ypos += font->lineHeight;
                    break;
                case '\r': // Carriage Return
                    xpos = box->textOffsetX;
                    break;
                default:
                    xpos += font->charWidth;
                    break;
            }
        }
    }
    box->xpos = xpos - box->textOffsetX;
    box->ypos = ypos - box->textOffsetY;
    fontInUse = savedFont;
    *dList = gfx;
    texDPInit(dList);
    if (box != Window) {
        camSetScissor(dList);
    }
}

/**
 * Returns the width of a string in pixels, first converting it from ASCII if needed.
 */
s32 fontStringWidth(char *text, s32 font, s32 convertString) {
    s32 width;
    s32 curChar;
    s32 spaceWidth;
    u8 *charWidths;
    u8 leadChar;
    u8 charWidth;
    FontHeader *fontHeader;

    fontHeader = &Font[font];
    charWidths = dxTable[font];
    if (convertString) {
        fontConvertString(text, convertBuffer);
        text = convertBuffer;
    }
    width = 0;
    spaceWidth = fontHeader->charWidth;
    while (*text != '\0') {
        leadChar = *text++;
        charWidth = spaceWidth;
        if (leadChar & 0x80) {
            curChar = *text++;
#ifdef VERSION_jpn
            if (curChar != 0) {
#else
            if (curChar != 0 && curChar != 15) {
#endif
                charWidth = charWidths[curChar];
            }
        }
        width += charWidth;
    }
    return width;
}

/**
 * Sets the position and size of the current Window.
 */
void fontWindowSize(s32 windowId, s32 x1, s32 y1, s32 x2, s32 y2) {
    if (windowId > 0 && windowId < WINDOW_COUNT) {
        DialogueBoxBackground *temp = &Window[windowId];
        temp->xpos = 0;
        temp->ypos = 0;
        if (x1 < x2) {
            temp->x1 = (s16) x1;
            temp->x2 = (s16) x2;
        } else {
            temp->x2 = (s16) x1;
            temp->x1 = (s16) x2;
        }
        if (y1 < y2) {
            temp->y1 = (s16) y1;
            temp->y2 = (s16) y2;
        } else {
            temp->y2 = (s16) y1;
            temp->y1 = (s16) y2;
        }
        temp->width = (temp->x2 - temp->x1) + 1;
        temp->height = (temp->y2 - temp->y1) + 1;
    }
}

void fontWindowUseFont(s32 windowId, s32 font) {
    Window[windowId].font = font;
}

/**
 * Sets the background colour of the current dialogue box.
 */
void fontWindowColour(s32 windowId, s32 red, s32 green, s32 blue, s32 alpha) {
    if (windowId > 0 && windowId < WINDOW_COUNT) {
        DialogueBoxBackground *temp = &Window[windowId];
        temp->backgroundColourR = red;
        temp->backgroundColourG = green;
        temp->backgroundColourB = blue;
        temp->backgroundColourA = alpha;
    }
}

void fontWindowFontColour(s32 windowId, s32 red, s32 green, s32 blue, s32 alpha, s32 opacity) {
    if ((windowId > 0) && (windowId < WINDOW_COUNT)) {
        DialogueBoxBackground *temp;
        temp = &Window[windowId];
        temp->textColourR = red;
        temp->textColourG = green;
        temp->textColourB = blue;
        temp->textColourA = alpha;
        temp->opacity = opacity;
    }
}

void fontWindowFontBackground(s32 windowId, s32 red, s32 green, s32 blue, s32 alpha) {
    if ((windowId > 0) && (windowId < WINDOW_COUNT)) {
        DialogueBoxBackground *temp;
        temp = &Window[windowId];
        temp->textBGColourR = red;
        temp->textBGColourG = green;
        temp->textBGColourB = blue;
        temp->textBGColourA = alpha;
    }
}

void *fontWindowAddStringXY(s32 windowId, s32 posX, s32 posY, char *text, s32 number, s32 flags) {
    s32 i;
    s32 width;
    DialogueTextElement *ret;
    s32 pad;
    DialogueBox *textBox;
    DialogueBox **textBoxPtr;
    FontHeader *fontData;

    if (text == NULL) {
        return NULL;
    }

    for (i = 0, ret = NULL; i < 32 && ret == NULL; i++) {
        if (String[i].number == 255) {
            ret = &String[i];
        }
    }

    if (ret != NULL) {
        if (posX == POS_CENTRED) {
            posX = Window[windowId].width >> 1;
        }
        if (posY == POS_CENTRED) {
            posY = Window[windowId].height >> 1;
        }
        if (Window[windowId].font != FONT_UNK_FF) {
            fontData = &Font[Window[windowId].font];
            if (flags & (HORZ_ALIGN_CENTER | HORZ_ALIGN_RIGHT)) {
                fontStringInsertNumber(text, combineBuffer, number);
                width = fontStringWidth(combineBuffer, Window[windowId].font, 1);
                if (flags & HORZ_ALIGN_RIGHT) {
                    posX = (posX - width) + 1;
                } else {
                    posX = posX - (width >> 1);
                }
            }
            if (flags & VERT_ALIGN_BOTTOM) {
                posY = (posY - fontData->height) + 1;
            }
            if (flags & VERT_ALIGN_MIDDLE) {
                posY -= fontData->height >> 1;
            }
        }
        if (Window[windowId].textBox == NULL) {
            Window[windowId].textBox = (DialogueBox *) ret;
            ret->nextBox = NULL;
        } else {
            textBoxPtr = &Window[windowId].textBox;
            textBox = *textBoxPtr;
            while (textBox != NULL && number < textBox->textNum) {
                textBoxPtr = &textBox->nextBox;
                textBox = textBox->nextBox;
            }
            *textBoxPtr = (DialogueBox *) ret;
            ret->nextBox = textBox;
        }
        ret->number = number;
        ret->text = text;
        ret->posX = posX;
        ret->posY = posY;
        ret->offsetX = 0;
        ret->offsetY = 0;
        ret->textColourR = Window[windowId].textColourR;
        ret->textColourG = Window[windowId].textColourG;
        ret->textColourB = Window[windowId].textColourB;
        ret->textColourA = Window[windowId].textColourA;
        ret->textBGColourR = Window[windowId].textBGColourR;
        ret->textBGColourG = Window[windowId].textBGColourG;
        ret->textBGColourB = Window[windowId].textBGColourB;
        ret->textBGColourA = Window[windowId].textBGColourA;
        ret->opacity = Window[windowId].opacity;
        ret->font = Window[windowId].font;
        ret->flags = Window[windowId].flags;
    }

    return ret;
}

void fontWindowFlushStrings(s32 windowId) {
    DialogueBoxBackground *dialogueBox;
    DialogueBox *dialogueTextBox, *dialogueTextBoxTemp;

    dialogueBox = &Window[windowId];
    dialogueTextBox = dialogueBox->textBox;
    if (dialogueTextBox != NULL) {
        dialogueTextBoxTemp = dialogueTextBox; // This seems redundant.
        while (dialogueTextBoxTemp != NULL) {
            dialogueTextBoxTemp->textNum = DIALOGUE_NUM_NULL;
            dialogueTextBoxTemp = dialogueTextBoxTemp->nextBox;
        }
        dialogueBox->textBox = NULL;
    }
}

void fontWindowEnable(s32 windowId) {
    Window[windowId].flags |= WINDOW_OPEN;
}

void fontWindowDisable(s32 windowId) {
    Window[windowId].flags &= WINDOW_CLOSED;
}

/**
 * Convert an integer to a string.
 */
void fontStringAddNumber(char **outString, s32 number) {
    u8 digit;
    s32 i;
    s32 hasDigit; // boolean
    s32 div;
    s32 *pow;
    char *ret = *outString;

    // Check for a negative number
    if (number < 0) {
        *ret = '-';
        ret++;
        number = -number;
    }

    // Loop through digit places.
    hasDigit = FALSE;
    for (i = 0; D_800A6EB4_A7AB4[i] != 0; i++) {
        digit = '0';
        pow = &D_800A6EB4_A7AB4[i];
        if (number >= *pow) {
            div = number / *pow;
            number -= div * *pow;
            digit += div;
            hasDigit = TRUE;
        }
        if (hasDigit) {
            *ret = digit;
            ret++;
        }
    }

    // One's digit place
    *ret++ = '0' + number;
    *outString = ret;
}

/**
 * Draws every open window except the first, which covers the whole screen.
 */
void fontWindowsDraw(Gfx **dList, Mtx **mat, Vertex **verts) {
    s32 i;

    for (i = 1; i < WINDOW_COUNT; i++) {
        if (Window[i].flags & WINDOW_OPEN) {
            fontWindowDraw(dList, NULL, NULL, i);
        }
    }
}

// render_fill_rectangle
void fontDrawFilledRect(Gfx **dList, s32 ulx, s32 uly, s32 lrx, s32 lry) {
    u32 width;
    u32 height;

    viGetCurrentSize((s32 *) &width, (s32 *) &height);
    // The unsigned tests skip a rectangle with a negative origin before the lower clamps.
    if (lrx >= 0 && (u32) ulx < width && lry >= 0 && (u32) uly < height) {
        if (ulx < 0) {
            ulx = 0;
        }
        if (uly < 0) {
            uly = 0;
        }
        gDPFillRectangle((*dList)++, ulx, uly, lrx, lry);
    }
}

/**
 * Draws a window's background and border, then each of its strings.
 */
void fontWindowDraw(Gfx **dList, Mtx **mat, Vertex **verts, s32 dialogueBoxID) {
    DialogueBoxBackground *window;
    DialogueBox *textBox;
    s32 i;
    s32 ulx;
    s32 uly;
    s32 lrx;
    s32 lry;

    window = &Window[dialogueBoxID];
    if (window->backgroundColourA != 0) {
        gSPDisplayList((*dList)++, D_800A6E30_A7A30);
        gDPSetPrimColor((*dList)++, 0, 0, D_800A6EA8_A7AA8, D_800A6EAC_A7AAC, D_800A6EB0_A7AB0, 0);
        gDkrDmaDisplayList((*dList)++, D_A6E98, 2);
        gDPSetEnvColor((*dList)++, 0, 0, 0, 0);
        if (window->x2 - window->x1 < 10 || window->y2 - window->y1 < 10) {
            fontDrawFilledRect(dList, window->x1 - 2, window->y1 - 2, window->x2 + 2, window->y2 + 2);
        } else {
            fontDrawFilledRect(dList, window->x1 - 2, window->y1 + 2, window->x1 + 2, window->y2 - 2);
            fontDrawFilledRect(dList, window->x1 - 2, window->y1 - 2, window->x2 + 2, window->y1 + 2);
            fontDrawFilledRect(dList, window->x2 - 2, window->y1 + 2, window->x2 + 2, window->y2 - 2);
            fontDrawFilledRect(dList, window->x1 - 2, window->y2 - 2, window->x2 + 2, window->y2 + 2);
        }
        gDPPipeSync((*dList)++);
        gDPSetEnvColor((*dList)++, window->backgroundColourR, window->backgroundColourG, window->backgroundColourB,
                       window->backgroundColourA);
        for (i = 0; D_800A6EE0_A7AE0[i] >= 0; i += 5) {
            ulx = D_800A6EE0_A7AE0[i] + window->x1;
            if (D_800A6EE0_A7AE0[i + 1]) {
                uly = D_800A6EE0_A7AE0[i + 2] + window->y2;
            } else {
                uly = D_800A6EE0_A7AE0[i + 2] + window->y1;
            }
            lrx = window->x2 - D_800A6EE0_A7AE0[i];
            if (D_800A6EE0_A7AE0[i + 3]) {
                lry = D_800A6EE0_A7AE0[i + 4] + window->y2;
            } else {
                lry = D_800A6EE0_A7AE0[i + 4] + window->y1;
            }
            fontDrawFilledRect(dList, ulx, uly, lrx, lry);
        }
        gDPPipeSync((*dList)++);
    }
    for (textBox = window->textBox; textBox != NULL; textBox = textBox->nextBox) {
        window->xpos = textBox->x1 + textBox->x2;
        window->ypos = textBox->y1 + textBox->y2;
        window->textColourR = textBox->textColourR;
        window->textColourG = textBox->textColourG;
        window->textColourB = textBox->textColourB;
        window->textColourA = textBox->textColourA;
        window->textBGColourR = textBox->textBGColourR;
        window->textBGColourG = textBox->textBGColourG;
        window->textBGColourB = textBox->textBGColourB;
        window->textBGColourA = textBox->textBGColourA;
        window->opacity = textBox->opacity;
        window->font = textBox->font;
        fontStringInsertNumber(textBox->text, combineBuffer, textBox->textNum);
        fontWindowDrawString(dList, window, combineBuffer, ALIGN_TOP_LEFT);
    }
}

void fontStringAddNumber(char **outString, s32 number);
// parse_string_with_number
void fontStringInsertNumber(char *input, char *output, s32 number) {
    char currentChar;

    do {
        currentChar = *input++;
        if (currentChar & 0x80) {
            char nextChar = *input++;
            if (nextChar == 0xE) {
                fontStringAddNumber(&output, number);
            } else {
                *output++ = currentChar;
                *output++ = nextChar;
            }
        } else if (currentChar == '~') { // ~ is equivalent to a %d.
            fontStringAddNumber(&output, number);
        } else {
            *output++ = currentChar;
        }
    } while (currentChar);
}

/**
 * Finds a character of the current font in the glyph cache, loading it from ROM if it isn't there.
 * Returns NULL if the cache has no room for it.
 */
FontCacheLine *fontGetCachedGlyph(u8 character) {
    s32 fontId;
    s32 i;
    s32 count;
    s32 lines;
    s32 offset;
    FontHeader *font;
    FontCacheLine *line;
    s32 pad;
    s32 saved[4];
    FontGlyphHeader *glyph;
    s32 pad2[3];
    FontCacheLine *found;
    s32 pad3[2];

    fontId = fontInUse;
    font = &Font[fontId];
    found = NULL;
    for (line = cacheLine, i = 0; i < FONT_CACHE_LINE_COUNT && found == NULL; i++, line++) {
        if (fontId == line->font && line->character == character) {
            found = line;
        }
    }
    if (found != NULL) {
        line = found;
        do {
            i = line->continued;
            line->timer = 2;
            line++;
        } while (i != 0);
        return found;
    }

    // Find enough consecutive free lines. The glyph's header overlaps the end of the line before.
    lines = (font->glyphSize - sizeof(FontGlyphHeader) + FONT_CACHE_LINE_SIZE - 1) / FONT_CACHE_LINE_SIZE;
    for (line = cacheLine, i = 0, count = 0; i < FONT_CACHE_LINE_COUNT && count != lines; i++, line++) {
        if (line->timer == 0) {
            if (count == 0) {
                found = line;
            }
            count++;
        } else {
            count = 0;
        }
    }
    if (count == lines) {
        line = found;
        for (i = lines - 1; i >= 0; i--) {
            lines = line->continued;
            line->continued = i;
            line->font = fontId;
            line->character = character;
            line->timer = 2;
            line++;
        }
        // Free the rest of the glyph that was overwritten.
        while (lines != 0) {
            lines = line->continued;
            line->font = FONT_NONE;
            line->continued = 0;
            line++;
        }
        glyph = (FontGlyphHeader *) ((u32) cache + found->offset - sizeof(FontGlyphHeader));
        offset = font->glyphOffset + character * font->glyphSize;
        for (i = 0; (u32) i < sizeof(saved) / sizeof(saved[0]); i++) {
            saved[i] = ((s32 *) glyph)[i];
        }
        piRomLoadSection(ASSET_FONT_GLYPHS, glyph, offset, font->glyphSize);
        found->texture = found->offset + glyph->texture - sizeof(FontGlyphHeader);
        found->texture2 = found->offset + glyph->texture2 - sizeof(FontGlyphHeader);
        found->ulx = glyph->ulx;
        found->uly = glyph->uly;
        found->lrx = glyph->lrx;
        found->lry = glyph->lry;
        found->advance = glyph->advance;
        for (i = 0; i < 4; i++) {
            ((s32 *) glyph)[i] = saved[i];
        }
    } else {
        found = NULL;
    }
    return found;
}

/**
 * Builds the display list that loads one of a font's glyphs. The texture addresses are placeholders. They are replaced
 * with the address of the cached glyph when it is drawn.
 */
void fontCreateDisplayList(FontHeader *font) {
    Gfx *dList;
    Gfx *drawModes;

    font->dList = (Gfx *) mmAlloc(16 * sizeof(Gfx), COLOUR_TAG_RED);
    dList = font->dList;
    if (dList != NULL) {
        drawModes = D_800A6E68_A7A68;
        switch (font->format) {
            case FONT_FORMAT_RGBA16_I4:
                gDPLoadTextureBlockS(dList++, cache, G_IM_FMT_RGBA, G_IM_SIZ_16b, font->width, font->height, 0, 0, 0, 8,
                                     8, 0, 0);
                gDPLoadMultiBlock_4bS(dList++, cache, 0x100, 1, G_IM_FMT_I, font->width, font->height, 0, 0, 0, 8, 8, 0,
                                      0);
                drawModes = D_800A6E78_A7A78;
                break;
            case FONT_FORMAT_RGBA32:
                gDPLoadTextureBlockS(dList++, cache, G_IM_FMT_RGBA, G_IM_SIZ_32b, font->width, font->height, 0, 0, 0, 8,
                                     8, 0, 0);
                break;
            case FONT_FORMAT_RGBA16:
                gDPLoadTextureBlockS(dList++, cache, G_IM_FMT_RGBA, G_IM_SIZ_16b, font->width, font->height, 0, 0, 0, 8,
                                     8, 0, 0);
                break;
            case FONT_FORMAT_IA8:
                gDPLoadTextureBlockS(dList++, cache, G_IM_FMT_IA, G_IM_SIZ_8b, font->width, font->height, 0, 0, 0, 8, 8,
                                     0, 0);
                break;
            case FONT_FORMAT_IA4:
                gDPLoadTextureBlock_4bS(dList++, cache, G_IM_FMT_IA, font->width, font->height, 0, 0, 0, 8, 8, 0, 0);
                break;
            case FONT_FORMAT_I4:
                gDPLoadTextureBlock_4bS(dList++, cache, G_IM_FMT_I, font->width, font->height, 0, 0, 0, 8, 8, 0, 0);
                break;
            case FONT_FORMAT_I8:
                gDPLoadTextureBlockS(dList++, cache, G_IM_FMT_I, G_IM_SIZ_8b, font->width, font->height, 0, 0, 0, 8, 8,
                                     0, 0);
                break;
            case FONT_FORMAT_I4_ALT:
                gDPLoadTextureBlock_4bS(dList++, cache, G_IM_FMT_I, font->width, font->height, 0, 0, 0, 8, 8, 0, 0);
                drawModes = D_800A6E88_A7A88;
                break;
        }
        dList->words.w0 = drawModes[0].words.w0;
        dList->words.w1 = drawModes[0].words.w1;
        dList++;
        dList->words.w0 = drawModes[1].words.w0;
        dList->words.w1 = drawModes[1].words.w1;
    }
}

#ifdef VERSION_jpn
// Called once per frame from main to release cached glyphs for reuse.
void fontTickGlyphCache(void) {
    s32 i;
    FontCacheLine *line;

    for (i = 0, line = cacheLine; i < FONT_CACHE_LINE_COUNT; i++, line++) {
        if (line->timer != 0) {
            line->timer--;
        }
    }
}
#endif

// char D_800A6F04_A7B04[] = {
//     0x0F, 0x34, 0x0A, 0x36, 0x02, 0x06, 0x0D, 0x37, 0x03, 0x04, 0x38, 0x39, 0x3A, 0x3B, 0x3C, 0x3D,
//     0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x3E, 0x05, 0x0B, 0x3F, 0x0C, 0x40,
//     0x41, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F, 0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28,
//     0x29, 0x2A, 0x2B, 0x2C, 0x2D, 0x2E, 0x2F, 0x30, 0x31, 0x32, 0x33, 0x07, 0x0F, 0x08, 0x0F, 0x0F,
//     0x09, 0x95, 0x96, 0x97, 0x98, 0x99, 0x9A, 0x9B, 0x9C, 0x9D, 0x9E, 0x9F, 0xA0, 0xA1, 0xA2, 0xA3,
//     0xA4, 0xA5, 0xA6, 0xA7, 0xA8, 0xA9, 0xAA, 0xAB, 0xAC, 0xAD, 0xAE, 0x03, 0x0F, 0x04, 0x0E, 0x0F,
// };
void fontConvertString(char *inString, char *outString) {
    char currentChar;
    char *conversionTable = D_800A6F04_A7B04;

    do {
        currentChar = *inString++;
        if (currentChar & 0x80) {
            *outString++ = currentChar;
            *outString++ = *inString++;
        } else if (currentChar < 32) {
            *outString++ = currentChar;
        } else {
            *outString++ = 0x80;
            *outString++ = conversionTable[currentChar - 32];
        }
    } while (currentChar);
}

#ifndef VERSION_jpn
/**
 * Finds the next line of a converted string that fits within maxWidth.
 * Sets outString to the start of the line and returns its end, or NULL if there is no more text.
 */
char *fontGetLine(s32 font, char *text, s32 maxWidth, char **outString) {
    s32 lineWidth;
    s32 wordWidth;
    s32 firstWord;
    s32 lineFull;
    s32 endOfText;
    s32 wordFound;
    char *wordStart;
    u8 curChar;
    u8 leadChar;

    lineWidth = 0;
    firstWord = TRUE;
    lineFull = FALSE;
    endOfText = FALSE;
    do {
        wordFound = FALSE;
        wordWidth = 0;
        wordStart = text;
        // Skip the spaces before the word.
        do {
            curChar = *text;
            leadChar = curChar;
            if (curChar == 0x80 && text[1] == 15) {
                text += 2;
                if (!firstWord) {
                    wordWidth += Font[font].charWidth;
                }
            } else if ((curChar = *text) == 0) {
                endOfText = TRUE;
            } else if (leadChar != 0x80) {
                text++;
            } else {
                wordFound = TRUE;
            }
        } while (!wordFound && !endOfText);
        if (firstWord) {
            firstWord = FALSE;
            if (endOfText) {
                return NULL;
            }
            *outString = text;
        }
        while (*text == 0x80 && text[1] != 15) {
            wordWidth += dxTable[font][(u8) text[1]];
            text += 2;
        }
        lineWidth += wordWidth;
        if (maxWidth < lineWidth) {
            lineFull = TRUE;
            lineWidth -= wordWidth;
            text = wordStart;
        }
        if (*text == 0) {
            endOfText = TRUE;
        }
    } while (!lineFull && !endOfText);
    if (text == *outString) {
        return NULL;
    }
    return text;
}
#endif

u8 fontYSpacing(s32 font) {
    return Font[font].lineHeight;
}
