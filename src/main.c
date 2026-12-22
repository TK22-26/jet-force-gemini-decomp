#include "types.h"
#include "main.h"
#include "audio.h"
#include "audiomgr.h"
#include "boot.h"
#include "camera.h"
#include "charControl.h"
#include "common.h"
#include "diRcpTrace.h"
#include "diprint.h"
#include "font.h"
#include "fx.h"
#include "gameVi.h"
#include "joy.h"
#include "level.h"
#include "memory.h"
#include "menu.h"
#include "mips.h"
#include "osBootRamTest.h"
#include "overlays/overlay12.h"
#include "overlays/overlay36.h"
#include "pi.h"
#include "rcpFast3d.h"
#include "runLink.h"
#include "rzip.h"
#include "saves.h"
#include "sched.h"
#include "stdio.h"
#include "weather.h"

#if defined(VERSION_pal)
#define MAIN_TRACE_LINE(usLine, palLine, jpLine) (palLine)
extern s8 D_800FE70B;
extern u8 D_800FE70C;
#elif defined(VERSION_jpn)
#define MAIN_TRACE_LINE(usLine, palLine, jpLine) (jpLine)
extern s32 D_800A317C;
void fontTickGlyphCache(void);
void mainFollowLevelRoute(void);
#else
#define MAIN_TRACE_LINE(usLine, palLine, jpLine) (usLine)
#endif

#ifdef VERSION_kiosk
const char D_800ACDB0[] = "1.1723";
const char D_800ACDB8[] = "19/08/99 15:26";
const char D_800ACDC8[] = "jpegg";
const char D_800ACDD0[] = "null";
const char D_800ACDD8[] = "setting up";
const char D_800ACDE4[] = "freeing";
const char D_800ACDEC[] = "processing";
const char D_800ACDF8[] = "exploding";
const char D_800ACE04[] = "WARNING: couldn't find 'ra=0x666' in function %d\n";
const char D_800ACE38[] = "main/main.c";
const char D_800ACE44[] = "main/main.c";
const char D_800ACE50[] = "main/main.c";
const char D_800ACE5C[] = "main/main.c";
const char D_800ACE68[] = "main/main.c";
const char D_800ACE74[] = "main/main.c";
const char D_800ACE80[] = "Change: L %d, R %d >> L %d, R %d  (%d)\n";
const char D_800ACEA8[] = "SYNC\n";
const char D_800ACEB0[] = "Char Flag %d\n";
const char D_800ACEC0[] = "Char Flag %d\n";
const char D_800ACED0[] = "Saving Game %d\n";
const char D_800ACEE0[] = "Canyon";
const char D_800ACEE8[] = "Asteroid";
const char D_800ACEF4[] = "Mizar";
const char D_800ACEFC[] = "Ichor";
const char D_800ACF04[] = "Alien Cave";
const char D_800ACF10[] = "Swamp";
const char D_800ACF18[] = "Sekhmet Battleship";
const char D_800ACF2C[] = "Dune";
const char D_800ACF34[] = "SS Anubis";
const char D_800ACF40[] = "Spawn Ship";
const char D_800ACF4C[] = "Goldwood Forest";
const char D_800ACF5C[] = "Goldwood Quarry";
const char D_800ACF6C[] = "Spacestation";
const char D_800ACF7C[] = "Water ruin";
const char D_800ACF88[] = "Walkway";
const char D_800ACF90[] = "Multi";
const char D_800ACF98[] = "Old";
const char D_800ACF9C[] = "Baddy Test";
const char D_800ACFA8[] = "Canyon Mine";
const char D_800ACFB4[] = "Sub-Worlds";
const char D_800ACFC0[] = "GIRL";
const char D_800ACFC8[] = "BOY";
const char D_800ACFCC[] = "DOG";
const char D_800ACFD0[] = "GIRL HOVERSHIP";
const char D_800ACFE0[] = "POWERGIRL";
const char D_800ACFEC[] = "POWERBOY";
const char D_800ACFF8[] = "POWERDOG";
const char D_800AD004[] = "ANT HOVERSHIP";
const char D_800AD014[] = "CHEATS OFF";
const char D_800AD020[] = "CHEATS ON";
const char D_800AD02C[] = "GOLDWOOD Area 1";
const char D_800AD03C[] = "SS ANUBIS Maze";
const char D_800AD04C[] = "SS ANUBIS Floyd";
const char D_800AD05C[] = "CERULEAN Colony";
const char D_800AD06C[] = "ICHOR Military Base";
const char D_800AD080[] = "MIZARS PALACE";
const char D_800AD090[] = "WALKWAY Sequence";
const char D_800AD0A4[] = "ALIEN CAVES";
const char D_800AD0B0[] = "WATER RUIN";
const char D_800AD0BC[] = "PISTOL";
const char D_800AD0C4[] = "HOMING MISSILE";
const char D_800AD0D4[] = "MACHINE GUN";
const char D_800AD0E0[] = "SHOT GUN";
const char D_800AD0EC[] = "SHRINK BEAM";
const char D_800AD0F8[] = "ROCKET";
const char D_800AD100[] = "FLAMETHROWER";
const char D_800AD110[] = "GRENADE";
const char D_800AD118[] = "SHIRUKEN";
const char D_800AD124[] = "FISH FOOD";
const char D_800AD130[] = "PROXIMITY MINE";
const char D_800AD140[] = "TIMED MINE";
const char D_800AD14C[] = "REMOTE MINE";
const char D_800AD158[] = "FLARE";
const char D_800AD160[] = "CLUSTER BOMB";
// const char D_800AD170[] = "%5d  %5d  %5d\n";
// const char D_800AD180[] = "FREE %d";
// const char D_800AD188[] = "%d K";
#else
#ifdef VERSION_pal
const char D_800AC4D0_AD0D0[] = "1.1896";
const char D_800AC4D8_AD0D8[] = "24/09/99 12:09";
const char D_800AC4E8_AD0E8[] = "pmountain";
#elif defined(VERSION_jpn)
const char D_800AC4D0_AD0D0[] = "1.1908";
const char D_800AC4D8_AD0D8[] = "21/10/99 14:18";
const char D_800AC4E8_AD0E8[] = "ainnes";
#else
const char D_800AC4D0_AD0D0[] = "1.1848";
const char D_800AC4D8_AD0D8[] = "04/09/99 20:40";
const char D_800AC4E8_AD0E8[] = "jpegg";
#endif
const char D_800AC4F0_AD0F0[] = "null";
const char D_800AC4F8_AD0F8[] = "setting up";
const char D_800AC504_AD104[] = "freeing";
const char D_800AC50C_AD10C[] = "processing";
const char D_800AC518_AD118[] = "exploding";
const char D_800AC524_AD124[] = "%d\n";
const char D_800AC528_AD128[] = "WARNING: couldn't find 'ra=0x666' in function %d\n";
#endif

/* Overlay numbers used with runlinkIsModuleLoaded / runlinkFreeCode */
#define OVERLAY_REFRACT 2
#define OVERLAY_SQUADS 3
#define OVERLAY_WEATHER 5
#define OVERLAY_HINTTEXT 7
#define OVERLAY_BLOOD 8
#define OVERLAY_SPARK 10
#define OVERLAY_SPLINECAM 11
#define OVERLAY_PAUSE 19
#define OVERLAY_ROBOT 22
#define OVERLAY_DAY 23
#define OVERLAY_PARTINIT 26
#define OVERLAY_MAININIT 36
#define OVERLAY_MANTIS 39

/* Entry of the Z buffer visibility check list. Size: 8 bytes */
typedef struct ZBCheckEntry {
    /* 0x00 */ s16 x;
    /* 0x02 */ s16 y;
    /* 0x04 */ s8 unk4;
    /* 0x05 */ s8 width;
    /* 0x06 */ s8 height;
    /* 0x07 */ s8 visible;
} ZBCheckEntry;

/* Level started from the title page for a given set of global flags. Size: 4 bytes */
typedef struct TitlePageLevel {
    /* 0x00 */ s16 level;
    /* 0x02 */ u16 mask;
} TitlePageLevel;

extern Gfx *gfx;
extern Mtx *mtx;
extern Vertex *vtx;
extern Triangle *pol;
extern Gfx *gfxBase[2];
extern Mtx *mtxBase[2];
extern Vertex *vtxBase[2];
extern Triangle *polBase[2];
extern s32 MAX_gfx;
extern s32 MAX_mtx;
extern s32 MAX_vtx;
extern s32 MAX_pol;
extern s32 frame;
extern s32 delayDat;

extern ZBCheckEntry D_800FD750_B3AA0[8];
extern s32 D_800A3378_A3F78; // Number of active entries in D_800FD750_B3AA0
extern TitlePageLevel D_800A337C_A3F7C[];

extern s32 areaTitlePrintTimer;
extern s16 continues;
extern s16 D_800FD7A4_B3AF4;
extern s16 D_800FD794_B3AE4;
extern s16 D_800FD796_B3AE6;
extern s16 D_800FD798_B3AE8;
extern s16 D_800FD79A_B3AEA;
extern s16 D_800FD79C_B3AEC;
extern s16 D_800FD79E_B3AEE;
extern s16 D_800FD7A0_B3AF0;
extern s16 D_800FD7A2_B3AF2;
extern s16 D_800A3234_A3E34;
extern s16 levelId;
extern u8 gameInWindow;
extern u8 D_800A4FB0_A5BB0;
extern u8 D_800A507C_A5C7C;
extern s32 D_800FD7C8_B3B18;
extern s32 D_800F6F54_B1794;

extern s16 D_800A3244_A3E44;
extern s16 D_800A324C_A3E4C;
extern s16 D_800A3258_A3E58;
extern s16 D_800A3264_A3E64;
extern s16 D_800A3268_A3E68;
extern s16 D_800A3270_A3E70;
extern s16 D_800A3274_A3E74;
extern s16 D_800A3278_A3E78;
extern s16 D_800A327C_A3E7C;
extern s8 D_800A3284_A3E84;
extern s8 D_800A3288_A3E88;
extern s8 D_800A3294_A3E94; // Frames left before the level changes
extern s8 D_800A3298_A3E98; // A level is loaded
extern s8 D_800A329C_A3E9C;
extern s32 D_800A32AC_A3EAC;
extern s8 D_800A32C4_A3EC4;
extern UnkScreenStruct D_800A32EC_A3EEC;
extern UnkScreenStruct D_800A32F4_A3EF4;
extern UnkScreenStruct D_800A32FC_A3EFC;
extern UnkScreenStruct D_800A3304_A3F04;
extern s16 D_800A3314_A3F14[4];
extern s32 D_800A3328_A3F28;
extern s32 D_800A332C_A3F2C;
extern s32 D_800A3330_A3F30;

extern u8 cooperativeGame;
extern u8 robotMission;
extern u8 racingCharacter;
extern s16 racingReturnLevel;
extern s8 raceGameIDNumber;
extern s32 blurOn;
extern s16 fadeCount;
extern s32 dayfactor;
extern Object *arcadeScreen;
extern s32 AllowSelfDestructing;
extern u8 D_800A3377_A3F77;

s32 mainGetGameFlag(s32 flag);
void mainSetLevelWorld(s32 character, s32 level, s32 world);
void mainSetPauseMode(s32 mode);
void mainResetRegion(void);
s32 mainDemoOnly(void);
void debug_print_memory(void);

void amAudioTick(u8);
void amTuneSetFade(f32 fade, u8 volume);
void amWaitForMidiSync(void);
struct AnimObject *animseqCamera(s32, Camera *);
void animseqUpdate(s32);
void camGetUserView(s32 camNo, s32 *x1, s32 *y1, s32 *x2, s32 *y2);
void camInit(s32);
s32 camIsUserView(s32 camNo);
void camSetUserView(s32 camNo, s32 x1, s32 y1, s32 x2, s32 y2);
void camTick(s32);
s32 diCpuTraceGetFault(void);
void diCpuTraceTick(s32);
void drawClearScreen(Gfx **, Mtx **, Vertex **);
s32 updateClearScreen(s32);
void explosionFlushBlasts(void);
void frontDemoMessage(Gfx **, s32);
s32 frontGetLevelScreenMode(s32);
void frontSetMode(s32);
s32 frontUpdate(Gfx **, Mtx **, Vertex **, Triangle **, s32);
void fxGenerateTextures(void);
void fxInitLines(void);
void fxOutputLines(void);
void fxUnQueueScreenEffect(Gfx **);
void mmFlushFreeStack(void);
s32 objCutCameraActive(void);
void objDoFrees(void);
void objObjectsCutCameraTick(s32);
void objObjectsPauseTick(void);
void objObjectsTick(s32);
void objResetAnimModels(s32);
void partFreeLib(void);
void partUpdateParticles(s32);
void prnBorder(Gfx **);
void rcpClearScreen(Gfx **, Mtx **, s32);
s32 rcpFast3d(Gfx *, Gfx *, s32, void *);
void rcpInitSp(Gfx **);
void rcpSetBorderColour(s32, s32, s32);
void rumbleRumbles(s32);
void subtitlesFree(void);
void subtitlesInit(void);
void subtitlesTick(s32);
void trackDraw(Gfx **, Mtx **, Vertex **, Triangle **, s32);
void trackUpdateFX(s32);
void trackUpdateLighting(s32, s32);
void trackUpdateTextureScroll(void);

/* Overlay functions */
void animseqUpdateNoisyFade(s32);
void arcadeDrawScreen(Gfx **, Mtx **, Vertex **, Object *);
void bloodSpurtFreeLib(void);
void blurTask(void);
void blurUpdate(s32);
void dayUpdate(s32);
void frontDisplayRegion(Gfx **, s32, s32, s32, s32);
void frontShowRegionStats(void);
void hinttextFree(void);
void hinttextUpdate(Gfx **, s32);
void listReallocate(s32);
void mantisLightingUpdate(s32);
void multiPlayerPauseInit(void);
void partSetupLib(s32, s32, s32, s32, s32, s32, s32);
void pauseInit(s32);
void pauseUpdate(Gfx **, Mtx **, Vertex **, s32);
void racingInGameEnd(void);
void racingInGameStart(s32);
Vec3f *rainActive(void);
void rainDraw(u16 *, s32, s32, f32, f32);
void refractOutput(void);
void refractTick(void);
void robotDisplay(Gfx **, Mtx **, s32);
void robotMissionFree(void);
void robotPauseInit(void);
void robotPauseUpdate(void);
void sparkFreeAll(void);
void splinecamFree(void);
void splinecamSetup(void);
void squadsModuleTick(s32);
Vec3f *starfieldActive(void);
void starfieldMove(f32, f32, f32, s32);

void mainUpdateZBCheck(void);
void mainCPUeffects(u16 *screen, s32 updateRate);
void mainUpdateRegionTitle(s32 updateRate);
void mainUpdateGameWindow(s32 updateRate);
void mainUpdateStartupSettings(s32 updateRate);
void mainUpdateAndDrawWorld(s32 updateRate);
s32 mainGetRestartLevelOverride(s16 level, s16 *nextLevel, s16 *arg2, s16 *animGroup, s16 *region);

#define GAME_FLAG_COUNT 1152

/* Weapon definition, returned by controlGetWeaponDef */
typedef struct WeaponDef {
    /* 0x00 */ u8 pad0[3];
    /* 0x03 */ u8 unk3;
    /* 0x04 */ u8 pad4[0x24 - 0x4];
    /* 0x24 */ s16 unk24;
    /* 0x26 */ u8 pad26[2];
    /* 0x28 */ s16 unk28;
} WeaponDef;

extern s32 D_800A32C8_A3EC8; // One bit for each character whose items changed
extern s8 *tribaltable;      // Number of tribals in each region

Object *objGetPlayerNo(s32 playerNo);
void mainSaveGlobalFlags(void);

void mainThread(UNUSED void *unused) {
    // The original cartridge clears RAM on an unsupported TV system.
#ifdef VERSION_pal
    if (osTvType != OS_TV_TYPE_PAL) {
#elif defined(VERSION_jpn)
    if (osTvType == OS_TV_TYPE_PAL || osTvType == OS_TV_TYPE_MPAL) {
#else
    if (osTvType == OS_TV_TYPE_PAL) {
#endif
        s32 i = 0;
        while (1) {
            ((vu32 *) (RAM_END))[--i] = (u32) 0;
        }
    }
    D_800A331C_A3F1C = osBootRamTest1_6105();
    D_800A3320_A3F20 = osBootRamTest2_6105();
    mainInitGame();
    load_save_flags = joyRead(load_save_flags, 0);
    D_800FD7D0_B8010 = 0;
    mainGameMode = 6;
    mainChangeLevel(0, D_800A3260_A3E60, 0, 0, 1, 0);
#ifdef VERSION_kiosk
    mainUpdateLevelChange(0x1E);
    while (1) {
        if (mainResetPressed()) {
            rumbleKill();
            amStop();
            osViBlack(TRUE);
            __osSpSetStatus(SP_SET_HALT | SP_CLR_INTR_BREAK | SP_CLR_YIELD | SP_CLR_YIELDED | SP_CLR_TASKDONE |
                            SP_CLR_RSPSIGNAL | SP_CLR_CPUSIGNAL | SP_CLR_SIG5 | SP_CLR_SIG6 | SP_CLR_SIG7);
            osDpSetStatus(DPC_SET_XBUS_DMEM_DMA | DPC_CLR_FREEZE | DPC_CLR_FLUSH | DPC_CLR_TMEM_CTR | DPC_CLR_PIPE_CTR |
                          DPC_CLR_CMD_CTR | DPC_CLR_CMD_CTR);
            while (1) {} // Infinite loop
        }
        mainRunGameFrame();
        // Toggle ALL_TRIBALS_RESCUED flag on/off with L/R triggers for testing purposes
        if (joyGetPressed(1) & L_TRIG) {
            mainSetGameFlag(ALL_TRIBALS_RESCUED, 1);
        }
        if (joyGetPressed(1) & R_TRIG) {
            mainSetGameFlag(ALL_TRIBALS_RESCUED, 0);
        }
        bootCheckStack();
    }
#else
    while (1) {
        mainPreNMI();
        mainRunGameFrame();
        bootCheckStack();
    }
#endif
}

#if defined(VERSION_us) || defined(VERSION_pal) || defined(VERSION_jpn)
void viReset(void);
extern s32 D_800A3290_A3E90;

void mainPreNMI(void) {
    OSTime time;

    if (mainResetPressed()) {
        amStop();
        if (D_800A3290_A3E90 != 0) {
            osSetTime(0);
            time = osGetTime();
            while (time < 2272727) {
                time = osGetTime();
            }
        }
        __osSpSetStatus(SP_SET_HALT | SP_CLR_INTR_BREAK | SP_CLR_YIELD | SP_CLR_YIELDED | SP_CLR_TASKDONE |
                        SP_CLR_RSPSIGNAL | SP_CLR_CPUSIGNAL | SP_CLR_SIG5 | SP_CLR_SIG6 | SP_CLR_SIG7);
        osDpSetStatus(DPC_SET_XBUS_DMEM_DMA | DPC_CLR_FREEZE | DPC_CLR_FLUSH | DPC_CLR_TMEM_CTR | DPC_CLR_PIPE_CTR |
                      DPC_CLR_CMD_CTR | DPC_CLR_CMD_CTR);
        viReset();
        rumbleKill(1);
        rumbleTick(2);
        rumbleTick(2);
        rumbleTick(2);
        while (1) {} // Infinite loop
    }
}
#endif

// u32 *functionsForRevealReturnAddresses[] = {
//     mmAlloc, mmAlloc2, mmFree, mmAllocAtAddr, modMakeLimbModel
// };

extern MipsInstruction *functionsForRevealReturnAddresses[5];

/**
   Search through a given list of functions for an instruction that has the value 0x666 in the immediate field of an
   addiu instruction

   For example, it will find: `addiu $t6, zero, 0x666` and replace it with `or $t6, $ra, $zero`

   The 0x666 value is defined as a volatile value in the functions and is used to send the return address to
   `runlinkGetAddressInfo`

   This is used to get data like address, module ID, module address, and symbol name for the
   overlay that has allocated the memory.

    This is doing live runtime patching of the code in memory. Verified with debugger.
 */
void RevealReturnAddresses(void) {
    MipsInstruction *instr;
    s32 i;
    s32 j;

    // Loops backwards through the list of functions.
    i = 5;
    while (i--) {
        instr = functionsForRevealReturnAddresses[i];
        // Loop through the first several instructions of the function
        // looking for an addiu instruction that is adding 0x666
        j = 64;
        while (j--) {
            if (instr->addiu.opcode == ADDIU_OPCODE && instr->addiu.immediate == ADDRESS_CANARY) {
                instr->shiftEncoding.opcode = SLL_OPCODE;
                instr->shiftEncoding.sourceRegister = RA_REG;
                instr->shiftEncoding.destinationRegister = instr->addiu.targetRegister;
                instr->shiftEncoding.targetRegister = ZERO_REG;
                instr->shiftEncoding.shiftAmount = 0;
                instr->shiftEncoding.function = OR_OPCODE;
                osWritebackDCache(instr, sizeof(MipsInstruction));
                osInvalICache(instr, sizeof(MipsInstruction));
                break;
            }
            instr++;
        }
    }
}

#ifdef VERSION_kiosk
void mainInitGame(void) {
    s32 viMode;

    RevealReturnAddresses();
    mmInit();
    securitybuffer = mmAlloc(16, COLOUR_TAG_GREY);
    rzipInit();
    D_800FD7BC_B3B0C = 0;

    if (osTvType == OS_TV_TYPE_PAL) {
        viMode = OS_VI_PAL_LPN1;
    } else if (osTvType == OS_TV_TYPE_NTSC) {
        viMode = OS_VI_NTSC_LPN1;
    } else if (osTvType == OS_TV_TYPE_MPAL) {
        viMode = OS_VI_MPAL_LPN1;
    }
    osCreateScheduler(&sc, &Time, 13, viMode, 1);
    viInit(&sc);
    piInit();
    rcpInit(&sc);
    runlinkInitialise();
    mainInitRlo();
    runlinkFreeCode(0x24);
}
#else
void mainInitGame(void) {
    s32 viMode;

    if (osTvType == OS_TV_TYPE_PAL) {
        viMode = OS_VI_PAL_LPN1;
    } else if (osTvType == OS_TV_TYPE_NTSC) {
        viMode = OS_VI_NTSC_LPN1;
    } else if (osTvType == OS_TV_TYPE_MPAL) {
        viMode = OS_VI_MPAL_LPN1;
    }
    osCreateScheduler(&sc, &Time, 13, viMode, 1);
    RevealReturnAddresses();
    mmInit();
    rzipInit();
    securitybuffer = mmAlloc(64, COLOUR_TAG_GREY);
    D_800FD7BC_B3B0C = 0;
    D_800A3530_A4130 = 1;
    viInit(&sc);
    mainPreNMI();
    piInit();
    mainPreNMI();
    rcpInit(&sc);
    mainPreNMI();
    runlinkInitialise();
    mainPreNMI();
    D_800A3290_A3E90 = 1;
    mainInitRlo();
    mainPreNMI();
    runlinkFreeCode(0x24);
    D_800A3530_A4130 = 0;
}
#endif

// Fades out the name of the region
void mainUpdateRegionTitle(s32 updateRate) {
    s32 alpha;

    if (updateRate < areaTitlePrintTimer) {
        areaTitlePrintTimer -= updateRate;
        alpha = areaTitlePrintTimer * 4;
        if (alpha > 255) {
            alpha = 255;
        }
        frontDisplayRegion(&gfx, D_800FD7A4_B3AF4, levelGetWorld(D_800A323C_A3E3C), continues, alpha);
    } else {
        areaTitlePrintTimer = 0;
    }
}

// main_game_loop in DKR
void mainRunGameFrame(void) {
    s32 *src;
    s32 *dst;
    s32 i;

    if (blurOn) {
        blurUpdate(0);
    }
    osSetTime(0);
    if (D_800A32AC_A3EAC == 8) {
        gfx = gfxBase[frame];
        segSetBase(&gfx, 0, 0);
        segSetBase(&gfx, 1, (s32) currentScreen);
        segSetBase(&gfx, 2, (s32) otherZbuf);
        segSetBase(&gfx, 4, (s32) currentScreen - 0x500);
    }
    rcpFast3d(gfxBase[frame], gfx, 0, currentScreen);
    if (blurOn) {
        blurTask();
    }
    frame ^= 1;
    diRcpTraceReset();
    gfx = gfxBase[frame];
    mtx = mtxBase[frame];
    vtx = vtxBase[frame];
    pol = polBase[frame];
    diRcpTrace(gfx, "main/main.c", MAIN_TRACE_LINE(902, 925, 912));
    segSetBase(&gfx, 0, 0);
    segSetBase(&gfx, 1, (s32) otherScreen);
    segSetBase(&gfx, 2, (s32) otherZbuf);
    segSetBase(&gfx, 4, (s32) otherScreen - 0x500);
    rcpInitSp(&gfx);
    rcpInitDp(&gfx);
    if (frontMenuFrameTrackDrawingOn()) {
        if (gameInWindow) {
            camSetUserView(0, mainGameWindowSizeX1, mainGameWindowSizeY1, mainGameWindowSizeX2, mainGameWindowSizeY2);
            camEnableUserView(0, 1);
            rcpSetBorderColour(0, 0, 0);
        }
        rcpClearScreen(&gfx, &mtx, 1);
        camDisableUserView(0, 1);
    }
    load_save_flags = joyRead(load_save_flags, delayDat);
    diCpuTraceGetFault();
    if (mainGameMode == 5) {
        diCpuTraceTick(delayDat);
    } else {
        mainUpdateAndDrawWorld(delayDat);
        if (mainGameMode == 6) {
            mainUpdateStartupSettings(delayDat);
        }
    }
    fxUnQueueScreenEffect(&gfx);
    if (D_800FD7BD_B3B0D == 1) {
        if (robotMission) {
            robotPauseUpdate();
        } else if (runlinkIsModuleLoaded(OVERLAY_PAUSE)) {
            pauseUpdate(&gfx, &mtx, &vtx, delayDat);
        }
    } else {
        mainUpdateRegionTitle(delayDat);
    }
    frontUpdate(&gfx, &mtx, &vtx, &pol, delayDat);
    if (runlinkIsModuleLoaded(OVERLAY_ROBOT)) {
        robotDisplay(&gfx, &mtx, delayDat);
    }
    amAudioTick(D_800A3377_A3F77);
    diPrintfAll(&gfx);
    if (debugMenuEnable) {
        debug_print_memory();
    }
    fontWindowsDraw(&gfx, &mtx, &vtx);
    fontWindowDisable(4);
    fontWindowFlushStrings(4);
    if (updateClearScreen(delayDat)) {
        drawClearScreen(&gfx, &mtx, &vtx);
    }
    if (D_800FD7D0_B8010 >= 8 && mainDemoOnly()) {
        frontDemoMessage(&gfx, delayDat);
    }
    diRcpTrace(gfx, "main/main.c", MAIN_TRACE_LINE(1099, 1121, 1108));
    gDPFullSync(gfx++);
    gSPEndDisplayList(gfx++);
    if (runlinkIsModuleLoaded(OVERLAY_REFRACT) && !fxFadeOn()) {
        refractTick();
    }
    camTick(delayDat);
    camUserViewTick();
    mainUpdateGameWindow(delayDat);
    if (fadeCount) {
        animseqUpdateNoisyFade(delayDat);
    }
    if (runlinkIsModuleLoaded(OVERLAY_DAY) && !mainGetPauseMode()) {
        dayUpdate((delayDat * dayfactor) >> 8);
    }
    if (runlinkIsModuleLoaded(OVERLAY_MANTIS)) {
        mantisLightingUpdate(delayDat);
    }
    D_800A32AC_A3EAC = rcpWaitDP();
    mainUpdateZBCheck();
    mainCPUeffects((u16 *) currentScreen, delayDat);
    trackUpdateTextureScroll();
    trackUpdateLighting(1, delayDat);
#ifdef VERSION_jpn
    fontTickGlyphCache();
#endif
    runlinkTick();
    mmFreeTick();
    if (D_800A332C_A3F2C) {
        u32 width;
        u32 height;

        viGetCurrentSize((s32 *) &width, (s32 *) &height);
        src = currentScreen;
        dst = otherScreen;
        i = (width * height) >> 1;
        while (i--) {
            *dst++ = *src++;
        }
    }
    D_800A3330_A3F30 -= delayDat;
    if (D_800A3330_A3F30 < 0) {
        D_800A3330_A3F30 = 0;
    }
    D_800A332C_A3F2C = 0;
    if (gfx - gfxBase[frame] > MAX_gfx) {
        D_800A332C_A3F2C = 1;
    }
    if (mtx - mtxBase[frame] > MAX_mtx) {
        D_800A332C_A3F2C = 1;
    }
    if (vtx - vtxBase[frame] > MAX_vtx) {
        D_800A332C_A3F2C = 1;
    }
    if (pol - polBase[frame] > MAX_pol) {
        D_800A332C_A3F2C = 1;
    }
    if (D_800A332C_A3F2C) {
        gfx = gfxBase[frame];
        gDPFullSync(gfx++);
        gSPEndDisplayList(gfx++);
#ifdef VERSION_pal
        D_800A3330_A3F30 = 50;
#else
        D_800A3330_A3F30 = 60;
#endif
    }
    delayDat = i = viFrameSync(D_800A32AC_A3EAC);
    if (D_800A32C4_A3EC4) {
        viFrameRateReset();
        delayDat = 2;
    } else if (i > 6) {
        delayDat = 6;
    }
    mainUpdateLevelChange(delayDat);
}

// Adds a square to the list of areas that are tested against the Z buffer, clipped to the screen
s32 mainAddZBCheck(s32 x, s32 y, s32 radius) {
    s32 x1;
    s32 y1;
    s32 x2;
    s32 y2;
    s32 index;
    s32 width;
    s32 height;

    viGetCurrentSize(&width, &height);
    index = -1;
    if (D_800A3378_A3F78 < 8) {
        x2 = x + radius;
        y2 = y + radius;
        if (x2 >= 0 && y2 >= 0) {
            x1 = x - radius;
            y1 = y - radius;
            if (x1 < width && y1 < height) {
                if (x1 < 0) {
                    x1 = 0;
                }
                if (y1 < 0) {
                    y1 = 0;
                }
                if (x2 >= width) {
                    x2 = width - 1;
                }
                if (y2 >= height) {
                    y2 = height - 1;
                }
                index = D_800A3378_A3F78++;
                D_800FD750_B3AA0[index].x = x1;
                D_800FD750_B3AA0[index].y = y1;
                D_800FD750_B3AA0[index].width = x2 - x1 + 1;
                D_800FD750_B3AA0[index].height = y2 - y1 + 1;
            }
        }
    }
    return index;
}

void mainUpdateZBCheck(void) {
    ZBCheckEntry *entry;
    s32 i;
    s32 x;
    s32 y;
    s32 width;
    s32 height;
    u16 *zbuf;
    s32 visible;

    viGetCurrentSize(&width, &height);
    entry = D_800FD750_B3AA0;
    i = 8;
    while (i--) {
        visible = 1;
        if (D_800A3378_A3F78 > 0) {
            D_800A3378_A3F78--;
            zbuf = (entry->y * width + entry->x) + (u16 *) otherZbuf;
            y = entry->height;
            while (y--) {
                x = entry->width;
                while (x--) {
                    if ((zbuf[x] & 0xFFFC) == 0xFFFC) {
                        visible = 0;
                        goto done;
                    }
                }
                zbuf += width;
            }
        }
    done:
        entry->visible = visible;
        entry++;
    }
}

s8 mainGetZBCheck(s32 arg0) {
    if ((arg0 < 0) || (arg0 >= 8)) {
        return 1;
    }
    return D_800FD757_B7F97[arg0].ZBCheck;
}

void mainCPUeffects(u16 *screen, UNUSED s32 updateRate) {
    s32 width;
    u32 height;
    s32 x1;
    s32 y1;
    s32 x2;
    s32 y2;

    viGetCurrentSize(&width, (s32 *) &height);
    if (camIsUserView(0)) {
        camGetUserView(0, &x1, &y1, &x2, &y2);
        screen = &screen[y1 * width];
        height = y2 - y1 + 1;
    }
    if (!fxFadeOn() && runlinkIsModuleLoaded(OVERLAY_WEATHER) && rainActive()) {
        if (D_801008B4_BB0F4 > 0 && height >= (u32) D_801008B4_BB0F4) {
            rainDraw(screen, width, D_801008B4_BB0F4, 256.0f, rainDensity());
        }
        D_801008B4_BB0F4 = height;
    }
    fxGenerateTextures();
    if (runlinkIsModuleLoaded(OVERLAY_REFRACT) && !fxFadeOn()) {
        refractOutput();
    }
    if (!fxFadeOn()) {
        fxOutputLines();
    } else {
        fxInitLines();
    }
}

void mainSetGameWindow(s32 x1, s32 y1, s32 x2, s32 y2, s32 newX1, s32 newY1, s32 newX2, s32 newY2, s32 duration) {
    D_800FD794_B3AE4 = x1;
    D_800FD796_B3AE6 = y1;
    D_800FD798_B3AE8 = x2;
    D_800FD79A_B3AEA = y2;
    D_800FD79C_B3AEC = newX1;
    D_800FD79E_B3AEE = newY1;
    D_800FD7A0_B3AF0 = newX2;
    D_800FD7A2_B3AF2 = newY2;
    if (duration < 0) {
        D_800A3234_A3E34 = -duration;
        levelId = 1;
    } else {
        D_800A3234_A3E34 = duration;
        levelId = 0;
    }
    D_800A3230_A3E30 = D_800A3234_A3E34;
}

void mainUpdateGameWindow(s32 updateRate) {
    s32 fraction;

    if (D_800A3230_A3E30) {
        mainGameWindowSizeX1 = D_800FD79C_B3AEC;
        mainGameWindowSizeY1 = D_800FD79E_B3AEE;
        mainGameWindowSizeX2 = D_800FD7A0_B3AF0;
        mainGameWindowSizeY2 = D_800FD7A2_B3AF2;
        D_800A3230_A3E30 -= updateRate;
        if (D_800A3230_A3E30 > 0) {
            fraction = (D_800A3230_A3E30 << 16) / D_800A3234_A3E34;
            mainGameWindowSizeX1 += ((D_800FD794_B3AE4 - D_800FD79C_B3AEC) * fraction) >> 16;
            mainGameWindowSizeY1 += ((D_800FD796_B3AE6 - D_800FD79E_B3AEE) * fraction) >> 16;
            mainGameWindowSizeX2 += ((D_800FD798_B3AE8 - D_800FD7A0_B3AF0) * fraction) >> 16;
            mainGameWindowSizeY2 += ((D_800FD79A_B3AEA - D_800FD7A2_B3AF2) * fraction) >> 16;
        } else {
            D_800A3230_A3E30 = 0;
        }
    }
    gameInWindow = D_800A3230_A3E30 != 0 || levelId == 0;
}

s16 mainGameWindowChanging(void) {
    return D_800A3230_A3E30;
}

void mainGameWindowSize(s32 *x1, s32 *y1, s32 *x2, s32 *y2) {
    *x1 = mainGameWindowSizeX1;
    *y1 = mainGameWindowSizeY1;
    *x2 = mainGameWindowSizeX2;
    *y2 = mainGameWindowSizeY2;
}

void mainUpdateStartupSettings(UNUSED s32 updateRate) {
    s32 i;
    s32 buttons;

    for (i = 0, buttons = 0; i < 4; i++) { buttons |= joyGetButtons(i) & START_BUTTON; }
    if (buttons) {
        D_800A4FB0_A5BB0 = 1;
    }
    D_800FD7D0_B8010++;
    if (D_800FD7D0_B8010 >= 10) {
        frontSetLanguage(frontGetLanguage());
        frontSetScreenMode(frontGetScreenMode());
        frontSetWideAdjust(frontGetWideAdjust());
        frontSetStereoMode(frontGetStereoMode());
        frontSetSfxVolume(frontGetSfxVolume());
        frontSetBgmVolume(frontGetBgmVolume());
        frontStoreScreenMode();
        mainFrontInit(2, 0, 0);
    }
}

// PauseGame happens here, right when the rumblekill is called
void mainUpdateAndDrawWorld(s32 updateRate) {
    s32 cutCamera;
#ifdef VERSION_jpn
    s32 buttonsHeld[1]; // Keep the accumulated mask in the original stack slot.
#else
    volatile s32 buttonsHeld; // Never read, but kept in memory
#endif
    s32 buttonsPressed;
    s32 numPlayers;
    s32 pausePlayer;
    s32 i;
    LevelHeader *level;

    level = levelGetLevel();
    D_800F6F54_B1794 = 1;
    if (runlinkIsModuleLoaded(OVERLAY_WEATHER) && starfieldActive() && !D_800FD7BD_B3B0D) {
        starfieldMove(0.0f, 0.0f, -2.0f, updateRate);
    }
#ifdef VERSION_jpn
    buttonsHeld[0] = 0;
#else
    buttonsHeld = 0;
#endif
    buttonsPressed = 0;
    pausePlayer = -1;
    i = 0;
    if (cooperativeGame && robotMission) {
        numPlayers = 2;
    } else if (multiPlayerGame) {
        numPlayers = numberOfPlayers;
    } else {
        numPlayers = 1;
    }
    for (; i < numPlayers; i++) {
#ifdef VERSION_jpn
        buttonsHeld[0] |= joyGetButtons(i);
#else
        buttonsHeld |= joyGetButtons(i);
#endif
        buttonsPressed |= joyGetPressed(i);
        if (buttonsPressed & START_BUTTON) {
            pausePlayer = i;
        }
    }
    diRcpTrace(gfx, "main/main.c", MAIN_TRACE_LINE(1582, 1604, 1638));
    objResetAnimModels(updateRate);
    cutCamera = objCutCameraActive();
    AllowSelfDestructing = TRUE;
    if (!D_800FD7BD_B3B0D && !D_800A3328_A3F28 && !cutCamera) {
        Time += updateRate;
        animseqUpdate(updateRate);
        if (runlinkIsModuleLoaded(OVERLAY_SQUADS)) {
            squadsModuleTick(updateRate);
        }
        objObjectsTick(updateRate);
        partUpdateParticles(updateRate);
        animseqCamera(0, camGetPtr());
        trackUpdateFX(updateRate);
        if (level->levelType != 1 && level->levelType != 2 && (buttonsPressed & START_BUTTON) &&
            !D_800A32BC_A3EBC && !D_800A3294_A3E94 && !mainGameMode) {
            rumbleKill(1);
            if (!multiPlayerGame && !racingInGame) {
                if (robotMission) {
                    robotPauseInit();
                } else {
                    pauseInit(pausePlayer);
                }
            } else {
                multiPlayerPauseInit();
            }
            AllowSelfDestructing = FALSE;
        }
    } else if (!D_800FD7BD_B3B0D && !D_800A3328_A3F28 && cutCamera) {
        objObjectsCutCameraTick(updateRate);
        AllowSelfDestructing = FALSE;
    } else {
        objObjectsPauseTick();
        AllowSelfDestructing = FALSE;
    }
    if (D_800A32BC_A3EBC > 0) {
        D_800A32BC_A3EBC -= updateRate;
        if (D_800A32BC_A3EBC < 0) {
            D_800A32BC_A3EBC = 0;
        }
    }
    objDoFrees();
    diRcpTrace(gfx, "main/main.c", MAIN_TRACE_LINE(1667, 1689, 1723));
    trackDraw(&gfx, &mtx, &vtx, &pol, updateRate);
    diRcpTrace(gfx, "main/main.c", MAIN_TRACE_LINE(1728, 1750, 1786));
#ifdef VERSION_jpn
    if (D_800A317C && (buttonsHeld[0] & (A_BUTTON | START_BUTTON))) {
        mainFollowLevelRoute();
    }
#endif
    subtitlesTick(updateRate);
    if (runlinkIsModuleLoaded(OVERLAY_HINTTEXT)) {
        hinttextUpdate(&gfx, updateRate);
    }
    if (arcadeScreen) {
        arcadeDrawScreen(&gfx, &mtx, &vtx, arcadeScreen);
    }
    prnBorder(&gfx);
    diRcpTrace(gfx, "main/main.c", MAIN_TRACE_LINE(1756, 1778, 1821));
}

#if defined(VERSION_us) || defined(VERSION_pal) || defined(VERSION_jpn)
void mainValidateRestart(s32 *level, s32 *arg1, s32 *arg2) {
    switch (*level) {
        case 245:
        case 250:
        case 285:
        case 363:
        case 406:
            *level = 245;
            *arg1 = 0;
            *arg2 = 0;
            break;
    }
}
#endif

void mainRestartAfterDeath(void) {
    if (!D_800A3294_A3E94) {
        if (!mainGetRestartLevelOverride(D_800A323C_A3E3C, &D_800A3250_A3E50, &D_800A3254_A3E54, &D_800A3258_A3E58,
                                 &D_800A3268_A3E68)) {
            if (D_800FD7A4_B3AF4 == 0 || D_800FD7A4_B3AF4 == 255 || continues > 0) {
                if (D_800FD7A4_B3AF4 != 0 && D_800FD7A4_B3AF4 != 255) {
                    continues--;
                    D_800A3284_A3E84 = 1;
                }
                D_800A3250_A3E50 = D_800A323C_A3E3C;
                D_800A3254_A3E54 = D_800A3248_A3E48;
                D_800A3258_A3E58 = D_800A3244_A3E44;
                D_800A3268_A3E68 = D_800FD7A4_B3AF4;
            } else {
                D_800A3250_A3E50 = D_800A3270_A3E70;
                D_800A3254_A3E54 = D_800A3274_A3E74;
                D_800A3258_A3E58 = D_800A3278_A3E78;
                D_800A3268_A3E68 = D_800A327C_A3E7C;
                D_800A3288_A3E88 = 1;
            }
        }
        D_800A3260_A3E60 = D_800A3240_A3E40;
        D_800A3264_A3E64 = D_800A324C_A3E4C;
        if (D_800A3288_A3E88) {
            if (gameplay->characters[D_800A3260_A3E60 & 3].unk4.lower5 == 1) {
                gameplay->characters[D_800A3260_A3E60 & 3].unk4.lower5 = 0;
            }
        }
        if (!fxFadeOn()) {
            D_800A32A0_A3EA0 = 0;
            setupClearScreen(&D_800A3304_A3F04);
        }
        D_800A3294_A3E94 = 30;
    }
}

s32 mainGetRestartLevelOverride(s16 level, s16 *nextLevel, s16 *arg2, s16 *animGroup, s16 *region) {
    switch (level) {
        case 210:
            *nextLevel = 249;
            *arg2 = 0;
            *animGroup = 0;
            *region = D_800FD7A4_B3AF4;
            return TRUE;
        case 181:
            *nextLevel = 19;
            *arg2 = 0;
            *animGroup = 0;
            *region = D_800FD7A4_B3AF4;
            return TRUE;
        case 195:
            *nextLevel = 194;
            *arg2 = 0;
            *animGroup = 0;
            *region = D_800FD7A4_B3AF4;
            return TRUE;
        case 386:
            *nextLevel = 395;
            *arg2 = 0;
            *animGroup = 0;
            *region = D_800FD7A4_B3AF4;
            return TRUE;
        case 233:
            *nextLevel = 396;
            *arg2 = 0;
            *animGroup = 0;
            *region = D_800FD7A4_B3AF4;
            return TRUE;
    }
    return FALSE;
}

void mainChangeLevel(s32 level, s32 character, s32 arg2, s32 frontMode, s32 arg4, s32 arg5) {
    u8 seqNo;

    if (!D_800A3294_A3E94 || level != D_800A3250_A3E50 || character != D_800A3260_A3E60 ||
        frontMode != D_800A3264_A3E64) {
        if (mainGameMode == 0) {
            if (level == 286 && mainGetGameFlag(ACTIVATED_PYRAMID)) {
                level = 304;
            } else if (level == 194 && mainGetGameFlag(DEFEATED_FETT_BUBB)) {
                level = 377;
            } else if (level == 332) {
                controlClearPlayerSetup();
            }
        }
        D_800A3250_A3E50 = level;
        D_800A3254_A3E54 = 0;
        D_800A3258_A3E58 = arg2;
        D_800A3260_A3E60 = character;
        D_800A3264_A3E64 = frontMode;
        D_800A3268_A3E68 = levelGetRegionNo(level);
        stubbed_printf("Change: L %d, R %d >> L %d, R %d  (%d)\n", D_800A323C_A3E3C, D_800FD7A4_B3AF4, D_800A3250_A3E50,
                       D_800A3268_A3E68, arg5);
        if ((arg5 & 1) && D_800FD7A4_B3AF4 != 0 && D_800FD7A4_B3AF4 != 255) {
            if ((D_800A3268_A3E68 != D_800FD7A4_B3AF4 && D_800A3268_A3E68 != 255) || frontMode == 17) {
                D_800A329C_A3E9C = 1;
                frontShowRegionStats();
                mainSetPauseMode(1);
            }
        }
        if (D_800A3294_A3E94 <= 0) {
            D_800A3294_A3E94 = 10;
            if (!fxFadeOn()) {
                if (!D_800A329C_A3E9C) {
                    if (arg4) {
                        D_800A32A0_A3EA0 = 1;
                        setupClearScreen(&D_800A32FC_A3EFC);
                    } else {
                        D_800A32A0_A3EA0 = 0;
                        setupClearScreen(&D_800A3304_A3F04);
                    }
                }
                D_800A3294_A3E94 = 30;
            }
            seqNo = amTuneGetSeqNo();
            if (levelGetTune(D_800A3250_A3E50) != seqNo && !mainGetPauseMode()) {
                amTuneSetFade(0.45f, 0);
            }
            rumbleKill(1);
            rumbleRumbles(0);
        }
    }
}

void mainSetAnimGroup(s32 arg0) {
    D_800A3254_A3E54 = arg0;
}

s32 mainGetAnimGroup(void) {
    return D_800A3248_A3E48;
}

void mainChangeCameras(s32 arg0) {
    D_800A325C_A3E5C = arg0;
}

s32 mainGetNextCharacter(void) {
    return D_800A3260_A3E60;
}

s32 mainGetNextLevel(void) {
    return D_800A3250_A3E50;
}

void mainUpdateLevelChange(s32 updateRate) {
    s32 screenMode;
    s32 levelType;
    s16 nextArg2;
    s16 nextRegion;
    s16 nextLevel;
    s16 nextAnimGroup;
    MultiCharacter *character;
#if !defined(VERSION_pal) && !defined(VERSION_jpn)
    s32 *screen;
    s32 colour;
    u32 count;
#endif

    mainPreNMI();
    if (D_800A329C_A3E9C) {
        if ((joyGetPressed(0) & A_BUTTON) || (joyGetPressed(0) & START_BUTTON)) {
            D_800A329C_A3E9C = 0;
            if (!fxFadeOn()) {
                D_800A32A0_A3EA0 = 1;
                setupClearScreen(&D_800A32FC_A3EFC);
            }
            amTuneSetFade(0.45f, 0);
            D_800A3294_A3E94 = 30;
        } else {
            return;
        }
    }
    D_800A32C4_A3EC4 = 0;
    character = &gameplay->characters[D_800A3260_A3E60 & 3];
    if (D_800A3294_A3E94) {
        D_800A3294_A3E94 -= updateRate;
        if (D_800A3294_A3E94 <= 0) {
            if (D_800A507C_A5C7C && !mainGetGameFlag(FLOYD)) {
                mainSetGameFlag(FLOYD, 1);
            }
            levelType = levelNGetType(D_800A3250_A3E50);
            if (levelType == 1 || levelType == 2) {
                mainSetLevelWorld(D_800A3260_A3E60, -1, levelGetWorld(D_800A3250_A3E50));
            } else {
                mainSetLevelWorld(D_800A3260_A3E60, D_800A3250_A3E50, levelGetWorld(D_800A3250_A3E50));
            }
            if (mainGetRestartLevelOverride(D_800A3250_A3E50, &nextLevel, &nextArg2, &nextAnimGroup, &nextRegion)) {
                character->unk74.upper11 = nextLevel;
                character->unk74.lower5 = nextAnimGroup;
            } else {
                switch (D_800A3268_A3E68) {
                    case 0:
                        if (levelType != 2 && levelType != 1) {
                            character->unk74.upper11 = D_800A3250_A3E50;
                            character->unk74.lower5 = D_800A3258_A3E58;
                        }
                        break;
                    case 255:
                        break;
                    default:
                        if (!racingInGame) {
                            if (D_800FD7A4_B3AF4 != D_800A3268_A3E68) {
                                character->unk74.upper11 = D_800A3250_A3E50;
                                character->unk74.lower5 = D_800A3258_A3E58;
                            } else if ((D_800A3260_A3E60 & 3) != (D_800A3240_A3E40 & 3)) {
                                character->unk74.upper11 = D_800A3250_A3E50;
                                character->unk74.lower5 = D_800A3258_A3E58;
                                D_800A3288_A3E88 = 1;
                            }
                        }
                        break;
                }
            }
            if (mainGetGameFlag(ALL_TO_MIZARS_PALACE_COURTYARD_PYRAMID)) {
                gameplay->characters[0].unk74.upper11 = 304;
                gameplay->characters[0].unk71 = 2;
                gameplay->characters[0].unk74.lower5 = 6;
                gameplay->characters[1].unk74.upper11 = 304;
                gameplay->characters[1].unk71 = 2;
                gameplay->characters[1].unk74.lower5 = 8;
                gameplay->characters[2].unk74.upper11 = 304;
                gameplay->characters[2].unk74.lower5 = 7;
                gameplay->characters[2].unk71 = 2;
                mainSetGameFlag(ALL_TO_MIZARS_PALACE_COURTYARD_PYRAMID, 0);
            }
            if (mainGetGameFlag(JUNO_TO_TAWFRET_LANDING)) {
                gameplay->characters[1].unk74.upper11 = 135;
                gameplay->characters[1].unk71 = 5;
                mainSetGameFlag(JUNO_TO_TAWFRET_LANDING, 0);
            }
            if (mainGetGameFlag(VELA_TO_MIZARS_PALACE_LANDING)) {
                gameplay->characters[0].unk74.upper11 = 307;
                gameplay->characters[0].unk71 = 2;
                mainSetGameFlag(VELA_TO_MIZARS_PALACE_LANDING, 0);
            }
            if (mainGetGameFlag(JETPACK)) {
                gameplay->characters[0].unk64 |= gameplay->characters[1].unk64 | gameplay->characters[2].unk64;
                gameplay->characters[1].unk64 |= gameplay->characters[0].unk64 | gameplay->characters[2].unk64;
                gameplay->characters[2].unk64 |= gameplay->characters[0].unk64 | gameplay->characters[1].unk64;
                gameplay->characters[0].unk64 &= ~2;
                gameplay->characters[2].unk64 &= ~2;
            }
            if (!viDisplayingScreen0()) {
                D_800A3294_A3E94 = 1;
            } else {
                D_800A3530_A4130 = 1;
                mmFlushFreeStack();
                mmSetDelay(0);
                mainPreNMI();
                frontFreeMode();
                mainPreNMI();
                if (runlinkIsModuleLoaded(OVERLAY_SPARK)) {
                    sparkFreeAll();
                }
                if (runlinkIsModuleLoaded(OVERLAY_BLOOD)) {
                    bloodSpurtFreeLib();
                }
                if (runlinkIsModuleLoaded(OVERLAY_HINTTEXT)) {
                    hinttextFree();
                }
                if (robotMission) {
                    robotMissionFree();
                }
                if (D_800A3298_A3E98) {
                    mainPreNMI();
                    if (racingInGame) {
                        racingInGameEnd();
                    }
                    levelFreeAll();
                    if (runlinkIsModuleLoaded(OVERLAY_SPLINECAM)) {
                        splinecamFree();
                    }
                    mainPreNMI();
                    partFreeLib();
                    mainPreNMI();
                    subtitlesFree();
                    gfx = gfxBase[frame];
                    gDPFullSync(gfx++);
                    gSPEndDisplayList(gfx++);
                    D_800A3298_A3E98 = 0;
                }
                if (amTuneGetSeqNo() != levelGetTune(D_800A3250_A3E50)) {
                    amTuneStop();
                }
                if ((D_800A3240_A3E40 & 3) != 3 && (D_800A3260_A3E60 & 3) == 3) {
                    racingCharacter = D_800A3240_A3E40;
                    gameplay->characters[3].unk4.lower5 = D_800A3240_A3E40;
                }
                if (!multiPlayerGame) {
                    if (D_800A3250_A3E50 == 268) {
                        raceGameIDNumber = 0;
                        racingInGameStart(0);
                    } else if (D_800A3250_A3E50 == 258) {
                        racingReturnLevel = D_800A323C_A3E3C;
                        raceGameIDNumber = 1;
                        racingInGameStart(1);
                    } else if (D_800A3250_A3E50 == 397) {
                        racingReturnLevel = D_800A323C_A3E3C;
                        raceGameIDNumber = 2;
                        racingInGameStart(1);
                    } else if (D_800A3250_A3E50 == 335) {
                        gameplay->characters[1].unk64 |= 2;
#if defined(VERSION_pal) || defined(VERSION_jpn)
                        gameplay->characters[1].unk4.lower5 = 0;
#endif
                    }
                }
                D_800A323C_A3E3C = D_800A3250_A3E50;
                D_800A3248_A3E48 = D_800A3254_A3E54;
                D_800A3244_A3E44 = D_800A3258_A3E58;
                D_800A3240_A3E40 = D_800A3260_A3E60;
                D_800A324C_A3E4C = D_800A3264_A3E64;
                if (D_800A323C_A3E3C == 127 && mainGetGameFlag(JETPACK)) {
                    D_800A3254_A3E54 = 1;
                    D_800A3248_A3E48 = D_800A3254_A3E54;
                }
                if ((D_800FD7A4_B3AF4 != D_800A3268_A3E68 && !racingInGame) || D_800A3288_A3E88) {
                    D_800FD7A4_B3AF4 = D_800A3268_A3E68;
                    gameplay->unk514 = 0;
                    if (D_800A3268_A3E68 != 0 && D_800A3268_A3E68 != 255) {
                        mainResetRegion();
                        D_800A3270_A3E70 = D_800A323C_A3E3C;
                        D_800A3274_A3E74 = D_800A3248_A3E48;
                        D_800A3278_A3E78 = D_800A3244_A3E44;
                        D_800A327C_A3E7C = D_800FD7A4_B3AF4;
                        continues = 2;
                        D_800A3284_A3E84 = 1;
                    }
                }
                if (D_800A3284_A3E84) {
#ifdef VERSION_pal
                    areaTitlePrintTimer = 200;
#else
                    areaTitlePrintTimer = 240;
#endif
                } else {
                    areaTitlePrintTimer = 0;
                }
                D_800A3284_A3E84 = 0;
                D_800A3288_A3E88 = 0;
                if (D_800A325C_A3E5C) {
                    numberOfCameras = D_800A325C_A3E5C;
                }
                D_800A325C_A3E5C = 0;
                mainPreNMI();
#ifdef VERSION_pal
                if (D_800FE70B) {
                    D_800FE70B = 0;
                    D_800FE70C = 1;
                }
#endif
                screenMode = frontGetLevelScreenMode(D_800A323C_A3E3C);
                viSetTrippleBuffer(levelGetBlurEffect(D_800A323C_A3E3C));
                if (viGetVideoMode() != screenMode || viChangeBuffers()) {
                    viChangeMode(screenMode);
                } else {
#if defined(VERSION_pal) || defined(VERSION_jpn)
                    u32 count;
                    s32 colour;
                    s32 *screen;
#endif
                    s32 width;
                    s32 height;

                    viGetCurrentSize(&width, &height);
                    screen = currentScreen;
#if !defined(VERSION_pal) && !defined(VERSION_jpn)
                    colour = D_800A32A0_A3EA0 - 1;
#endif
                    count = (u32) (width * height) >> 1;
#if defined(VERSION_pal) || defined(VERSION_jpn)
                    colour = fxGetFadeFillColour();
#endif
                    while (count--) {
                        *screen++ = colour;
                    }
                }
                gSuppressWidescreen = FALSE;
                mainPreNMI();
                mmFlushFreeStack();
                mmSetDelay(0);
                mainPreNMI();
                listReallocate(levelGetGfxIndex(D_800A323C_A3E3C));
                runlinkFreeCode(OVERLAY_MAININIT);
                mainPreNMI();
                mmFlushFreeStack();
                mmSetDelay(0);
                camInit(1);
                if (runlinkIsModuleLoaded(OVERLAY_SPLINECAM)) {
                    splinecamSetup();
                }
                mainPreNMI();
                subtitlesInit();
                mainPreNMI();
                partSetupLib(100, 100, 100, 10, 10, 15, 10);
                mainPreNMI();
                runlinkFreeCode(OVERLAY_PARTINIT);
                mainPreNMI();
                levelInit(D_800A323C_A3E3C, D_800A3244_A3E44, D_800A3240_A3E40, D_800A3248_A3E48);
                mainPreNMI();
                if (D_800A32A0_A3EA0) {
                    setupClearScreen(&D_800A32EC_A3EEC);
                } else {
                    setupClearScreen(&D_800A32F4_A3EF4);
                }
                osSetTime(0);
                explosionFlushBlasts();
                mainPreNMI();
                frontSetMode(D_800A324C_A3E4C);
                mmSetDelay(2);
                rumbleUpdate();
                load_save_flags = joyRead(load_save_flags, 2);
                D_800A3294_A3E94 = 0;
                D_800A3298_A3E98 = 1;
                D_800FD7BD_B3B0D = 0;
                D_800A32C4_A3EC4 = 1;
                if (mainGetGameFlag(ACTIVATED_QUARRY_GENERATOR)) {
                    dayfactor = 0;
                } else {
                    dayfactor = 0x100;
                }
                if (D_800A326C_A3E6C) {
                    stubbed_printf("SYNC\n");
                    amWaitForMidiSync();
                    D_800A326C_A3E6C = 0;
                }
                arcadeScreen = NULL;
                rumbleRumbles(1);
                D_800A3530_A4130 = 0;
            }
        }
    }
}

#ifdef VERSION_kiosk
void mainSetAutoSave(s32 autoSave) {
    mainGameAutoSave = autoSave;
}
#endif

void mainSyncNextLevel(void) {
    D_800A326C_A3E6C = 1;
}

void mainSetMode(s32 modeToSet) {
    mainGameMode = modeToSet;
}

void mainTitlePageInit(void) {
    TitlePageLevel *entry;

    mainGameMode = 1;
    D_800FD7C8_B3B18 = 1;
    entry = D_800A337C_A3F7C;
    while ((globalflags.unk79 & entry->mask) != entry->mask) {
        entry++;
    }
    mainChangeLevel(entry->level, 0, 0, 3, 1, 0);
}

void mainFrontInit(s32 frontMode, s32 level, UNUSED s32 arg2) {
    mainGameMode = 1;
    D_800FD7C8_B3B18 = 1;
    if (D_800FD7BC_B3B0C == 0) {
        D_800FD7BC_B3B0C = 1;
    }
    mainChangeLevel(level, D_800A3260_A3E60, 0, frontMode, 1, 0);
}

void mainStartGame(void) {
    gameplay->level = gameplay->characters[gameplay->unk0 & 3].unk4.upper11;
    gameplay->world = levelGetWorld(gameplay->level);
}

void mainSetDefaultGame(Game *game) {
    s32 i;
    GameUnk334 *entry;

    game->unk0 = 0;
    for (i = 0; i < 64; i++) {
        game->tribalStatus1[i] = 0;
        game->tribalStatus2[i] = 0;
    }
    entry = game->unk334;
    for (i = 0; i < 40; i++) {
        entry->unk0 = 0;
        entry->unk1 = 0;
        entry->unk4 = 0;
        entry->unk2 = 0;
        entry++;
    }
    game->tribalsRescued = 0;
    game->tribalsKilled = 0;
    game->tribalsLeft = 50;
    game->unk530 = 0;
    game->unk514 = 0;
    game->unk518 = 0;
    for (i = 0; i < 16; i++) {
        game->weaponShots[i] = 0;
        game->weaponHits[i] = 0;
        game->weaponKills[i] = 0;
    }
    for (i = 0; i < 32; i++) { game->unk8[i] = 0; }
    for (i = 0; i < 8; i++) { game->unk28[i] = 0; }
    for (i = 0; i < 140; i++) { game->flags[i] = 0; } // Runs on into tribalStatus1, which is already clear
    mainSetGameFlag(JUNO, 1);
    for (i = 0; i != 4; i++) {
        mainSetDefaultCharacter(&game->characters[i], D_800A3314_A3F14[i]);
    }
#ifdef VERSION_jpn
    game->characters[0].unk64 = 0x40;
    game->characters[1].unk64 = 0x400;
    game->characters[2].unk64 = 0x200;
#else
    game->characters[0].unk64 = 0;
    game->characters[1].unk64 = 0x400;
    game->characters[2].unk64 = 0;
#endif
    game->unk534[0] = 0;
    game->unk534[1] = 0;
    game->unk534[2] = 0;
    game->unk534[3] = 0;
}

void mainIncreaseWeaponKills(s32 weapon) {
    if (weapon >= 0 && weapon < 16) {
        if (gameplay->weaponKills[weapon] < 0xFFFF) {
            gameplay->weaponKills[weapon]++;
        }
    }
}

void mainIncreaseWeaponShots(s32 weapon) {
    if (weapon >= 0 && weapon < 16) {
        if (gameplay->weaponShots[weapon] < 0xFFFFFFFF) {
            gameplay->weaponShots[weapon]++;
        }
    }
}

void mainIncreaseWeaponHits(s32 weapon) {
    if (weapon >= 0 && weapon < 16) {
        if (gameplay->weaponHits[weapon] < 0xFFFFFFFF) {
            gameplay->weaponHits[weapon]++;
        }
    }
}

void mainInitMultiPlayer(void) {
    s32 i;
    for (i = 0; i < 4; i++) {
        mainSetDefaultCharacter(&multiCharacter[i], 0);
        multiCharacterType[i] = 0;
    }
}

void mainInitMultiPlayerPoints(void) {
    s32 i;

    for (i = 0; i < 4; i++) {
        multiPlayer[i].unk9C = 0;
        multiPlayer[i].unk94[0] = 0;
        multiPlayer[i].unk94[1] = 0;
        multiPlayer[i].unk94[2] = 0;
        multiPlayer[i].unk94[3] = 0;
    }
}

void mainRefreshMultiPlayer(void) {
    s32 i;
    s32 j;
    MultiPlayer *player;
    MultiCharacter *from;
    u8 *src;
    u8 *dst;
    s32 size;

    for (i = 0; i < 4; i++) {
        player = &multiPlayer[i];
        for (j = 0; j < 4; j++) {
            player->unk0[j] = 0;
            player->unk8[j] = 0;
        }
        player->unk10 = 0;
        player->unk13 = multiGameLife[0];
        player->unk8C = i;
        player->unk90 = 0;
        player->unk15 = 0;
        from = &multiCharacter[i];
        player->playerCharacter = multiCharacterType[i];
        src = (u8 *) from;
        dst = (u8 *) &player->character;
        size = sizeof(MultiCharacter);
        while (size--) {
            *dst++ = *src++;
        }
    }
}

void mainSetDefaultCharacter(MultiCharacter *character, s32 arg1) {
    WeaponDef *weaponDef;
    s32 i;

    character->unk0 = 0x2200;
    character->unk2 = 6;
    character->unk4.upper11 = arg1;
    character->unk74.upper11 = arg1;
    character->unk4.lower5 = 0;
    for (i = 0; i < 16; i++) {
        weaponDef = controlGetWeaponDef(i);
        character->unk14[i] = 0;
        character->unk34[i] = weaponDef->unk24;
        character->unk54[i] = weaponDef->unk3;
    }
    weaponDef = controlGetWeaponDef(0);
    character->unk6F = 1;
    character->unk70 = 0;
    character->unkA.half = 1 << character->unk70;
    character->unk14[0] = weaponDef->unk28;
    character->unkC = 0;
    character->unkE = 0;
    character->unk10 = 0;
    character->unk12 = 0;
    for (i = 0; i < 8; i++) { character->items[i] = 0; }
    character->unk6 = 0;
    character->unk8 = 0;
    character->unk74.lower5 = 0;
}

Game *mainGetGame(void) {
    return gameplay;
}

MultiCharacter *mainGetGameCharacter(s32 playerIndex, s32 character) {
    if (multiPlayerGame && numberOfPlayers >= 2) {
        if (playerIndex < 0 || playerIndex >= numberOfPlayers) {
            playerIndex = 0;
        }
        return &multiPlayer[playerIndex].character;
    }
    character &= 3;
    return &gameplay->characters[character];
}

void mainPlayerCollected(s32 playerIndex, s32 character, s32 item) {
    MultiCharacter *gameCharacter;

    gameCharacter = mainGetGameCharacter(playerIndex, character);
    if (gameCharacter != NULL) {
        gameCharacter->items[item >> 3] |= 0x80 >> (item & 7);
        D_800A32C8_A3EC8 |= 1 << (character & 3);
        stubbed_printf("Char Flag %d\n", item);
    }
}

void mainPlayerDropped(s32 playerIndex, s32 character, s32 item) {
    MultiCharacter *gameCharacter;

    gameCharacter = mainGetGameCharacter(playerIndex, character);
    if (gameCharacter != NULL) {
        gameCharacter->items[item >> 3] &= ~(0x80 >> (item & 7));
        D_800A32C8_A3EC8 |= 1 << (character & 3);
        stubbed_printf("Char Flag %d\n", item);
    }
}

s32 mainPlayerHas(s32 playerIndex, s32 character, s32 item) {
    MultiCharacter *gameCharacter;
    s32 mask;
    s32 hasItem;

    hasItem = FALSE;
    gameCharacter = mainGetGameCharacter(playerIndex, character);
    if (gameCharacter != NULL) {
        mask = 0x80 >> (item & 7);
        if (gameCharacter->items[item >> 3] & mask) {
            hasItem = TRUE;
        }
    }
    return hasItem;
}

int mainAnyoneHas(s32 item) {
    return mainPlayerHas(0, 0, item) || mainPlayerHas(0, 1, item) || mainPlayerHas(0, 2, item);
}

s32 mainPlayerHasWeapon(s32 playerIndex, s32 character, s32 weapon) {
    MultiCharacter *gameCharacter;

    gameCharacter = mainGetGameCharacter(playerIndex, character);
    if (gameCharacter != NULL && (gameCharacter->unkA.half_unsigned & (1 << weapon))) {
        return TRUE;
    }
    return FALSE;
}

s32 mainGetGameFlagGamePtr(Game *game, s32 flag) {
    if (flag >= 0 && flag < GAME_FLAG_COUNT && (game->flags[flag >> 3] & (1 << (flag & 7)))) {
        return TRUE;
    }
    return FALSE;
}

s32 mainGetGameFlag(s32 flag) {
    return mainGetGameFlagGamePtr(gameplay, flag);
}

void mainSetGameFlag(GameFlags flag, s32 value) {
    s32 i;
    s32 bit;
    s32 *src;
    s32 *dst;
    s32 oldFlags[sizeof(GlobalFlags) / sizeof(s32)];

    if ((flag == DISABLE_JUNO_SELECT || flag == DISABLE_VELA_SELECT) && D_800A331C_A3F1C == 0) {
        value = TRUE;
    }
    if (flag >= 0 && flag < GAME_FLAG_COUNT) {
        i = flag >> 3;
        bit = 1 << (flag & 7);
        if (value) {
            gameplay->flags[i] |= bit;
        } else {
            gameplay->flags[i] &= ~bit;
        }
        if (value) {
            src = (s32 *) &globalflags;
            dst = oldFlags;
            i = sizeof(GlobalFlags) / sizeof(s32);
            while (i--) {
                *dst++ = *src++;
            }
            if (flag >= 0 && flag < 20) {
                bit = 1 << flag;
                if (flag < 4) {
                    globalflags.unk79 |= bit;
                }
                globalflags.unk64 |= bit;
            } else if (flag >= 66 && flag < 71) {
                globalflags.unk6A |= 1 << (flag - 66);
            } else if (flag >= 73 && flag < 77) {
                globalflags.unk6B |= 1 << (flag - 73);
            } else if (flag >= 82 && flag < 88) {
                globalflags.unk68 |= 1 << (flag - 82);
            } else if (flag == JETPACK) {
                globalflags.unk79 |= 0x40;
                globalflags.unk64 |= 0x70;
            } else if (flag == 93) {
                globalflags.unk79 |= 0x80;
            }
            src = (s32 *) &globalflags;
            dst = oldFlags;
            i = sizeof(GlobalFlags) / sizeof(s32);
            while (i--) {
                if (*src++ != *dst++) {
                    mainSaveGlobalFlags();
                    break;
                }
            }
        }
    }
}

void mainSetTribalStatus(s32 tribal, s32 status) {
    LevelHeader *level;
    s32 bit;

    level = levelGetLevel();
    bit = 1 << (tribal & 0xF);
    if (!(gameplay->tribalStatus1[level->regionFlag] & bit) && !(gameplay->tribalStatus2[level->regionFlag] & bit)) {
        switch (status) {
            case 1:
                gameplay->tribalStatus1[level->regionFlag] |= bit;
                gameplay->tribalsRescued++;
                gameplay->tribalsLeft--;
                break;
            case 2:
                gameplay->tribalStatus2[level->regionFlag] |= bit;
                gameplay->tribalsKilled++;
                gameplay->tribalsLeft--;
                break;
        }
    }
}

s32 mainGetTribalStatus(s32 tribal) {
    LevelHeader *level;
    s32 bit;

    level = levelGetLevel();
    bit = 1 << (tribal & 0xF);
    if (gameplay->tribalStatus1[level->regionFlag] & bit) {
        return 1;
    }
    if (gameplay->tribalStatus2[level->regionFlag] & bit) {
        return 2;
    }
    return 0;
}

void mainSetLevelWorld(s32 character, s32 level, s32 world) {
    MultiCharacter *gameCharacter;

    if (level >= 0) {
        gameCharacter = &gameplay->characters[character & 3];
        gameplay->level = level;
        gameCharacter->unk4.upper11 = level;
        gameCharacter->unk71 = world;
    }
    gameplay->world = world;
}

s8 mainGetPauseMode(void) {
    return D_800FD7BD_B3B0D;
}

void mainSetPauseMode(s32 mode) {
    D_800FD7BD_B3B0D = mode;
    if (D_800FD7BD_B3B0D == 0) {
        if (runlinkIsModuleLoaded(OVERLAY_PAUSE)) {
            runlinkFreeCode(OVERLAY_PAUSE);
        }
        amSetMuteMode(0);
    } else {
        amSetMuteMode(1);
    }
}

extern OSMesgQueue resetMsgQueue;
extern s32 resetPressed;

s32 mainResetPressed(void) {
    if (resetPressed == 0) {
        resetPressed = (s32) ((osRecvMesg(&resetMsgQueue, NULL, OS_MESG_NOBLOCK) + 1) != 0);
    }
    return resetPressed;
}

s32 mainGetCurrentLevel(void) {
    return D_800A323C_A3E3C;
}

#ifdef VERSION_kiosk
#pragma GLOBAL_ASM("asm/nonmatchings/main/mainGameChanged.s")
#endif

void mainLoadGame(s32 saveFileNum) {
    load_save_flags &= ~7;
    load_save_flags |= 0x80000000 | (saveFileNum & 7);
}

void mainLoadAllGames(Game *games) {
    D_800FD7D8_B3B28 = games;
    load_save_flags |= 0x08000000;
}

Game *mainGetGameArrayPtr(void) {
    return D_800FD7D8_B3B28;
}

void mainSaveGame(s32 saveFileNum) {
    stubbed_printf("Saving Game %d\n", saveFileNum);
    load_save_flags &= ~0x38;
    load_save_flags |= 0x40000000 | ((saveFileNum & 7) << 3);
}

void mainSaveGame2(s32 saveFileNum) {
    if (mainGameMode == 0) {
        load_save_flags &= ~0x38;
        load_save_flags |= 0x40000000 | ((saveFileNum & 7) << 3);
    }
}

void mainDeleteGame(s32 saveFileNum) {
    load_save_flags = 0x20000000 | ((saveFileNum & 7) << 6);
}

void mainResetSaveGames(void) {
    load_save_flags = 0x10000000;
}

void mainEraseFlashRom(void) {
    load_save_flags = 0x01000000;
}

void mainLoadGlobalFlags(void) {
    load_save_flags |= 0x04000000;
}

void mainSaveGlobalFlags(void) {
    load_save_flags |= 0x02000000;
}

void mainPauseDisable(s32 arg0) {
    D_800A32BC_A3EBC = arg0;
}

extern s32 joyfail;

#define CONTROLLER_MISSING -1
#define CONTROLLER_EXISTS 0

/**
 * Returns TRUE if the game doesn't detect any controllers.
 * Official name: mainDemoOnly
 */
s32 mainDemoOnly(void) {
    if (joyfail == CONTROLLER_MISSING) {
        return TRUE;
    } else {
        return FALSE;
    }
}

s32 mainGetNumberOfCameras(void) {
    return numberOfCameras;
}

u8 mainGetNumberOfPlayers(void) {
    s32 levelType;

    levelType = levelNGetType(D_800A323C_A3E3C);
    if (levelType == 1 || levelType == 2) {
        return 0;
    }
    if (!multiPlayerGame && !racingInGame) {
        return 1;
    }
    return numberOfPlayers;
}

s32 mainGetPlayerCharacter(s32 index) {
    if ((numberOfPlayers < 2) || (!multiPlayerGame && !racingInGame)) {
        return D_800A3240_A3E40;
    }
    return multiPlayer[index & 3].playerCharacter;
}

#ifdef VERSION_kiosk
#pragma GLOBAL_ASM("asm/nonmatchings/main/func_80047EE8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/main/func_80047FC0.s")

// Main debug menu
#pragma GLOBAL_ASM("asm/nonmatchings/main/func_8004809C.s")
#endif

#ifdef VERSION_jpn
typedef struct {
    u16 level : 12;
    u16 anim : 4;
    s16 to;
} LevelRoute;

extern LevelRoute D_800A325C[];

void mainFollowLevelRoute(void) {
    LevelRoute *entry;

    if (!D_800A3294_A3E94) {
        entry = D_800A325C;
        while (entry->to != -1) {
            if (entry->level == D_800A323C_A3E3C && entry->anim == D_800A3248_A3E48) {
                if (entry->to == 127) {
                    mainFrontInit(5, 127, 0);
                } else {
                    mainChangeLevel(entry->to, D_800A3260_A3E60, 0, frontGetMode(), 1, 0);
                }
                break;
            }
            entry++;
        }
    }
}
#endif

void mainResetRegion(void) {
    s32 i;

    for (i = 0; i < 64; i++) {
        gameplay->tribalStatus1[i] = 0;
        gameplay->tribalStatus2[i] = 0;
    }
    gameplay->tribalsRescued = 0;
    gameplay->tribalsKilled = 0;
    gameplay->tribalsLeft = tribaltable[D_800A3268_A3E68];
    gameplay->unk530 = 0;
    gameplay->unk514 = 0;
    for (i = 0; i < 16; i++) {
        gameplay->weaponShots[i] = 0;
        gameplay->weaponHits[i] = 0;
        gameplay->weaponKills[i] = 0;
    }
    levelInitRegionFlags();
    if (D_800A3298_A3E98) {
        levelGetRegionFlags();
    }
}

/**
 * // C-Left, C-Right, C-Up, C-Down, R, L, L, R, C-Up, R, C-Down, R, L, C-Right
 * s32 debugInputCode[] = {
 *  L_CBUTTONS, R_CBUTTONS, U_CBUTTONS, D_CBUTTONS,
 *  R_TRIG, L_TRIG, L_TRIG, R_TRIG, L_CBUTTONS, R_TRIG, D_CBUTTONS, R_TRIG, L_TRIG, R_CBUTTONS
 * };
 */

void mainToggleDebug(void) {
#ifndef VERSION_kiosk
    s32 pressedButtons;

    pressedButtons = joyGetPressed(0);
    if (pressedButtons != 0) {
        if (pressedButtons == debugInputCode[debugInputCount]) {
            debugInputCount++;
            if (debugInputCode[debugInputCount] == 0) {
                debugInputCount = 0;
                debugMenuEnable ^= 1;
            }
        } else {
            debugInputCount = 0;
        }
    }
#endif
}

// Draw debug menu Lower Right section
void debug_print_memory(void) {
    LevelHeader *level;
    Object *player;
#ifdef VERSION_jpn
    char text[40];
#else
    u8 *src;
    char *dst;
    char text[32];
#endif
    s32 i;
    u8 c;

    level = levelGetLevel();
    player = objGetPlayerNo(0);
#ifdef VERSION_jpn
    fontColour(255, 255, 255, 255, 255);
    fontBackground(0, 0, 0, 0);
    sprintf(text, "Main:%dK Obj:%dK", gPoolRAMSize[0] / 1024, gPoolRAMSize[1] / 1024);
    fontPrintXY(&gfx, 28, 214, text, 0);
#else
    fontWindowSize(4, 200, 192, 296, 228);
    fontWindowColour(4, 0, 0, 0, 160);
    fontSetWindowNoise(0, 0, 0);
    fontWindowDraw(&gfx, &mtx, &vtx, 4);
    fontSetWindowNoise(0, 80, 0);
    fontUseFont(3);
    fontColour(255, 255, 255, 255, 255);
    fontBackground(0, 0, 0, 0);
    if (level != NULL) {
        src = (u8 *) level;
        dst = text;
        i = 32;
        while (i--) {
            c = *src++;
            if (c >= 'a' && c <= 'z') {
                c -= 'a' - 'A';
            }
            *dst++ = c;
        }
        fontPrintXY(&gfx, 208, 194, text, 0);
    }
    if (player != NULL) {
        sprintf(text, "%5d  %5d  %5d\n", (s32) player->segment.trans.x_position, (s32) player->segment.trans.y_position,
                (s32) player->segment.trans.z_position);
        fontPrintXY(&gfx, 208, 200, text, 0);
    }
    i = 0;
    while (i < 3) {
        sprintf(text, "FREE %d", i);
        fontPrintXY(&gfx, 208, 208 + i * 6, text, 0);
        sprintf(text, "%d K", gPoolRAMSize[i] / 1024);
        fontPrintXY(&gfx, 240, 208 + i * 6, text, 0);
        i++;
    }
#endif
}
