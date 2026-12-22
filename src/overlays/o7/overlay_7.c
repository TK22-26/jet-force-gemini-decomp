// RunLink resolves these imports on load. Keep the original header prototypes.
#define mmFree rl_mmFree
#define mmAlloc rl_mmAlloc
#define piRomLoad rl_piRomLoad
#define piRomLoadSection rl_piRomLoadSection
#ifndef VERSION_jpn
#define frontGetLanguage rl_frontGetLanguage
#endif
#define frontGetMode rl_frontGetMode
#define frontDrawRectangles rl_frontDrawRectangles
#define mainGetGameFlag rl_mainGetGameFlag
#define mainSetGameFlag rl_mainSetGameFlag
#define mainGetGameCharacter rl_mainGetGameCharacter
#define mainGetNextCharacter rl_mainGetNextCharacter
#define mainChangeLevel rl_mainChangeLevel
#define mainPlayerHas rl_mainPlayerHas
#define mainAnyoneHas rl_mainAnyoneHas
#define mainPlayerCollected rl_mainPlayerCollected
#define mainPlayerDropped rl_mainPlayerDropped
#define objGetPlayerNo rl_objGetPlayerNo
#define objSetupObject rl_objSetupObject
#define runlinkIsModuleLoaded rl_runlinkIsModuleLoaded
#define mrHintsTalk rl_mrHintsTalk
#define joyGetPressed rl_joyGetPressed
#define joyGetStickX rl_joyGetStickX
#define joyGetStickY rl_joyGetStickY
#define fontSetButtonMode rl_fontSetButtonMode
#define fontBackground rl_fontBackground
#define fontColour rl_fontColour
#define fontPrintXY rl_fontPrintXY
#define fontUseFont rl_fontUseFont
#ifndef VERSION_jpn
#define fontGetLine rl_fontGetLine
#endif
#ifdef VERSION_jpn
#define amSndPlay rl_amSndPlay
#endif
#define amTuneGetSeqNo rl_amTuneGetSeqNo
#define amTuneStop rl_amTuneStop
#define amTunePlay rl_amTunePlay
#define controlGetWeaponDef rl_controlGetWeaponDef
#define controlSetPlayerSetup rl_controlSetPlayerSetup

#include "common.h"
#include "audio.h"
#include "charControl.h"
#include "font.h"
#include "joy.h"
#include "main.h"
#include "memory.h"
#include "menu.h"
#include "objects.h"
#include "pi.h"
#include "runLink.h"

#define MODULE_MR_HINTS 32

#define HINT_COUNT 45
#define HINT_CACHE_COUNT 32
#define HINT_STACK_COUNT 16
#define HINT_BORDER_COUNT 24
#define HINT_SHIP_PART_COUNT 12

#ifdef VERSION_jpn
#define HINT_LEFT 94
#define HINT_TOP 20
#define HINT_WIDTH 212
#define HINT_HEIGHT 96
#else
#define HINT_LEFT 92
#define HINT_TOP 20
#define HINT_WIDTH 208
#define HINT_HEIGHT 88
#endif
#define HINT_TEXT_LEFT 96
#define HINT_TEXT_RIGHT 295
#ifdef VERSION_jpn
#define HINT_LINE_LENGTH 16 // Characters
#else
#define HINT_TEXT_WIDTH 200
#endif
#define HINT_TEXT_CENTRE 196
#ifdef VERSION_jpn
#define HINT_TEXT_BOTTOM 116
#else
#define HINT_TEXT_BOTTOM 108
#define HINT_INDENT 8
#endif
#define HINT_FADE_MAX 256

#define HINT_STICK_RANGE 30
#define HINT_STICK_DELAY 20
#define HINT_STICK_REPEAT 10

#define HINT_NOT 0x80 // Inverts one condition of a hint
#define HINT_NONE -1

// Asset numbers of the hint text. Each language has an offset table and a text section.
#define ASSET_HINT_CONDITIONS 8
#define ASSET_HINT_OFFSETS 9
#define ASSET_HINT_TEXT 10

#ifdef VERSION_jpn
// Only the Japanese text is loaded.
#define ASSET_HINT_OFFSETS_JAPANESE (ASSET_HINT_OFFSETS + 8)
#define ASSET_HINT_TEXT_JAPANESE (ASSET_HINT_TEXT + 8)
#endif

#define WEAPON_HINT_GIFT 5

// The text commands hold a 24 bit offset. Loading turns it into the low part of an address.
#define HINT_ADDRESS(word) (((word) & 0xFFFFFF) | 0x80000000)

typedef enum HintType {
    HINT_MENU = 1,
    HINT_LEVEL = 2,
    HINT_START = 3,
    HINT_TEXT = 4
} HintType;

typedef enum HintAction {
    HINT_ACTION_DO = 0x0000,
    HINT_ACTION_TEXT = 0x1000,
    HINT_ACTION_MENU = 0x2000,
    HINT_ACTION_LEVEL = 0x3000,
    HINT_ACTION_RETURN = 0x4000
} HintAction;

typedef enum HintCommand {
    HINT_COMMAND_END,
    HINT_COMMAND_NEW_LINE,
    HINT_COMMAND_CENTRE,
    HINT_COMMAND_LEFT,
    HINT_COMMAND_RIGHT,
    HINT_COMMAND_INDENT,
    HINT_COMMAND_COLOUR,
    HINT_COMMAND_BACKGROUND
} HintCommand;

/* One rectangle of the box behind the text. Size: 0x09 bytes. */
typedef struct HintBorder {
    /* 0x00 */ s8 x1FromRight; // Negative ends the list
    /* 0x01 */ s8 x1;
    /* 0x02 */ s8 y1FromBottom;
    /* 0x03 */ s8 y1;
    /* 0x04 */ s8 x2FromRight;
    /* 0x05 */ s8 x2;
    /* 0x06 */ s8 y2FromBottom;
    /* 0x07 */ s8 y2;
    /* 0x08 */ s8 opacity;
} HintBorder;

/* Chooses the text for a hint. Size: 0x08 bytes. */
typedef struct HintCondition {
    /* 0x00 */ u8 first;
    /* 0x01 */ u8 combine; // 0 = both, 1 = either, 2 = first only
    /* 0x02 */ u8 second;
    /* 0x03 */ u8 nextType; // HintType of nextId, 0 = none
    /* 0x04 */ s16 textId;
    /* 0x06 */ s16 nextId;
} HintCondition;

/* One hint. The next one follows its last condition. */
typedef struct HintList {
    /* 0x00 */ s16 count;
    /* 0x02 */ HintCondition conditions[1];
} HintList;

/* Size: 0x10 bytes */
typedef struct HintMenuItem {
    /* 0x00 */ char *text;
    /* 0x04 */ s16 showCondition;
    /* 0x06 */ s16 useCondition;
    /* 0x08 */ s16 action; // HintAction and its argument
    /* 0x0A */ s16 refusedId;
    /* 0x0C */ s16 usedId;
    /* 0x0E */ s16 padE;
} HintMenuItem;

typedef struct HintMenu {
    /* 0x00 */ s16 count;
    /* 0x02 */ s16 selected;
    /* 0x04 */ HintMenuItem items[1];
} HintMenu;

/* Size: 0x08 bytes */
typedef struct HintCacheEntry {
    /* 0x00 */ s32 id;
    /* 0x04 */ void *data;
} HintCacheEntry;

/* Size: 0x08 bytes */
typedef struct HintStackEntry {
    /* 0x00 */ s16 id;
    /* 0x02 */ s16 type;
    /* 0x04 */ void *data;
} HintStackEntry;

/* Spawn entry of the object that shows an item. Size: 0x10 bytes. */
typedef struct HintObjectEntry {
    /* 0x00 */ s16 objectID;
    /* 0x02 */ u8 size;
    /* 0x03 */ u8 unk3;
    /* 0x04 */ s16 x;
    /* 0x06 */ s16 y;
    /* 0x08 */ s16 z;
    /* 0x0A */ s8 unkA;
    /* 0x0B */ s8 unkB;
    /* 0x0C */ f32 unkC;
} HintObjectEntry;

typedef struct WeaponDef {
    /* 0x00 */ u8 pad0[0x3];
    /* 0x03 */ u8 unk3;
    /* 0x04 */ u8 pad4[0x20];
    /* 0x24 */ s16 maxAmmo;
    /* 0x26 */ s16 capacityStep;
    /* 0x28 */ s16 startAmmo;
} WeaponDef;

HintBorder gHintBorders[] = {
    { 0, -4, 0, -4, 1, 4, 0, -3, 26 },
    { 0, -3, 0, -3, 1, 3, 0, -2, 51 },
    { 0, -2, 0, -2, 1, 2, 0, -1, 77 },
    { 0, -1, 0, -1, 1, 1, 0, 0, 102 },
    { 0, -4, 0, -3, 0, -3, 1, 3, 26 },
    { 0, -3, 0, -2, 0, -2, 1, 2, 51 },
    { 0, -2, 0, -1, 0, -1, 1, 1, 77 },
    { 0, -1, 0, 0, 0, 0, 1, 0, 102 },
    { 1, 0, 0, 0, 1, 1, 1, 0, 102 },
    { 1, 1, 0, -1, 1, 2, 1, 1, 77 },
    { 1, 2, 0, -2, 1, 3, 1, 2, 51 },
    { 1, 3, 0, -3, 1, 4, 1, 3, 26 },
    { 0, -1, 1, 0, 1, 1, 1, 1, 102 },
    { 0, -2, 1, 1, 1, 2, 1, 2, 77 },
    { 0, -3, 1, 2, 1, 3, 1, 3, 51 },
    { 0, -4, 1, 3, 1, 4, 1, 4, 26 },
    { 0, 0, 0, 0, 1, 0, 1, 0, 127 },
    { -1, -1, -1, -1, -1, -1, -1, -1, 0 },
};
// Menu text in the glyph numbers used by the font.
char gHintReturnText[] = "\x80\xA6\x80\x99\x80\xA8\x80\xA9\x80\xA6\x80\xA2"; // return
char gHintExitText[] = "\x80\x99\x80\xAC\x80\x9D\x80\xA8"; // exit
s32 gHintFade = 0;
s32 gHintActive = FALSE;
s32 gHintMagic = 0;
s32 gHintTriedToEnd = FALSE;
s32 gHintWaitingId = HINT_NONE;
s32 gHintWaitingType = HINT_NONE;
s32 gHintScroll = 0;
s32 gHintTopLine = 0;
s32 gHintMoreText = FALSE;
s32 gHintType = HINT_START;
s32 gHintCacheUsed = 0;
s32 gHintStackCount = 0;
HintList *gHintConditions = NULL;
s32 *gHintOffsets = NULL;
u8 *gHintText = NULL;
HintMenu *gHintMenu = NULL;
Object *gHintObject = NULL;
s32 gHintObjectId = HINT_NONE;
s32 gHintLevel = HINT_NONE;
s32 gHintParam = 0;
s32 gHintNextId = 0;
s32 gHintNextType = 0;
s32 gHintShipParts[HINT_SHIP_PART_COUNT] = {
    SHIPPART_POWER_CELL,       SHIPPART_RADAR_DISH, SHIPPART_FIN,             SHIPPART_CARGO_BAY_KEY,
    SHIPPART_DEFLECTOR_SHIELD, SHIPPART_FUSE,       SHIPPART_VELAS_HATCH_KEY, SHIPPART_JUNOS_HATCH_KEY,
    SHIPPART_LUPUS_HATCH_KEY,  SHIPPART_NITROGEN_TANK, SHIPPART_OXYGEN_TANK,  SHIPPART_STABILIZER,
};
#ifdef VERSION_jpn
// Arrows of the Japanese font.
char gHintDownText[] = "\x83\xB4";
char gHintUpText[] = "\x83\xB5";
#endif

s32 gHintAccept;
s32 gHintBack;
s32 gHintStart;
s32 gHintUp;
s32 gHintDown;
s32 gHintLeft;
s32 gHintRight;
s32 gHintTimerX;
s32 gHintTimerY;
HintCacheEntry gHintCache[HINT_CACHE_COUNT];
HintStackEntry gHintStack[HINT_STACK_COUNT];

Object *objGetPlayerNo(s32 playerNo);
s32 mainGetGameFlag(s32 flag);
MultiCharacter *mainGetGameCharacter(s32 playerIndex, s32 character);
s32 mainGetNextCharacter(void);
s32 mainPlayerHas(s32 playerIndex, s32 character, s32 item);
s32 mainAnyoneHas(s32 item);
void mainPlayerCollected(s32 playerIndex, s32 character, s32 item);
void mainPlayerDropped(s32 playerIndex, s32 character, s32 item);
void controlSetPlayerSetup(s16 x, s16 y, s16 z, s16 yaw);
void mrHintsTalk(void);

// This overlay reads the whole return register. The prototype in font.h returns a u8.
extern s32 rl_fontYSpacing(s32 font);

// These two exported functions are also called through the import table.
extern void rl_hinttextFree(void);
extern void rl_hinttextFreeObject(void);

s32 hinttextCheckCondition(s32 condition);
void *hinttextOpenPage(s32 id, s32 type);
void hinttextPreviousPage(void);
s32 hinttextMoveMenuSelection(s32 direction);
void *hinttextGetCachedData(s32 id, s32 type);
u8 *hinttextLoadText(s32 id, s32 asset);
HintMenu *hinttextLoadMenu(s32 id, s32 asset);
void hinttextResetInput(void);
void hinttextReadInput(s32 updateRate);
void hinttextUpdateTextPage(s32 updateRate);
void hinttextUpdateMenu(s32 updateRate);
int hinttextMenuItemVisible(s32 condition);
int hinttextMenuItemUsable(s32 condition);
void hinttextActivateMenuItem(void);
void hinttextDoMenuAction(s32 action);
void hinttextDrawBox(Gfx **dList, HintBorder *border, s32 x, s32 y, s32 width, s32 height,
                                     s32 opacity);
void hinttextDrawTextPage(Gfx **dList);
void hinttextDrawMenu(Gfx **dList);
s32 hinttextPrintFormattedText(Gfx **dList, u8 *text, s32 skipLines);

void hinttextFree(void) {
    s32 i;

    rl_hinttextFreeObject();
    gHintObjectId = HINT_NONE;
    gHintLevel = HINT_NONE;
    gHintParam = 0;
    gHintNextType = 0;
    if (gHintConditions != NULL) {
        mmFree(gHintConditions);
    }
    if (gHintOffsets != NULL) {
        mmFree(gHintOffsets);
    }
    for (i = 0; i < HINT_CACHE_COUNT; i++) {
        if (gHintCacheUsed != 0 && gHintCache[i].data != NULL) {
            mmFree(gHintCache[i].data);
        }
        gHintCache[i].data = NULL;
        gHintCache[i].id = HINT_NONE;
    }
    gHintCacheUsed = 0;
    gHintStackCount = 0;
    gHintFade = 0;
    gHintActive = FALSE;
    gHintMagic = 0;
    gHintWaitingId = HINT_NONE;
    gHintWaitingType = HINT_NONE;
    gHintScroll = 0;
    gHintTopLine = 0;
    gHintMoreText = FALSE;
    gHintConditions = NULL;
    gHintOffsets = NULL;
    gHintText = NULL;
    gHintMenu = NULL;
}

void hinttextStart(s32 hintId, s32 param) {
    s32 second;
    s32 first;
    s32 asset;
#ifdef VERSION_jpn
    s32 count;
#endif
    HintList *list;
    HintCondition *condition;

    rl_hinttextFree();
    if (hintId >= 0 && hintId < HINT_COUNT) {
        gHintParam = param;
        gHintConditions = (HintList *) piRomLoad(ASSET_HINT_CONDITIONS);
#ifdef VERSION_jpn
        asset = ASSET_HINT_OFFSETS_JAPANESE;
#else
        switch (frontGetLanguage()) {
            case LANGUAGE_1:
                asset = ASSET_HINT_OFFSETS + 2;
                break;
            case LANGUAGE_2:
                asset = ASSET_HINT_OFFSETS + 4;
                break;
            case LANGUAGE_3:
                asset = ASSET_HINT_OFFSETS + 6;
                break;
            case LANGUAGE_JAPANESE:
                asset = ASSET_HINT_OFFSETS + 8;
                break;
            default:
                asset = ASSET_HINT_OFFSETS;
                break;
        }
#endif
        gHintOffsets = (s32 *) piRomLoad(asset);
        list = gHintConditions;
        while (hintId--) {
            list = (HintList *) &list->conditions[list->count];
        }
        // The last choice needs no test.
#ifdef VERSION_jpn
        count = list->count;
#else
        param = list->count;
#endif
        condition = list->conditions;
#ifdef VERSION_jpn
        count--;
        while (count--) {
#else
        param--;
        while (param--) {
#endif
            first = hinttextCheckCondition(condition->first & 0x7F);
            if (condition->first & HINT_NOT) {
                first = !first;
            }
            second = hinttextCheckCondition(condition->second & 0x7F);
            if (condition->second & HINT_NOT) {
                second = !second;
            }
            if (condition->combine == 0) {
                if (first && second) {
                    break;
                }
            } else if (condition->combine == 1) {
                if (first || second) {
                    break;
                }
            } else if (first) {
                break;
            }
            condition++;
        }
        gHintNextId = condition->nextId;
        gHintNextType = condition->nextType;
        if (hinttextOpenPage(condition->textId, HINT_START) != NULL) {
            gHintActive = TRUE;
        }
        hinttextResetInput();
    }
}

s32 hinttextCountShipParts(void) {
    s32 i;
    s32 count;

    count = 0;
    i = 0;
    while (i < HINT_SHIP_PART_COUNT) {
        if (mainGetGameFlag(gHintShipParts[i++])) {
            count++;
        }
    }
    return count;
}

s32 hinttextCheckCondition(s32 condition) {
    ControlPlayer *player;
    Object *obj;
    MultiCharacter *character;

    obj = objGetPlayerNo(0);
    if (obj == NULL) {
        return TRUE;
    }
    player = (ControlPlayer *) obj->racer;
    character = mainGetGameCharacter(player->playerIndex, player->character);
    switch (condition) {
        case 1:
            return gHintParam;
        case 2:
            return mainPlayerHas(player->playerIndex, player->character, 1);
        case 3:
            return mainAnyoneHas(21);
        case 4:
            return character->unkA.half_unsigned & 0x20;
        case 6:
            return mainGetGameFlag(ACTIVATED_QUARRY_GENERATOR);
        case 5:
            return mainGetGameFlag(SHIPPART_POWER_CELL);
        case 7:
            return mainGetGameFlag(SHIPPART_RADAR_DISH);
        case 8:
            return mainGetGameFlag(SHIPPART_FIN);
        case 9:
            return mainGetGameFlag(SHIPPART_CARGO_BAY_KEY);
        case 17:
            return mainGetGameFlag(SHIPPART_DEFLECTOR_SHIELD);
        case 10:
            return hinttextCountShipParts() == 0;
        case 11:
            return hinttextCountShipParts() < 7;
        case 12:
            return hinttextCountShipParts() >= 7;
        case 13:
            return hinttextCountShipParts() == HINT_SHIP_PART_COUNT;
        case 14:
            return mainGetGameFlag(ALL_TRIBALS_RESCUED);
        case 15:
            return (s8) player->unk189 == 0;
        case 16:
            return (s8) player->unk189 == 2;
        case 18:
            return mainAnyoneHas(22);
        case 19:
            return mainGetGameFlag(SHIPPART_STABILIZER);
        case 20:
            return mainAnyoneHas(17);
    }
    return TRUE;
}

void *hinttextOpenPage(s32 id, s32 type) {
    void *data;

    data = NULL;
    if (gHintMagic) {
        gHintWaitingId = id;
        gHintWaitingType = type;
        return NULL;
    }
    gHintWaitingId = HINT_NONE;
    gHintWaitingType = HINT_NONE;
    if (gHintStackCount < HINT_STACK_COUNT) {
        if (type == HINT_LEVEL) {
            gHintLevel = id;
            gHintMagic = 2;
        } else if (type == HINT_MENU) {
            gHintMenu = hinttextGetCachedData(id, HINT_MENU);
            if (hinttextMoveMenuSelection(0)) {
                data = gHintMenu;
                gHintType = HINT_MENU;
            }
        } else {
            gHintText = hinttextGetCachedData(id, HINT_TEXT);
            gHintScroll = 0;
            gHintTopLine = 0;
            gHintMoreText = FALSE;
            gHintType = type;
            data = gHintText;
        }
        if (data != NULL) {
            gHintStack[gHintStackCount].id = id;
            gHintStack[gHintStackCount].type = type;
            gHintStack[gHintStackCount].data = data;
            gHintStackCount++;
        }
        if (runlinkIsModuleLoaded(MODULE_MR_HINTS)) {
            mrHintsTalk();
        }
    }
    return data;
}

void hinttextPreviousPage(void) {
    HintStackEntry *entry;

    if (gHintStackCount > 0) {
        gHintStackCount--;
        if (gHintStackCount > 0) {
            rl_hinttextFreeObject();
            entry = &gHintStack[gHintStackCount - 1];
            gHintType = entry->type;
            if (entry->type != HINT_MENU) {
                gHintText = entry->data;
                gHintScroll = 0;
                gHintTopLine = 0;
                gHintMoreText = FALSE;
            } else {
                gHintMenu = entry->data;
                if (!hinttextMoveMenuSelection(0)) {
                    hinttextPreviousPage();
                }
            }
            if (runlinkIsModuleLoaded(MODULE_MR_HINTS)) {
                mrHintsTalk();
            }
        }
    }
}

s32 hinttextMoveMenuSelection(s32 direction) {
    s32 i;
    s32 count;
    HintMenu *menu;

    menu = gHintMenu;
    count = 0;
    if (menu != NULL) {
        i = 0;
        while (i < menu->count) {
            if (hinttextMenuItemVisible(menu->items[i++].showCondition)) {
                count++;
            }
        }
        if (count != 0) {
            i = menu->selected;
            if (direction > 0) {
                do {
                    i++;
                } while (i < menu->count && !hinttextMenuItemVisible(menu->items[i].showCondition));
            } else if (direction < 0) {
                do {
                    i--;
                } while (i >= 0 && !hinttextMenuItemVisible(menu->items[i].showCondition));
            } else if (!hinttextMenuItemVisible(menu->items[i].showCondition)) {
                do {
                    i--;
                } while (i >= 0 && !hinttextMenuItemVisible(menu->items[i].showCondition));
                if (i < 0) {
                    i = menu->selected;
                    do {
                        i++;
                    } while (i < menu->count && !hinttextMenuItemVisible(menu->items[i].showCondition));
                }
            }
            if (i >= 0 && i < menu->count) {
                menu->selected = i;
            }
        }
    }
    return count;
}

void *hinttextGetCachedData(s32 id, s32 type) {
    s32 i;
    s32 asset;

    for (i = 0; i < HINT_CACHE_COUNT; i++) {
        if (gHintCache[i].data != NULL && id == gHintCache[i].id) {
            return gHintCache[i].data;
        }
    }
    for (i = 0; i < HINT_CACHE_COUNT && gHintCache[i].data != NULL; i++) {}
    if (i >= HINT_CACHE_COUNT) {
        stubbed_printf("Hinttext load failed - load table is full!\n");
        return NULL;
    }
#ifdef VERSION_jpn
    asset = ASSET_HINT_TEXT_JAPANESE;
#else
    switch (frontGetLanguage()) {
        case LANGUAGE_1:
            asset = ASSET_HINT_TEXT + 2;
            break;
        case LANGUAGE_2:
            asset = ASSET_HINT_TEXT + 4;
            break;
#ifdef VERSION_pal
        case LANGUAGE_3:
            asset = ASSET_HINT_TEXT + 6;
            break;
#endif
        case LANGUAGE_JAPANESE:
            asset = ASSET_HINT_TEXT + 8;
            break;
        default:
            asset = ASSET_HINT_TEXT;
            break;
    }
#endif
    if (type != HINT_MENU) {
        gHintCache[i].data = hinttextLoadText(id, asset);
    } else {
        gHintCache[i].data = hinttextLoadMenu(id, asset);
    }
    if (gHintCache[i].data != NULL) {
        gHintCache[i].id = id;
        gHintCacheUsed++;
    }
    return gHintCache[i].data;
}

u8 *hinttextLoadText(s32 id, s32 asset) {
    s32 offset;
    s32 size;
    u8 *text;
    u8 *command;
    u32 *word;
    u32 address;

    offset = gHintOffsets[id];
    size = gHintOffsets[id + 1] - offset;
    text = (u8 *) mmAlloc(size, COLOUR_TAG_GREEN);
    if (text != NULL) {
        piRomLoadSection(asset, text, offset, size);
        command = text;
        while (*command != HINT_COMMAND_END) {
            word = (u32 *) command;
            switch (*command) {
                case HINT_COMMAND_NEW_LINE:
                    command += 4;
                    break;
                case HINT_COMMAND_CENTRE:
                    address = HINT_ADDRESS(*(u32 *) command);
                    command += 4;
                    address += (u32) text;
                    *word = address;
                    *(u8 *) word = HINT_COMMAND_CENTRE;
                    break;
                case HINT_COMMAND_LEFT:
                    address = HINT_ADDRESS(*(u32 *) command);
                    command += 4;
                    address += (u32) text;
                    *word = address;
                    *(u8 *) word = HINT_COMMAND_LEFT;
                    break;
                case HINT_COMMAND_RIGHT:
                    address = HINT_ADDRESS(*(u32 *) command);
                    command += 4;
                    address += (u32) text;
                    *word = address;
                    *(u8 *) word = HINT_COMMAND_RIGHT;
                    break;
                case HINT_COMMAND_INDENT:
                    address = HINT_ADDRESS(*(u32 *) command);
                    command += 4;
                    address += (u32) text;
                    *word = address;
                    *(u8 *) word = HINT_COMMAND_INDENT;
                    break;
                case HINT_COMMAND_COLOUR:
                    command += 8;
                    break;
                case HINT_COMMAND_BACKGROUND:
                    command += 8;
                    break;
            }
        }
    }
    return text;
}

HintMenu *hinttextLoadMenu(s32 id, s32 asset) {
    s32 i;
    s32 offset;
    s32 size;
    HintMenu *menu;

    offset = gHintOffsets[id];
    size = gHintOffsets[id + 1] - offset;
    menu = (HintMenu *) mmAlloc(size, COLOUR_TAG_GREEN);
    if (menu != NULL) {
        piRomLoadSection(asset, menu, offset, size);
        for (i = 0; i < menu->count; i++) {
            if (menu->items[i].text == NULL) {
                if (menu->items[i].action == HINT_ACTION_RETURN) {
                    menu->items[i].text = gHintReturnText;
                } else {
                    menu->items[i].text = gHintExitText;
                }
            } else {
                menu->items[i].text = (char *) ((s32) menu->items[i].text + (s32) menu);
            }
        }
    }
    return menu;
}

void hinttextStop(void) {
    gHintActive = FALSE;
    gHintTriedToEnd = FALSE;
}

s32 hinttextActive(void) {
    return gHintActive;
}

s32 hinttextActiveMagic(void) {
    return gHintMagic;
}

void hinttextStopMagic(void) {
    gHintMagic = 0;
    if (gHintWaitingId != HINT_NONE) {
        hinttextOpenPage(gHintWaitingId, gHintWaitingType);
    }
}

s32 hinttextTriedToEnd(void) {
    return gHintTriedToEnd;
}

void hinttextResetInput(void) {
    gHintTimerX = 0;
    gHintTimerY = 0;
    gHintTriedToEnd = FALSE;
}

void hinttextReadInput(s32 updateRate) {
    s32 pressed;
    s32 stickX;
    s32 stickY;

    pressed = joyGetPressed(0);
    stickX = joyGetStickX(0);
    stickY = joyGetStickY(0);
    gHintAccept = pressed & A_BUTTON;
    gHintBack = pressed & B_BUTTON;
    gHintStart = pressed & START_BUTTON;
    gHintUp = FALSE;
    gHintDown = FALSE;
    gHintLeft = FALSE;
    gHintRight = FALSE;
    if (stickY >= -HINT_STICK_RANGE && stickY <= HINT_STICK_RANGE) {
        gHintTimerY = 0;
    } else if (stickY > HINT_STICK_RANGE) {
        if (gHintTimerY > 0) {
            gHintTimerY -= updateRate;
            if (gHintTimerY <= 0) {
                gHintTimerY = HINT_STICK_REPEAT;
                gHintUp = TRUE;
            }
        } else {
            gHintTimerY = HINT_STICK_DELAY;
            gHintUp = TRUE;
        }
    } else if (stickY < -HINT_STICK_RANGE) {
        if (gHintTimerY < 0) {
            gHintTimerY += updateRate;
            if (gHintTimerY >= 0) {
                gHintTimerY = -HINT_STICK_REPEAT;
                gHintDown = TRUE;
            }
        } else {
            gHintTimerY = -HINT_STICK_DELAY;
            gHintDown = TRUE;
        }
    }
    // The second test should be positive, so the timer is never cleared here.
    if (stickX > -HINT_STICK_RANGE && stickX < -HINT_STICK_RANGE) {
        gHintTimerX = 0;
    } else if (stickX > HINT_STICK_RANGE) {
        if (gHintTimerX > 0) {
            gHintTimerX -= updateRate;
            if (gHintTimerX <= 0) {
                gHintTimerX = HINT_STICK_REPEAT;
                gHintRight = TRUE;
            }
        } else {
            gHintTimerX = HINT_STICK_DELAY;
            gHintRight = TRUE;
        }
    } else if (stickX < -HINT_STICK_RANGE) {
        if (gHintTimerX < 0) {
            gHintTimerX += updateRate;
            if (gHintTimerX <= 0) {
                gHintTimerX = -HINT_STICK_REPEAT;
                gHintLeft = TRUE;
            }
        } else {
            gHintTimerX = -HINT_STICK_DELAY;
            gHintLeft = TRUE;
        }
    }
}

void hinttextUpdateTextPage(s32 updateRate) {
    s32 lines;

    lines = HINT_HEIGHT / rl_fontYSpacing(FONT_LARGE) - 1;
    if (gHintScroll != 0) {
        if (gHintScroll < 0) {
            gHintScroll++;
            gHintTopLine--;
        } else {
            gHintScroll--;
            gHintTopLine++;
        }
    } else if (gHintMoreText && gHintAccept) {
        gHintScroll = lines;
        if (runlinkIsModuleLoaded(MODULE_MR_HINTS)) {
            mrHintsTalk();
        }
    } else if (gHintTopLine >= lines && gHintBack) {
        gHintScroll = -lines;
        if (runlinkIsModuleLoaded(MODULE_MR_HINTS)) {
            mrHintsTalk();
        }
    }
    if (!gHintMoreText && gHintAccept) {
        if (gHintType == HINT_TEXT && gHintStackCount >= 2) {
            hinttextPreviousPage();
        } else if (gHintType == HINT_START && gHintNextType) {
            hinttextOpenPage(gHintNextId, gHintNextType);
        } else {
            gHintTriedToEnd = TRUE;
        }
    } else if (gHintBack && gHintStackCount >= 2) {
        hinttextPreviousPage();
    }
}

void hinttextUpdateMenu(s32 updateRate) {
    if (gHintBack) {
        hinttextPreviousPage();
    } else if (gHintAccept) {
        hinttextActivateMenuItem();
    } else if (gHintUp && gHintMenu->selected > 0) {
        hinttextMoveMenuSelection(-1);
    } else if (gHintDown && gHintMenu->selected < gHintMenu->count - 1) {
        hinttextMoveMenuSelection(1);
    }
}

int hinttextMenuItemVisible(s32 condition) {
    Object *obj;
    ControlPlayer *player;
    MultiCharacter *character;

    obj = objGetPlayerNo(0);
    if (obj != NULL) {
        player = (ControlPlayer *) obj->racer;
        if (player != NULL) {
            character = mainGetGameCharacter(player->playerIndex, player->character);
        }
    }
    switch (condition) {
        case 0:
            return !mainPlayerHas(player->playerIndex, player->character, 1);
        case 1:
            return !mainAnyoneHas(16) && !mainAnyoneHas(17);
        case 2:
            return !mainAnyoneHas(17);
        case 3:
            return !(character->unkA.half_unsigned & 0x20);
        case 4:
            return !mainAnyoneHas(21);
        case 5:
            return !mainGetGameFlag(SHIPPART_POWER_CELL);
        case 6:
            return !mainGetGameFlag(SHIPPART_RADAR_DISH);
        case 7:
            return mainGetGameFlag(SHIPPART_RADAR_DISH);
        case 8:
            return !mainGetGameFlag(SHIPPART_FIN);
        case 9:
            return mainGetGameFlag(SHIPPART_FIN);
        case 10:
            return !mainGetGameFlag(SHIPPART_CARGO_BAY_KEY);
        case 11:
            return mainGetGameFlag(SHIPPART_CARGO_BAY_KEY);
        case 12:
            return !mainGetGameFlag(SHIPPART_DEFLECTOR_SHIELD);
        case 14:
            return !mainAnyoneHas(22);
        case 15:
            return amTuneGetSeqNo() != 60;
        case 16:
            return amTuneGetSeqNo() != 61;
        case 17:
            return amTuneGetSeqNo() != 62;
        case 18:
            return amTuneGetSeqNo() != 65;
        case 19:
            return mainGetGameFlag(SHIPPART_STABILIZER);
        case 20:
            return !mainGetGameFlag(SHIPPART_STABILIZER);
    }
    return TRUE;
}

int hinttextMenuItemUsable(s32 condition) {
    Object *obj;
    ControlPlayer *player;
    MultiCharacter *character;

    obj = objGetPlayerNo(0);
    if (obj != NULL) {
        player = (ControlPlayer *) obj->racer;
        if (player != NULL) {
            character = mainGetGameCharacter(player->playerIndex, player->character);
        }
    }
    switch (condition) {
        case 0:
            return mainPlayerHas(player->playerIndex, player->character, 0);
        case 1:
            return mainPlayerHas(player->playerIndex, player->character, 16);
        case 2:
            if (mainGetGameFlag(ROBOT_COMPONENT_TOP) && mainGetGameFlag(ROBOT_COMPONENT_RIGHT) &&
                mainGetGameFlag(ROBOT_COMPONENT_LEFT)) {
                return TRUE;
            }
            return FALSE;
        case 3:
            return mainPlayerHas(player->playerIndex, player->character, 20);
        case 4:
            return character->unk12 >= 5;
        case 5:
            return character->unk12 >= 10;
        case 6:
            return mainPlayerHas(player->playerIndex, player->character, 23) &&
                   mainPlayerHas(player->playerIndex, player->character, 24) &&
                   mainPlayerHas(player->playerIndex, player->character, 25);
        case 7:
            return mainPlayerHas(player->playerIndex, player->character, 26);
    }
    return TRUE;
}

void hinttextActivateMenuItem(void) {
    HintMenuItem *item;

    if (gHintMenu != NULL) {
        item = &gHintMenu->items[gHintMenu->selected];
        if (hinttextMenuItemUsable(item->useCondition)) {
            switch (item->action & 0xF000) {
                case HINT_ACTION_DO:
                    hinttextDoMenuAction(item->action);
                    break;
                case HINT_ACTION_TEXT:
                    hinttextOpenPage(item->action & 0xFFF, HINT_TEXT);
                    break;
                case HINT_ACTION_MENU:
                    hinttextOpenPage(item->action & 0xFFF, HINT_MENU);
                    break;
                case HINT_ACTION_LEVEL:
                    gHintLevel = item->action & 0xFFF;
                    gHintMagic = 2;
                    break;
                case HINT_ACTION_RETURN:
                    hinttextPreviousPage();
                    break;
                default:
                    gHintActive = FALSE;
                    break;
            }
            if (item->usedId != HINT_NONE) {
                hinttextOpenPage(item->usedId, HINT_TEXT);
            }
        } else if (item->refusedId != HINT_NONE) {
            hinttextOpenPage(item->refusedId, HINT_TEXT);
        }
    }
}

void hinttextDoMenuAction(s32 action) {
    s32 i;
    Object *obj;
    ControlPlayer *player;
    MultiCharacter *character;
    WeaponDef *weapon;

    obj = objGetPlayerNo(0);
    if (obj != NULL) {
        player = (ControlPlayer *) obj->racer;
        if (player != NULL) {
            character = mainGetGameCharacter(player->playerIndex, player->character);
        }
    }
    switch (action) {
        case 0:
            mainPlayerCollected(player->playerIndex, player->character, 1);
            gHintMagic = 1;
            gHintObjectId = 381;
            break;
        case 1:
            mainPlayerCollected(player->playerIndex, player->character, 16);
            gHintMagic = 1;
            gHintObjectId = 394;
            break;
        case 2:
            mainPlayerCollected(player->playerIndex, player->character, 17);
            mainPlayerDropped(player->playerIndex, player->character, 16);
            gHintMagic = 1;
            gHintObjectId = 389;
            break;
#ifdef VERSION_jpn
        case 4:
            amSndPlay(138, NULL);
            // fallthrough
        case 3:
#else
        case 3:
        case 4:
#endif
            if (action == 4) {
                mainPlayerDropped(player->playerIndex, player->character, 23);
                mainPlayerDropped(player->playerIndex, player->character, 24);
                mainPlayerDropped(player->playerIndex, player->character, 25);
            }
            weapon = controlGetWeaponDef(WEAPON_HINT_GIFT);
            character->unkA.half_unsigned |= 1 << WEAPON_HINT_GIFT;
            character->unk6F++;
            character->unk34[WEAPON_HINT_GIFT] = weapon->maxAmmo;
            character->unk14[WEAPON_HINT_GIFT] = weapon->startAmmo;
            character->unk54[WEAPON_HINT_GIFT] = weapon->unk3;
            gHintMagic = 1;
            gHintObjectId = 625;
            break;
        case 5:
            mainPlayerCollected(player->playerIndex, player->character, 21);
            mainPlayerDropped(player->playerIndex, player->character, 20);
            gHintMagic = 1;
            gHintObjectId = 637;
            break;
        case 6:
            character->unk0 = character->unk2 * 5 + 4;
            obj->unk4C->unk6 = character->unk0 << 8;
            character->unk12 -= 5;
#ifdef VERSION_jpn
            amSndPlay(511, NULL);
#endif
            break;
        case 7:
            for (i = 0; i < 16; i++) {
                if (character->unkA.half_unsigned & (1 << i)) {
                    character->unk14[i] = character->unk34[i];
                }
            }
            character->unk12 -= 10;
#ifdef VERSION_jpn
            amSndPlay(489, NULL);
#endif
            break;
        case 8:
            mainSetGameFlag(SHIPPART_POWER_CELL, TRUE);
            mainPlayerDropped(player->playerIndex, player->character, 26);
            gHintMagic = 1;
            gHintObjectId = 742;
            break;
        case 9:
            mainSetGameFlag(SHIPPART_RADAR_DISH, TRUE);
            gHintMagic = 1;
            gHintObjectId = 744;
            break;
        case 10:
            mainSetGameFlag(SHIPPART_FIN, TRUE);
            gHintMagic = 1;
            gHintObjectId = 745;
            break;
        case 11:
            mainSetGameFlag(SHIPPART_CARGO_BAY_KEY, TRUE);
            gHintMagic = 1;
            gHintObjectId = 746;
            break;
        case 12:
            mainSetGameFlag(SHIPPART_DEFLECTOR_SHIELD, TRUE);
            gHintMagic = 1;
            gHintObjectId = 747;
            break;
        case 13:
            mainPlayerCollected(player->playerIndex, player->character, 22);
            gHintMagic = 1;
            gHintObjectId = 705;
            break;
        case 14:
            amTuneStop();
            amTunePlay(60);
            break;
        case 15:
            amTuneStop();
            amTunePlay(61);
            break;
        case 16:
            amTuneStop();
            amTunePlay(62);
            break;
        case 17:
            amTuneStop();
            amTunePlay(65);
            break;
        case 18:
            mainSetGameFlag(SHIPPART_STABILIZER, TRUE);
            gHintMagic = 1;
            gHintObjectId = 108;
            break;
        default:
            hinttextPreviousPage();
            break;
    }
}

void hinttextUpdate(Gfx **dList, s32 updateRate) {
    hinttextReadInput(updateRate);
    if (gHintActive && !gHintMagic) {
        if (gHintType != HINT_MENU && gHintText != NULL) {
            hinttextUpdateTextPage(updateRate);
        } else if (gHintMenu != NULL) {
            hinttextUpdateMenu(updateRate);
        }
        gHintFade += updateRate * 16;
        if (gHintFade > HINT_FADE_MAX) {
            gHintFade = HINT_FADE_MAX;
        }
    } else if (gHintFade > 0) {
        gHintFade -= updateRate * 16;
        if (gHintFade <= 0) {
            if (!gHintMagic) {
                rl_hinttextFree();
            } else {
                gHintFade = 0;
            }
        }
    }
    fontSetButtonMode(1);
    if (gHintFade != 0) {
        if (gHintType != HINT_MENU) {
            hinttextDrawTextPage(dList);
        } else {
            hinttextDrawMenu(dList);
        }
    }
    fontSetButtonMode(0);
}

void hinttextDrawBox(Gfx **dList, HintBorder *border, s32 x, s32 y, s32 width, s32 height,
                                     s32 opacity) {
    s32 i;
    FrontRectangle rects[HINT_BORDER_COUNT];
    FrontRectangle *rect;

    rect = rects;
    for (i = 0; border->x1FromRight >= 0 && i < HINT_BORDER_COUNT; i++) {
        rect->x1 = border->x1 + x;
        if (border->x1FromRight) {
            rect->x1 += width;
        }
        rect->y1 = border->y1 + y;
        if (border->y1FromBottom) {
            rect->y1 += height;
        }
        rect->x2 = border->x2 + x;
        if (border->x2FromRight) {
            rect->x2 += width;
        }
        rect->y2 = border->y2 + y;
        if (border->y2FromBottom) {
            rect->y2 += height;
        }
        rect->colour = (border->opacity * opacity) >> 7;
        border++;
        rect++;
    }
    frontDrawRectangles(dList, i, rects, 0);
}

void hinttextDrawTextPage(Gfx **dList) {
    hinttextDrawBox(dList, gHintBorders, HINT_LEFT, HINT_TOP, HINT_WIDTH, HINT_HEIGHT,
                                    (gHintFade * 160) >> 8);
    gHintMoreText = hinttextPrintFormattedText(dList, gHintText, gHintTopLine);
    fontBackground(0, 0, 0, 0);
    fontColour(255, 192, 0, 255, (gHintFade * 255) >> 8);
    if (gHintTopLine != 0) {
#ifdef VERSION_jpn
        fontPrintXY(dList, HINT_TEXT_CENTRE, HINT_TOP, gHintUpText, ALIGN_MIDDLE_CENTER);
#else
        fontPrintXY(dList, HINT_TEXT_CENTRE, HINT_TOP, "~", ALIGN_MIDDLE_CENTER);
#endif
    }
    if (gHintMoreText || (gHintType == HINT_TEXT && gHintStackCount >= 2) ||
        (gHintType == HINT_START && gHintNextType)) {
#ifdef VERSION_jpn
        fontPrintXY(dList, HINT_TEXT_CENTRE, HINT_TEXT_BOTTOM, gHintDownText, ALIGN_MIDDLE_CENTER);
#else
        fontPrintXY(dList, HINT_TEXT_CENTRE, HINT_TEXT_BOTTOM, "$", ALIGN_MIDDLE_CENTER);
#endif
    }
}

#ifdef VERSION_jpn
// Finds the end of a line. Two byte characters have the top bit set.
char *hinttextGetLine(s32 font, char *text, s32 maxLength, char **outString) {
    if (*text == '\0') {
        return NULL;
    }
    *outString = text;
    while (maxLength--) {
        if (*text == '\0') {
            break;
        }
        if (*text & 0x80) {
            text += 2;
        } else {
            text++;
        }
    }
    if (text == *outString) {
        return NULL;
    }
    return text;
}
#endif

void hinttextDrawMenu(Gfx **dList) {
    s32 x;
    s32 i;
    s32 y;
    s32 lines;
    s32 spacing;
    s32 firstLine;
    s32 opacity;
    char *text;
    char *line;
    char saved;
#ifdef VERSION_jpn
    s32 height;
#endif

    hinttextDrawBox(dList, gHintBorders, HINT_LEFT, HINT_TOP, HINT_WIDTH, HINT_HEIGHT,
                                    (gHintFade * 160) >> 8);
    i = 0;
#ifdef VERSION_jpn
    height = HINT_HEIGHT;
#endif
    spacing = rl_fontYSpacing(FONT_LARGE);
#ifdef VERSION_jpn
    lines = height / spacing - 1;
    fontUseFont(FONT_LARGE);
#else
    lines = HINT_HEIGHT / spacing - 1;
    fontUseFont(FONT_LARGE);
#endif
    fontBackground(0, 0, 0, 0);
#ifdef VERSION_jpn
    y = ((height - lines * spacing) >> 1) + HINT_TOP;
#else
    y = ((HINT_HEIGHT - lines * spacing) >> 1) + HINT_TOP;
#endif
    opacity = (gHintFade * 255) >> 8;
    while (i < gHintMenu->count && lines > 0) {
        firstLine = TRUE;
        x = HINT_TEXT_LEFT;
        if (i == gHintMenu->selected) {
            fontColour(255, 255, 255, 255, opacity);
        } else {
#ifdef VERSION_jpn
            fontColour(128, 128, 128, 255, opacity);
#else
            fontColour(0, 192, 192, 255, opacity);
#endif
        }
        text = gHintMenu->items[i].text;
        if (!hinttextMenuItemVisible(gHintMenu->items[i].showCondition)) {
            text = NULL;
        }
        while (text != NULL && lines > 0) {
#ifdef VERSION_jpn
            text = hinttextGetLine(FONT_LARGE, text, HINT_LINE_LENGTH, &line);
#else
            text = fontGetLine(FONT_LARGE, text, HINT_TEXT_WIDTH, &line);
#endif
            if (text != NULL) {
                saved = *text;
                *text = '\0';
                fontPrintXY(dList, x, y, line, ALIGN_TOP_LEFT);
                *text = saved;
                y += spacing;
#ifndef VERSION_jpn
                if (firstLine) {
                    x += HINT_INDENT;
                    firstLine = FALSE;
                }
#endif
                lines--;
            }
        }
        i++;
    }
    fontBackground(0, 0, 0, 0);
    fontColour(255, 192, 0, 255, opacity);
    if (i < gHintMenu->count || text != NULL) {
        fontPrintXY(dList, HINT_TEXT_CENTRE, HINT_TEXT_BOTTOM, "$", ALIGN_MIDDLE_CENTER);
    }
}

s32 hinttextPrintFormattedText(Gfx **dList, u8 *text, s32 skipLines) {
    char *string;
    s32 x;
#ifdef VERSION_jpn
    s32 alignment;
    s32 indent; // Unused in this version
#else
    s32 width;
    s32 alignment;
    s32 indent;
#endif
    s32 spacing;
    s32 done;
    s32 more;
    s32 lines;
    s32 y;
    s32 red;
    s32 green;
    s32 blue;
    s32 alpha;
#ifndef VERSION_jpn
    s32 value; // Opacity, or the character replaced by the end of a line
#endif
    char *line;
#ifdef VERSION_jpn
    s32 value;
#endif
    s32 height;

    height = HINT_HEIGHT;
    more = FALSE;
    done = FALSE;
    spacing = rl_fontYSpacing(FONT_LARGE);
    lines = height / spacing - 1;
    fontBackground(0, 0, 0, 0);
    fontColour(255, 255, 255, 255, (gHintFade * 255) >> 8);
    fontUseFont(FONT_LARGE);
    y = ((height - lines * spacing) >> 1) + HINT_TOP;
    do {
#ifdef VERSION_jpn
        x = HINT_TEXT_LEFT;
        alignment = ALIGN_TOP_LEFT;
#else
        alignment = ALIGN_TOP_LEFT;
        x = HINT_TEXT_LEFT;
#endif
#ifndef VERSION_jpn
        width = HINT_TEXT_WIDTH;
#endif
        string = NULL;
#ifndef VERSION_jpn
        indent = FALSE;
#endif
        switch (*text) {
            case HINT_COMMAND_NEW_LINE:
                if (skipLines == 0) {
#ifdef VERSION_jpn
                    y += spacing;
                    lines--;
#else
                    lines--;
                    y += spacing;
#endif
                } else {
                    skipLines--;
                }
                text += 4;
                break;
            case HINT_COMMAND_CENTRE:
                string = (char *) HINT_ADDRESS(*(u32 *) text);
                text += 4;
                alignment = ALIGN_TOP_CENTER;
                x = HINT_TEXT_CENTRE;
                break;
            case HINT_COMMAND_LEFT:
                string = (char *) HINT_ADDRESS(*(u32 *) text);
                text += 4;
                break;
            case HINT_COMMAND_RIGHT:
                string = (char *) HINT_ADDRESS(*(u32 *) text);
                text += 4;
                alignment = ALIGN_TOP_RIGHT;
                x = HINT_TEXT_RIGHT;
                break;
            case HINT_COMMAND_INDENT:
                string = (char *) HINT_ADDRESS(*(u32 *) text);
                text += 4;
#ifndef VERSION_jpn
                indent = TRUE;
#endif
                break;
            case HINT_COMMAND_COLOUR:
                red = text[1];
                green = text[2];
                blue = text[3];
                alpha = text[5];
                value = text[6];
                text += 8;
                fontColour(red, green, blue, alpha, (value * gHintFade) >> 8);
                break;
            case HINT_COMMAND_BACKGROUND:
                red = text[1];
                green = text[2];
                blue = text[3];
                alpha = text[5];
                text += 8;
                fontBackground(red, green, blue, alpha);
                break;
            default:
                done = TRUE;
                break;
        }
        while (string != NULL && lines >= 0) {
#ifndef VERSION_jpn
            if (indent) {
                x += HINT_INDENT;
                width -= HINT_INDENT;
            }
#endif
#ifdef VERSION_jpn
            string = hinttextGetLine(FONT_COLOURFUL, string, HINT_LINE_LENGTH, &line);
#else
            string = fontGetLine(FONT_LARGE, string, width, &line);
#endif
            if (string != NULL) {
                if (skipLines == 0) {
                    lines--;
                    if (lines >= 0) {
                        value = *string;
                        *string = '\0';
                        fontPrintXY(dList, x, y, line, alignment);
                        *string = value;
                        y += spacing;
                    }
                } else {
                    skipLines--;
                }
            }
#ifndef VERSION_jpn
            if (indent) {
                x -= HINT_INDENT;
                width += HINT_INDENT;
                indent = FALSE;
            }
#endif
        }
        if (lines < 0) {
            more = TRUE;
            done = TRUE;
        }
    } while (!done);
    return more;
}

void hinttextLoadObject(f32 x, f32 y, f32 z, f32 arg3, f32 arg4) {
    HintObjectEntry entry;

    if (gHintObjectId != HINT_NONE) {
        rl_hinttextFreeObject();
        entry.objectID = gHintObjectId;
        entry.size = sizeof(HintObjectEntry);
        entry.unk3 = 0;
        entry.x = x;
        entry.y = y;
        entry.z = z;
        entry.unkA = arg3;
        entry.unkB = 0;
        entry.unkC = arg4;
        gHintObject = objSetupObject((LevelObjectEntryCommon *) &entry, OBJECT_SPAWN_UNK01);
        if (gHintObject != NULL) {
            gHintObject->segment.unk3C = 0;
        }
        gHintObjectId = HINT_NONE;
    }
}

void hinttextFreeObject(void) {
    if (gHintObject != NULL) {
        gHintObject->unk88 = 1;
        gHintObject = NULL;
    }
}

void hinttextStartLevel(void) {
    Object *obj;

    if (gHintLevel != HINT_NONE) {
        obj = objGetPlayerNo(0);
        if (obj != NULL) {
            controlSetPlayerSetup(obj->segment.trans.x_position, obj->segment.trans.y_position + 2.0f,
                                  obj->segment.trans.z_position, obj->segment.trans.rotation.y_rotation);
        }
        mainChangeLevel(gHintLevel, mainGetNextCharacter(), 0, frontGetMode(), 1, 0);
        gHintLevel = HINT_NONE;
    }
}
