// RunLink resolves these imports on load. Keep the original header prototypes.
#define mainPreNMI rl_mainPreNMI
#define sc rl_sc
#define amInit rl_amInit
#define runlinkFreeCode rl_runlinkFreeCode
#define amInitAudioMap rl_amInitAudioMap
#define joyInit rl_joyInit
#define texInitTextures rl_texInitTextures
#define modInitModels rl_modInitModels
#define objInitObjects rl_objInitObjects
#define explosionFlushBlasts rl_explosionFlushBlasts
#define arithmeticFunction rl_arithmeticFunction
#define diPrintfInit rl_diPrintfInit
#define partInitLib rl_partInitLib
#define initWeather rl_initWeather
#define fxInitLines rl_fxInitLines
#define fxInitLevelEffects rl_fxInitLevelEffects
#define camlightInit rl_camlightInit
#define fontInit rl_fontInit
#define packInit rl_packInit
#define initFront rl_initFront
#define animseqInit rl_animseqInit
#define fxInit rl_fxInit
#define squadsInit rl_squadsInit
#define diRcpTraceInit rl_diRcpTraceInit
#define fmvInit rl_fmvInit
#define osCreateMesgQueue rl_osCreateMesgQueue
#define osScAddClient rl_osScAddClient
#define objGetTable rl_objGetTable
#define osSetTime rl_osSetTime
#define mathSeed rl_mathSeed
#define levelGetCounts rl_levelGetCounts
#define mmAlloc rl_mmAlloc
#define gameplay rl_gameplay
#define mainSetDefaultGame rl_mainSetDefaultGame
#define mainInitMultiPlayer rl_mainInitMultiPlayer
#define load_save_flags rl_load_save_flags
#define mmGetDelay rl_mmGetDelay
#define mmSetDelay rl_mmSetDelay
#define mmFree rl_mmFree
#define mmAllocAtAddr rl_mmAllocAtAddr

#include "common.h"
#include "diprint.h"
#include "diRcpTrace.h"
#include "joy.h"
#include "level.h"
#include "main.h"
#include "memory.h"
#include "objects.h"
#include "runLink.h"
#include "saves.h"
#include "weather.h"

/* Overlay numbers used with runlinkFreeCode */
#define OVERLAY_AUDIO_INIT 25
#define OVERLAY_PART_INIT 26
#define OVERLAY_OBJ_INIT 34
#define OVERLAY_FONT_INIT 35
#define OVERLAY_ARITHMETIC 45

#define OBJECT_TABLE_TRIBALS 52
#define RESET_CLIENT_ID 3
#define DEFAULT_RANDOM_SEED 54334

#define LIST_SIZE_COUNT 8
#define LIST_SIZE_DEFAULT 3

#define LIST_COLOUR_TAG_0 0xFF0000FF
#define LIST_COLOUR_TAG_1 0xFFFF00FF

extern s32 rl_joyfail;
extern u8 rl_arithmeticSums[16];
extern OSMesgQueue rl_resetMsgQueue;
extern OSMesg rl_resetMsgBuffer[1];
extern OSScClient rl_resetClient;
extern s32 rl_resetPressed;
extern s32 *rl_tribaltable;
extern s32 rl_frame;
extern s32 rl_Time; // The resident code also accesses the first word.
extern s32 rl_currentalloc;

extern Gfx *rl_gfx;
extern Mtx *rl_mtx;
extern Vertex *rl_vtx;
extern Triangle *rl_pol;
extern Gfx *rl_gfxBase[2];
extern Mtx *rl_mtxBase[2];
extern Vertex *rl_vtxBase[2];
extern Triangle *rl_polBase[2];
extern s32 rl_MAX_gfx;
extern s32 rl_MAX_mtx;
extern s32 rl_MAX_pol;
extern s32 rl_MAX_vtx;

// Display list buffer sizes. listReallocate selects an entry in each table.
s32 D_overlay_36_000006D0_1F55BE8[LIST_SIZE_COUNT] = { 4500, 7168, 10240, 12288, 5120, 5632, 6144, 6656 }; // Gfx
s32 D_overlay_36_000006F0_1F55C08[LIST_SIZE_COUNT] = { 800, 1024, 1280, 1536, 1024, 1024, 1024, 1024 };    // Vertex
s32 D_overlay_36_00000710_1F55C28[LIST_SIZE_COUNT] = { 280, 384, 512, 640, 300, 300, 300, 300 };           // Mtx
s32 D_overlay_36_00000730_1F55C48[LIST_SIZE_COUNT] = { 20, 30, 40, 50, 20, 20, 20, 20 };                   // Triangle

// Challenge sent to the CIC. The response goes to arithmeticSums.
u8 D_overlay_36_00000750_1F55C68[16] = {
    0xEC, 0x3C, 0xB6, 0x76, 0xB8, 0x1D, 0xBB, 0x8F, 0x6B, 0x3A, 0x80, 0xEC, 0xED, 0xEA, 0x5B, 0x02,
};

void amInit(OSSched *sched);
void amInitAudioMap(void);
void texInitTextures(void);
void modInitModels(void);
void objInitObjects(void);
void explosionFlushBlasts(void);
void arithmeticFunction(u8 *challenge, u8 *response);
void partInitLib(void);
void fxInitLines(void);
void fxInitLevelEffects(void);
void camlightInit(void);
void fontInit(void);
void initFront(void);
void animseqInit(void);
void fxInit(void);
void squadsInit(void);
void fmvInit(void);
void mathSeed(u32 seed);
void mainSetDefaultGame(Game *game);

void mainInitGameData(void);
void listAllocateDefault(void);

void mainInitRlo(void) {
    mainPreNMI();
    amInit(&sc);
    runlinkFreeCode(OVERLAY_AUDIO_INIT);
    mainPreNMI();
    amInitAudioMap();
    rl_joyfail = joyInit();
    texInitTextures();
    mainPreNMI();
    modInitModels();
    mainPreNMI();
    objInitObjects();
    runlinkFreeCode(OVERLAY_OBJ_INIT);
    mainPreNMI();
    explosionFlushBlasts();
    arithmeticFunction(D_overlay_36_00000750_1F55C68, rl_arithmeticSums);
    runlinkFreeCode(OVERLAY_ARITHMETIC);
    mainPreNMI();
    diPrintfInit();
    mainPreNMI();
    partInitLib();
    runlinkFreeCode(OVERLAY_PART_INIT);
    mainPreNMI();
    initWeather();
    mainPreNMI();
    mainInitGameData();
    mainPreNMI();
    fxInitLines();
    fxInitLevelEffects();
    mainPreNMI();
    camlightInit();
    mainPreNMI();
    fontInit();
    runlinkFreeCode(OVERLAY_FONT_INIT);
    mainPreNMI();
    packInit();
    mainPreNMI();
    initFront();
    mainPreNMI();
    animseqInit();
    fxInit();
    mainPreNMI();
    squadsInit();
    diRcpTraceInit();
    fmvInit();
    listAllocateDefault();
    osCreateMesgQueue(&rl_resetMsgQueue, rl_resetMsgBuffer, ARRAY_COUNT(rl_resetMsgBuffer));
    osScAddClient(&sc, &rl_resetClient, &rl_resetMsgQueue, RESET_CLIENT_ID);
    rl_resetPressed = FALSE;
    mainPreNMI();
    rl_tribaltable = objGetTable(OBJECT_TABLE_TRIBALS);
    rl_frame = 0;
    rl_gfx = rl_gfxBase[rl_frame];
    gDPFullSync(rl_gfx++);
    gSPEndDisplayList(rl_gfx++);
    osSetTime(0);
    mathSeed(DEFAULT_RANDOM_SEED);
}

void mainInitGameData(void) {
    levelGetCounts();
    rl_Time = 0;
    gameplay = (Game *) mmAlloc(sizeof(Game), COLOUR_TAG_WHITE);
    mainSetDefaultGame(gameplay);
    mainInitMultiPlayer();
    load_save_flags = 0x4000000;
}

void listReallocate(s32 index) {
    s32 count;
    s32 totalSize;
    s32 delay;

    if (index != rl_currentalloc) {
        rl_currentalloc = index;
        count = index;
        delay = mmGetDelay();
        mmSetDelay(0);
        totalSize = (D_overlay_36_000006D0_1F55BE8[count] * sizeof(Gfx)) +
                    (D_overlay_36_00000710_1F55C28[count] * sizeof(Mtx)) +
                    (D_overlay_36_000006F0_1F55C08[count] * sizeof(Vertex)) +
                    (D_overlay_36_00000730_1F55C48[count] * sizeof(Triangle));
        mmFree(rl_gfxBase[0]);
        mmFree(rl_gfxBase[1]);
        rl_gfxBase[0] = mmAllocAtAddr(totalSize, (u8 *) rl_gfxBase[0], LIST_COLOUR_TAG_0);
        rl_gfxBase[1] = mmAllocAtAddr(totalSize, (u8 *) rl_gfxBase[1], LIST_COLOUR_TAG_1);
        if (rl_gfxBase[0] == NULL || rl_gfxBase[1] == NULL) {
            if (rl_gfxBase[0] != NULL) {
                mmFree(rl_gfxBase[0]);
                rl_gfxBase[0] = NULL;
            }
            if (rl_gfxBase[1] != NULL) {
                mmFree(rl_gfxBase[1]);
                rl_gfxBase[1] = NULL;
            }
            listAllocateDefault();
        }
        rl_mtxBase[0] = (Mtx *) ((u8 *) rl_gfxBase[0] + (D_overlay_36_000006D0_1F55BE8[count] * sizeof(Gfx)));
        rl_polBase[0] = (Triangle *) ((u8 *) rl_mtxBase[0] + (D_overlay_36_00000710_1F55C28[count] * sizeof(Mtx)));
        rl_vtxBase[0] = (Vertex *) ((u8 *) rl_polBase[0] + (D_overlay_36_00000730_1F55C48[count] * sizeof(Triangle)));
        rl_mtxBase[1] = (Mtx *) ((u8 *) rl_gfxBase[1] + (D_overlay_36_000006D0_1F55BE8[count] * sizeof(Gfx)));
        rl_polBase[1] = (Triangle *) ((u8 *) rl_mtxBase[1] + (D_overlay_36_00000710_1F55C28[count] * sizeof(Mtx)));
        rl_vtxBase[1] = (Vertex *) ((u8 *) rl_polBase[1] + (D_overlay_36_00000730_1F55C48[count] * sizeof(Triangle)));
        rl_MAX_gfx = D_overlay_36_000006D0_1F55BE8[count];
        rl_MAX_mtx = D_overlay_36_00000710_1F55C28[count];
        rl_MAX_pol = D_overlay_36_00000730_1F55C48[count];
        rl_MAX_vtx = D_overlay_36_000006F0_1F55C08[count];
        mmSetDelay(delay);
    }
    rl_gfx = rl_gfxBase[rl_frame];
    rl_mtx = rl_mtxBase[rl_frame];
    rl_pol = rl_polBase[rl_frame];
    rl_vtx = rl_vtxBase[rl_frame];
    gDPFullSync(rl_gfx++);
    gSPEndDisplayList(rl_gfx++);
}

void listAllocateDefault(void) {
    s32 count;
    s32 totalSize;

    rl_currentalloc = LIST_SIZE_DEFAULT;
    count = LIST_SIZE_DEFAULT;
    totalSize = (D_overlay_36_000006D0_1F55BE8[count] * sizeof(Gfx)) +
                (D_overlay_36_00000710_1F55C28[count] * sizeof(Mtx)) +
                (D_overlay_36_000006F0_1F55C08[count] * sizeof(Vertex)) +
                (D_overlay_36_00000730_1F55C48[count] * sizeof(Triangle));
    rl_gfxBase[0] = (Gfx *) mmAlloc(totalSize, LIST_COLOUR_TAG_0);
    rl_mtxBase[0] = (Mtx *) ((u8 *) rl_gfxBase[0] + (D_overlay_36_000006D0_1F55BE8[count] * sizeof(Gfx)));
    rl_vtxBase[0] = (Vertex *) ((u8 *) rl_mtxBase[0] + (D_overlay_36_00000710_1F55C28[count] * sizeof(Mtx)));
    rl_polBase[0] = (Triangle *) ((u8 *) rl_vtxBase[0] + (D_overlay_36_000006F0_1F55C08[count] * sizeof(Vertex)));
    rl_gfxBase[1] = (Gfx *) mmAlloc(totalSize, LIST_COLOUR_TAG_1);
    rl_mtxBase[1] = (Mtx *) ((u8 *) rl_gfxBase[1] + (D_overlay_36_000006D0_1F55BE8[count] * sizeof(Gfx)));
    rl_vtxBase[1] = (Vertex *) ((u8 *) rl_mtxBase[1] + (D_overlay_36_00000710_1F55C28[count] * sizeof(Mtx)));
    rl_polBase[1] = (Triangle *) ((u8 *) rl_vtxBase[1] + (D_overlay_36_000006F0_1F55C08[count] * sizeof(Vertex)));
    rl_MAX_gfx = D_overlay_36_000006D0_1F55BE8[count];
    rl_MAX_mtx = D_overlay_36_00000710_1F55C28[count];
    rl_MAX_pol = D_overlay_36_00000730_1F55C48[count];
    rl_MAX_vtx = D_overlay_36_000006F0_1F55C08[count];
}
