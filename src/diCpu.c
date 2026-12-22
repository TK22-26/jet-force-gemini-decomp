#include "diCpu.h"
#include "common.h"
#include "diprint.h"
#include "gameVi.h"
#include "PR/rdb.h"
#include "PRinternal/rmonint.h"
#include "runLink.h"
#include "stdarg.h"
#include "joy.h"
#include "level.h"
#include "main.h"
#include "memory.h"
#include "saves.h"
#include "stacks.h"

extern OSThread *__osGetActiveQueue(void);

#define CRASH_LOG_LINES 500
#define CRASH_LOG_LINE_LENGTH 41
#define CRASH_LOG_LINES_PER_PAGE 20

// Fixed RAM layout of the crash log. It is written to the controller pak as one file.
#define CRASH_DUMP_ADDRESS 0x80700000
#define CRASH_DUMP_WRAPPED 0x80705014
#define CRASH_DUMP_FIRST_LINE 0x80705018
#define CRASH_DUMP_NEXT_LINE 0x8070501C
#define CRASH_DUMP_THREAD 0x80705094
#define CRASH_DUMP_STACK 0x80705294
#define CRASH_DUMP_STACK_SIZE STACK_EPCINFO1

#define MEM_VIEW_LOWEST 0x80000450
#define MEM_VIEW_HIGHEST 0x803FFF60

enum CrashPages {
    CRASH_PAGE_EPC,
    CRASH_PAGE_MEMORY,
    CRASH_PAGE_STACK_1,
    CRASH_PAGE_STACK_2,
    CRASH_PAGE_STACK_3,
    CRASH_PAGE_REGIONS
};

extern const char D_800AE850_AF450[]; // "CORE", defined at the top of diCpu.c
extern const char D_800AE858_AF458[]; // "", defined at the top of diCpu.c
extern char *D_800A64C0_A70C0;
extern s32 D_800A64D0_A70D0; // First log line
extern s32 D_800A64D4_A70D4; // Next log line
extern s32 D_800A64D8_A70D8; // Log has wrapped
extern char *D_800A64DC_A70DC[16]; // Exception names
extern s32 D_800A6520_A7120; // Text colour
extern u16 D_800A6524_A7124[]; // Font, starts at '!'
extern u16 D_800A6768_A7368[4];
extern u16 D_800A6770_A7370[4];
extern u16 D_800A6778_A7378[4];
extern u8 cpuTraceTrackBufStatus;
extern u32 *D_80102554_BCD94;
extern u32 D_80102558_BCD98[];
extern s32 D_800A333C_A3F3C;
extern Object *D_800A3340_A3F40;
extern char *D_800A3344_A3F44;
extern s32 D_800A3348_A3F48;
extern char *errorStringPointers[];
extern s32 FreeRAM;

MemoryPoolSlot *mmGetSlotPtr(MemoryPools poolIndex);
Object *objGetPlayerNo(s32 playerIndex);
void render_epc_lock_up_display(epcInfo *arg0);
void diCpuDrawCrashLogPage(s32 firstLine);
void diCpuDrawCrashGlyph(s32 x, s32 y, u16 *glyph);

#ifdef VERSION_kiosk
const char D_800AE750_AF350[] = "7.2";
#elif defined(VERSION_pal)
const char D_800AE750_AF350[] = "0.9";
#elif defined(VERSION_jpn)
const char D_800AE750_AF350[] = "NCL 1.9";
#else
const char D_800AE750_AF350[] = "9.6";
#endif
const char D_800AE754_AF354[] = "interrupt";
const char D_800AE760_AF360[] = "TLB modify";
const char D_800AE76C_AF36C[] = "TLB load or fetch";
const char D_800AE780_AF380[] = "TLB store";
const char D_800AE78C_AF38C[] = "addr load or fetch";
const char D_800AE7A0_AF3A0[] = "addr store";
const char D_800AE7AC_AF3AC[] = "bus error fetch";
const char D_800AE7BC_AF3BC[] = "bus error reference";
const char D_800AE7D0_AF3D0[] = "syscall";
const char D_800AE7D8_AF3D8[] = "breakpoint";
const char D_800AE7E4_AF3E4[] = "reserved instruction";
const char D_800AE7FC_AF3FC[] = "co-pro unusable";
const char D_800AE80C_AF40C[] = "overflow";
const char D_800AE818_AF418[] = "trap";
const char D_800AE820_AF420[] = "virtual coherency";
const char D_800AE834_AF434[] = "floating point";
const char D_800AE844_AF444[] = ">fault< ";
const char D_800AE850_AF450[] = "CORE";
const char D_800AE858_AF458[] = "";
#ifdef VERSION_kiosk
// These rodata symbols are contained within the relevant functions, which I didn't do for kiosk.
const char D_800AF40C[] = "%08x:%08x";
const char D_800AF418[] = "MEMORY REGION %d";
const char D_800AF42C[] = "MOD";
const char D_800AF430[] = "OFFSET";
const char D_800AF438[] = "SIZE";
const char D_800AF440[] = "ADDRESS";
const char D_800AF448[] = "Texture %d";
const char D_800AF454[] = "Module %d";
const char D_800AF460[] = "%d";
const char D_800AF464[] = "%08x";
const char D_800AF46C[] = "%d";
const char D_800AF470[] = "%08x";
const char D_800AF478[] = "Module %d at %08x";
const char D_800AF48C[] = "%1x";
const char D_800AF490[] = "%d lines logged";
const char D_800AF4A0[] = "Page %d/%d";
#endif

/**
 * Start the exception program counter thread.
 */
void diCpuTraceInit(void) {
    osCreateThread(&diCpuOSThread, 0, diCpuThread, 0, &diCpuThreadStack[STACKSIZE(STACK_EPC)], OS_PRIORITY_MAX);
    osStartThread(&diCpuOSThread);
}

void diCpuThread(UNUSED void *unused) {
    s32 sp2C;
    s32 s0 = 0;
    osCreateMesgQueue(&D_801024E0_BCD20, D_801024F8_BCD38, ARRAY_COUNT(D_801024F8_BCD38));
    osSetEventMesg(OS_EVENT_FAULT, &D_801024E0_BCD20, (OSMesg) RMON_MESG_FAULT);
    osSetEventMesg(OS_EVENT_CPU_BREAK, &D_801024E0_BCD20, (OSMesg) RMON_MESG_CPU_BREAK);
    osCreatePiManager(150, &D_80102538_BCD78, D_80102518_BCD58, ARRAY_COUNT(D_80102518_BCD58));
    while (1) {
        osRecvMesg(&D_801024E0_BCD20, (OSMesg) &sp2C, 1);
        s0 |= sp2C;
        if (!(s0 & RMON_MESG_FAULT) && !(s0 & RMON_MESG_CPU_BREAK)) {
            continue;
        }
        s0 &= ~RMON_MESG_FAULT;
        stop_all_threads_except_main();
        diCpuHandleFaultedThread();
    }
}

/**
 * Stop all threads except for the main thread 1
 */
void stop_all_threads_except_main(void) {
    OSThread *node = __osGetActiveQueue();
    while (node->priority != -1) {
        if (node->priority > OS_PRIORITY_IDLE && node->priority <= OS_PRIORITY_APPMAX) {
            osStopThread((OSThread *) &node->next);
        }
        node = node->tlnext;
    }
}

void diCpuWriteCrashDumpToPak(void *arg0) {
    u8 *dump;
    u32 *stack;
    s32 size;

    *(s32 *) CRASH_DUMP_WRAPPED = D_800A64D8_A70D8;
    *(s32 *) CRASH_DUMP_FIRST_LINE = D_800A64D0_A70D0;
    *(s32 *) CRASH_DUMP_NEXT_LINE = D_800A64D4_A70D4;
    dump = (u8 *) CRASH_DUMP_THREAD;
    bcopy(arg0, dump, 0x230);
    dump += CRASH_DUMP_STACK - CRASH_DUMP_THREAD;
    stack = (u32 *) (u32) ((OSThread *) arg0)->context.sp;
    bcopy(stack, dump, CRASH_DUMP_STACK_SIZE);
    D_80102554_BCD94 = stack;
    bcopy(stack, D_80102558_BCD98, CRASH_DUMP_STACK_SIZE);
    dump += CRASH_DUMP_STACK_SIZE;
    size = (s32) (dump - CRASH_DUMP_ADDRESS);
    if (size & 0x1F) {
        size = (size & ~0x1F) + 0x20;
    }
    packWriteFile(0, -1, (char *) D_800AE850_AF450, (char *) D_800AE858_AF458, (u8 *) CRASH_DUMP_ADDRESS, size);
}

// write_epc_data_to_cpak
void diCpuHandleFaultedThread(void) {
    OSThread *thread;

    for (thread = __osGetActiveQueue(); thread->priority != -1; thread = thread->tlnext) {
        if (thread->priority > OS_PRIORITY_IDLE) {
            if (thread->flags & 2 || thread->flags & 1) {
                break;
            }
        }
    }
    if (thread->priority != -1) {
        diCpuWriteCrashDumpToPak(thread);
    }
    diCpuShowCrashScreens(thread);
}

// interactive_crash_screens
void diCpuShowCrashScreens(OSThread *thread) {
    s32 i;
    s32 x;
    s32 prevPage;
    s32 page;
    s32 numPages;
    s32 buttons;
    s32 digit;
    s32 redraw;
    s32 firstSlot;
    s32 value;
    u32 *ptr;
    s32 offset;
    s32 address;
    MemoryPoolSlot *slot;
    MemoryPoolSlot *slots;
    s32 region;
    u32 tag;
    s32 shift;
    s32 y;

    prevPage = -1;
    page = 0;
    redraw = TRUE;
    // Anti Piracy Check
    if ((D_800A3320_A3F20 == 0) || (osCicId != 6105)) {
        while (1) {}
    }
    if (D_800A64D8_A70D8 == 0) {
        numPages = D_800A64D4_A70D4 / CRASH_LOG_LINES_PER_PAGE;
        if (D_800A64D4_A70D4 % CRASH_LOG_LINES_PER_PAGE) {
            numPages++;
        }
    } else {
        numPages = CRASH_LOG_LINES / CRASH_LOG_LINES_PER_PAGE;
    }
    numPages += 5;
    firstSlot = 0;
    region = 0;
    if (viGetVideoMode() != 0) {
        D_800A651C_A711C = 1;
    } else {
        D_800A651C_A711C = 0;
    }
    address = 0x80100000;
    digit = 1;
    for (x = 0; x < 100; x++) {
        diCpuClearCrashScreen();
    }
    if (debugMenuEnable == 0) {
        osWritebackDCacheAll();
        while (1) {}
    }
    osViSetSpecialFeatures(OS_VI_GAMMA_OFF | OS_VI_DIVOT_OFF | OS_VI_DITHER_FILTER_OFF);
    while (1) {
        joyRead(0, 2);
        buttons = joyGetPressed(0);
        if (buttons & A_BUTTON) {
            page++;
        } else if (buttons & B_BUTTON) {
            page--;
        }
        if (page < 0) {
            page = numPages;
        }
        if (page > numPages) {
            page = 0;
        }
        if (prevPage == CRASH_PAGE_MEMORY) {
            if (buttons & L_CBUTTONS) {
                redraw = TRUE;
                digit++;
                if (digit > 5) {
                    digit = 1;
                }
            }
            if (buttons & R_CBUTTONS) {
                redraw = TRUE;
                digit--;
                if (digit <= 0) {
                    digit = 5;
                }
            }
            if (buttons & (U_CBUTTONS | D_CBUTTONS)) {
                redraw = TRUE;
                shift = digit * 4;
                if (buttons & U_CBUTTONS) {
                    value = address;
                    value += 1 << shift;
                } else {
                    value = address;
                    value -= 1 << shift;
                }
                value &= 0xF << shift;
                value |= address & ~(0xF << shift);
                if ((u32) value >= MEM_VIEW_HIGHEST) {
                    value = MEM_VIEW_HIGHEST;
                }
                if ((u32) value <= MEM_VIEW_LOWEST) {
                    value = MEM_VIEW_LOWEST;
                }
                address = value;
            }
        }
        if (prevPage == CRASH_PAGE_REGIONS) {
            if (buttons & U_JPAD) {
                redraw = TRUE;
                firstSlot -= 18;
                if (firstSlot < 0) {
                    firstSlot = 0;
                }
            }
            if (buttons & D_JPAD) {
                firstSlot += 18;
                redraw = TRUE;
            }
            if ((buttons & U_CBUTTONS) && firstSlot > 0) {
                firstSlot--;
                redraw = TRUE;
            }
            if (buttons & D_CBUTTONS) {
                firstSlot++;
                redraw = TRUE;
            }
            if (buttons & Z_TRIG) {
                redraw = TRUE;
                region ^= 1;
            }
        }
        if (buttons & R_TRIG) {
            D_800A651C_A711C++;
            if (D_800A651C_A711C > 2) {
                D_800A651C_A711C = 0;
            }
            redraw = TRUE;
        }
        if (prevPage != page || redraw) {
            switch (page) {
                case CRASH_PAGE_EPC:
                    render_epc_lock_up_display((epcInfo *) thread);
                    break;
                case CRASH_PAGE_MEMORY:
                case CRASH_PAGE_STACK_1:
                case CRASH_PAGE_STACK_2:
                case CRASH_PAGE_STACK_3:
                    diCpuClearCrashScreen();
                    switch (page) {
                        default:
                            ptr = &D_80102558_BCD98[126];
                            break;
                        case CRASH_PAGE_MEMORY:
                            ptr = (u32 *) address + 40;
                            break;
                        case CRASH_PAGE_STACK_1:
                            ptr = &D_80102558_BCD98[42];
                            break;
                        case CRASH_PAGE_STACK_2:
                            ptr = &D_80102558_BCD98[84];
                            break;
                    }
                    for (x = 168; x > -128; x -= 148) {
                        i = 21;
                        while (i--) {
                            ptr--;
                            y = i + 3;
                            y <<= 3;
                            cpuXYPrintf(x, y, "%08x:%08x", ptr, *ptr);
                            if (page == CRASH_PAGE_MEMORY && i == 1) {
                                i = 0;
                            }
                        }
                    }
                    break;
                case CRASH_PAGE_REGIONS:
                    x = 0;
                    i = 44;
                    diCpuClearCrashScreen();
                    D_800A6520_A7120 = 1;
                    cpuXYPrintf(100, 24, "MEMORY REGION %d", region);
                    D_800A6520_A7120 = 2;
                    cpuXYPrintf(32, 32, "MOD");
                    cpuXYPrintf(72, 32, "OFFSET");
                    cpuXYPrintf(152, 32, "SIZE");
                    cpuXYPrintf(224, 32, "ADDRESS");
                    D_800A6520_A7120 = 0;
                    slots = mmGetSlotPtr(region);
                    slot = slots;
                    do {
                        if (slot->flags != 0) {
                            if (x >= firstSlot && x < firstSlot + 18) {
                                tag = slot->colourTag >> 24;
                                tag &= 0xFF;
                                value = slot->colourTag & 0xFFFFFF;
                                if (tag == 0xFF) {
                                    cpuXYPrintf(32, i, "Texture %d", value);
                                } else if (tag == 0xFE) {
                                    cpuXYPrintf(32, i, "Module %d", value);
                                } else {
                                    cpuXYPrintf(32, i, "%d", tag);
                                    cpuXYPrintf(72, i, "%08x", value);
                                }
                                cpuXYPrintf(152, i, "%d", slot->size);
                                cpuXYPrintf(224, i, "%08x", slot->data);
                                i += 8;
                            }
                            x++;
                        }
                        slot = &slots[slot->nextIndex];
                    } while (slot->nextIndex != -1);
                    break;
                default:
                    diCpuDrawCrashLogPage((page - 4) * CRASH_LOG_LINES_PER_PAGE);
                    break;
            }
            prevPage = page;
            redraw = FALSE;
            if (page == CRASH_PAGE_MEMORY) {
                if (runlinkGetAddressInfo(address, &value, &offset, NULL)) {
                    D_800A6520_A7120 = 1;
                    cpuXYPrintf(20, 24, "Module %d at %08x", value, offset);
                    D_800A6520_A7120 = 0;
                }
                x = address;
                i = 0;
                do {
                    if (i == digit) {
                        D_800A6520_A7120 = 1;
                    }
                    cpuXYPrintf(76 - i * 8, 32, "%1x", x & 0xF);
                    D_800A6520_A7120 = 0;
                    x >>= 4;
                    i++;
                } while (i < 8);
            }
            if (D_800A64D8_A70D8 == 0) {
                value = D_800A64D4_A70D4;
            } else {
                value = CRASH_LOG_LINES;
            }
            cpuXYPrintf(50, 200, "%d lines logged", value);
            cpuXYPrintf(220, 200, "Page %d/%d", page + 1, numPages + 1);
        }
        osWritebackDCacheAll();
    }
}

UNUSED void diCpuReportWatchpoint(u32 address) {
    s32 moduleAddress;
    s32 moduleId;
    s32 i;
    for (i = 0; i < 100; i++) {
        diCpuClearCrashScreen();
    }
    cpuXYPrintf(30, 80, "Watchpoint exception at %x\n", address);
    if (runlinkGetAddressInfo(address, &moduleId, &moduleAddress, NULL)) {
        cpuXYPrintf(30, 100, "Module %d at %08x", moduleId, moduleAddress);
    }
    while (1) {} // Infinite loop; waiting for the player to reset the console?
}

#ifdef VERSION_kiosk
const char D_800AF4DC[] = "%04d: %04d: %s";
const char D_800AF4EC[] = "Fault in thread %d   (%s)";
const char D_800AF508[] = "epc NULL";
const char D_800AF514[] = "epc %d,%x,%s";
const char D_800AF524[] = "epc %08x,?,?,?";
const char D_800AF534[] = "ra   NULL";
const char D_800AF540[] = "ra   %d,%x,%s";
const char D_800AF550[] = "ra   %08x,?,?,?";
const char D_800AF560[] = " cause\t\tmmAlloc(%d,%8x)\n";
const char D_800AF57C[] = "%s exception";
const char D_800AF58C[] = "cause\t\t\t%08x";
const char D_800AF59C[] = "crashed %s %s";
const char D_800AF5AC[] = "crashed %s type %d";
const char D_800AF5C0[] = "crashed %s unknown";
const char D_800AF5D4[] = "error %s %s";
const char D_800AF5E0[] = "error %s type %d";
const char D_800AF5F4[] = "error %s unknown";
const char D_800AF608[] = "aborted %s %s";
const char D_800AF618[] = "aborted %s type %d";
const char D_800AF62C[] = "aborted %s unknown";
const char D_800AF640[] = "badvaddr\t%08x";
const char D_800AF650[] = "free ram\t\t%08x";
const char D_800AF660[] = "at 0x%08x v0 0x%08x";
const char D_800AF674[] = "v1 0x%08x a0 0x%08x";
const char D_800AF688[] = "a1 0x%08x a2 0x%08x";
const char D_800AF69C[] = "a3 0x%08x t0 0x%08x";
const char D_800AF6B0[] = "t1 0x%08x t2 0x%08x";
const char D_800AF6C4[] = "t3 0x%08x t4 0x%08x";
const char D_800AF6D8[] = "t5 0x%08x t6 0x%08x";
const char D_800AF6EC[] = "t7 0x%08x s0 0x%08x";
const char D_800AF700[] = "s1 0x%08x s2 0x%08x";
const char D_800AF714[] = "s3 0x%08x s4 0x%08x";
const char D_800AF728[] = "s5 0x%08x s6 0x%08x";
const char D_800AF73C[] = "s7 0x%08x t8 0x%08x";
const char D_800AF750[] = "t9 0x%08x gp 0x%08x";
const char D_800AF764[] = "sp 0x%08x s8 0x%08x";
const char D_800AF778[] = "sr 0x%08x";
const char D_800AF784[] = "Level is\t\t\t%s";
const char D_800AF794[] = "Position is\t%.1f, %.1f, %.1f";
const char D_800AF7B4[] = "Track polygon buffer overflow";
const char D_800AF7D4[] = "Track edge buffer overflow";
const char D_800AF7F0[] = "Object polygon buffer overflow";
const char D_800AF810[] = "Object edge buffer overflow";
#endif

void diCpuLogMessage(const char *format, ...) {
    va_list args;
    s32 i;
    char *line;
    char *src;
    char s[255];

    va_start(args, format);
    vsprintf(s, format, args);
    va_end(args);

    line = (char *) (CRASH_DUMP_ADDRESS + D_800A64D4_A70D4 * CRASH_LOG_LINE_LENGTH);
    src = s;
    i = 0;
    while (*src != '\0' && i < CRASH_LOG_LINE_LENGTH - 1) {
        *line++ = *src++;
        i++;
    }
    *line = '\0';
    D_800A64D4_A70D4++;
    if (D_800A64D4_A70D4 >= CRASH_LOG_LINES) {
        D_800A64D8_A70D8 = 1;
        D_800A64D4_A70D4 = 0;
    }
    if (D_800A64D8_A70D8 != 0) {
        D_800A64D0_A70D0 = D_800A64D4_A70D4;
    }
}

void diCpuDrawCrashLogPage(s32 firstLine) {
    s32 line;
    s32 i;
    s32 y;
    s32 done;

    done = FALSE;
    diCpuClearCrashScreen();
    line = firstLine + D_800A64D0_A70D0;
    if (line >= CRASH_LOG_LINES) {
        line -= CRASH_LOG_LINES;
    }
    for (i = 0, y = 30; i < CRASH_LOG_LINES_PER_PAGE && !done; i++) {
        if (D_800A64D8_A70D8 == 0 && line >= D_800A64D4_A70D4) {
            done = TRUE;
        }
        if (!done) {
            cpuXYPrintf(20, y, "%04d: %04d: %s", i + firstLine, line,
                        (char *) (CRASH_DUMP_ADDRESS + line * CRASH_LOG_LINE_LENGTH));
            line++;
            y += 8;
            if (line >= CRASH_LOG_LINES) {
                line -= CRASH_LOG_LINES;
            }
        }
    }
}

void render_epc_lock_up_display(epcInfo *arg0);

void diCpuTraceMallocFault(s32 epc, s32 size, u32 colourTag) {
    epcInfo epcinfo;
    bzero(&epcinfo, sizeof(epcInfo));
    epcinfo.epc = epc & 0xFFFFFFFFFFFFFFFF;
    epcinfo.a0 = size;
    epcinfo.a1 = colourTag;
    epcinfo.cause = -1;
    render_epc_lock_up_display(&epcinfo);
    osWritebackDCacheAll();
    while (1) {}
}

s32 diCpuTraceGetFault(void) {
    return 0;
}

void diCpuTraceTick(s32 arg0) {
    D_800A64CC_A70CC += arg0;
    if (D_800A64CC_A70CC > 60) {
        D_800A64CC_A70CC = 0;
        D_800A64C8_A70C8++;
    }
}

void render_epc_lock_up_display(epcInfo *arg0) {
    __OSThreadContext *context;
    s32 moduleId;
    s32 moduleAddress;
    LevelHeader *level;
    Object *player;
    u32 exceptionCode;
    char *symbolName;

    diCpuClearCrashScreen();
    context = &((OSThread *) arg0)->context;
    cpuXYPrintf(32, 24, "Fault in thread %d   (%s)", ((OSThread *) arg0)->id, D_800A64C0_A70C0);
    if (context->pc == 0) {
        cpuXYPrintf(32, 34, "epc NULL");
    } else if (runlinkGetAddressInfo(context->pc, &moduleId, &moduleAddress, &symbolName)) {
        cpuXYPrintf(32, 34, "epc %d,%x", moduleId, moduleAddress);
    } else {
        cpuXYPrintf(32, 34, "epc %08x,?,?,?", context->pc);
    }
    if ((u32) context->ra == 0) {
        cpuXYPrintf(32, 40, "ra   NULL");
    } else if (runlinkGetAddressInfo((u32) context->ra, &moduleId, &moduleAddress, &symbolName)) {
        cpuXYPrintf(32, 40, "ra   %d,%x", moduleId, moduleAddress);
    } else {
        cpuXYPrintf(32, 40, "ra   %08x,?,?,?", (u32) context->ra);
    }
    if (context->cause == (u32) -1) {
        cpuXYPrintf(32, 46, " cause\t\tmmAlloc(%d,%8x)\n", (u32) context->a0, (u32) context->a1);
    } else if ((exceptionCode = (context->cause >> 2) & 0x1F) < 16) {
        cpuXYPrintf(32, 46, "%s exception", D_800A64DC_A70DC[exceptionCode]);
    } else {
        cpuXYPrintf(32, 46, "cause\t\t\t%08x", context->cause);
    }
    if (D_800A3348_A3F48 != 4 && D_800A333C_A3F3C != 0) {
        switch (D_800A3348_A3F48) {
            case 1:
                if (D_800A3344_A3F44 != NULL) {
                    cpuXYPrintf(32, 52, "crashed %s %s", errorStringPointers[D_800A333C_A3F3C], D_800A3344_A3F44);
                } else if (D_800A3340_A3F40 != NULL) {
                    cpuXYPrintf(32, 52, "crashed %s type %d", errorStringPointers[D_800A333C_A3F3C],
                                D_800A3340_A3F40->behaviorId);
                } else {
                    cpuXYPrintf(32, 52, "crashed %s unknown", errorStringPointers[D_800A333C_A3F3C]);
                }
                break;
            case 3:
                if (D_800A3344_A3F44 != NULL) {
                    cpuXYPrintf(32, 52, "error %s %s", errorStringPointers[D_800A333C_A3F3C], D_800A3344_A3F44);
                } else if (D_800A3340_A3F40 != NULL) {
                    cpuXYPrintf(32, 52, "error %s type %d", errorStringPointers[D_800A333C_A3F3C],
                                D_800A3340_A3F40->behaviorId);
                } else {
                    cpuXYPrintf(32, 52, "error %s unknown", errorStringPointers[D_800A333C_A3F3C]);
                }
                break;
            case 2:
                if (D_800A3344_A3F44 != NULL) {
                    cpuXYPrintf(32, 52, "aborted %s %s", errorStringPointers[D_800A333C_A3F3C], D_800A3344_A3F44);
                } else if (D_800A3340_A3F40 != NULL) {
                    cpuXYPrintf(32, 52, "aborted %s type %d", errorStringPointers[D_800A333C_A3F3C],
                                D_800A3340_A3F40->behaviorId);
                } else {
                    cpuXYPrintf(32, 52, "aborted %s unknown", errorStringPointers[D_800A333C_A3F3C]);
                }
                break;
        }
    } else {
        cpuXYPrintf(32, 52, "badvaddr\t%08x", context->badvaddr);
    }
    cpuXYPrintf(32, 58, "free ram\t\t%08x", FreeRAM);
    cpuXYPrintf(32, 68, "at 0x%08x v0 0x%08x", (u32) context->at, (u32) context->v0);
    cpuXYPrintf(32, 74, "v1 0x%08x a0 0x%08x", (u32) context->v1, (u32) context->a0);
    cpuXYPrintf(32, 80, "a1 0x%08x a2 0x%08x", (u32) context->a1, (u32) context->a2);
    cpuXYPrintf(32, 86, "a3 0x%08x t0 0x%08x", (u32) context->a3, (u32) context->t0);
    cpuXYPrintf(32, 92, "t1 0x%08x t2 0x%08x", (u32) context->t1, (u32) context->t2);
    cpuXYPrintf(32, 98, "t3 0x%08x t4 0x%08x", (u32) context->t3, (u32) context->t4);
    cpuXYPrintf(32, 104, "t5 0x%08x t6 0x%08x", (u32) context->t5, (u32) context->t6);
    cpuXYPrintf(32, 110, "t7 0x%08x s0 0x%08x", (u32) context->t7, (u32) context->s0);
    cpuXYPrintf(32, 116, "s1 0x%08x s2 0x%08x", (u32) context->s1, (u32) context->s2);
    cpuXYPrintf(32, 122, "s3 0x%08x s4 0x%08x", (u32) context->s3, (u32) context->s4);
    cpuXYPrintf(32, 128, "s5 0x%08x s6 0x%08x", (u32) context->s5, (u32) context->s6);
    cpuXYPrintf(32, 134, "s7 0x%08x t8 0x%08x", (u32) context->s7, (u32) context->t8);
    cpuXYPrintf(32, 140, "t9 0x%08x gp 0x%08x", (u32) context->t9, (u32) context->gp);
    cpuXYPrintf(32, 146, "sp 0x%08x s8 0x%08x", (u32) context->sp, (u32) context->s8);
    cpuXYPrintf(32, 152, "sr 0x%08x", context->sr);
    level = levelGetLevel();
    if (level != NULL && ((u32) level & 0x80000000)) {
        cpuXYPrintf(32, 164, "Level is\t\t\t%s", level);
    }
    player = objGetPlayerNo(0);
    if (player != NULL && ((u32) player & 0x80000000)) {
        cpuXYPrintf(32, 170, "Position is\t%.1f, %.1f, %.1f", &player->segment.trans.x_position,
                    &player->segment.trans.y_position, &player->segment.trans.z_position);
    }
    if (cpuTraceTrackBufStatus & 1) {
        cpuXYPrintf(32, 176, "Track polygon buffer overflow");
    }
    if (cpuTraceTrackBufStatus & 2) {
        cpuXYPrintf(32, 182, "Track edge buffer overflow");
    }
    if (cpuTraceTrackBufStatus & 4) {
        cpuXYPrintf(32, 188, "Object polygon buffer overflow");
    }
    if (cpuTraceTrackBufStatus & 8) {
        cpuXYPrintf(32, 194, "Object edge buffer overflow");
    }
}

void diCpuDrawCrashGlyph(s32 x, s32 y, u16 *glyph) {
    s32 row;
    s32 repeat;
    u16 *palette;
    u16 *line;
    u16 *dst;
    u16 bits;
    s32 width;
    s32 height;

    viGetCurrentSize(&width, &height);
    line = (y * width + x) + (u16 *) otherScreen;
    row = 5;
    if (D_800A6520_A7120 == 2) {
        palette = D_800A6778_A7378;
    } else if (D_800A6520_A7120 != 0) {
        palette = D_800A6770_A7370;
    } else {
        palette = D_800A6768_A7368;
    }
    while (row--) {
        repeat = 1;
        if (D_800A651C_A711C != 0) {
            repeat = 2;
        }
        while (repeat--) {
            bits = *glyph;
            dst = line;
            while (bits) {
                *dst++ = palette[bits & 3];
                bits >>= 2;
            }
            line += width;
        }
        glyph++;
    }
}

void diCpuDrawCrashString(s32 x, s32 y, char *s) {
    char c;

    while (*s != '\0') {
        c = *s++;
        if (c >= 'a' && c <= 'z') {
            c -= 'a' - 'A';
        }
        if (c == '\n') {
            y += 6;
            x = 32;
        } else if (c == '\t') {
            x = x - (x & 0xF) + 16;
        } else if (c == ' ') {
            x += 4;
        } else if (c > ' ' && c <= 'Z') {
            diCpuDrawCrashGlyph(x, y, &D_800A6524_A7124[(c - '!') * 5]);
            x += 8;
        }
    }
}

void cpuXYPrintf(s32 x, s32 y, const char *format, ...) {
    va_list args;
    char s[255];

    va_start(args, format);
    vsprintf(s, format, args);
    va_end(args);

    if (D_800A651C_A711C != 0) {
        if (D_800A651C_A711C == 1) {
            y -= 8;
        } else {
            y -= 104;
        }
        if (y >= 0 && y < 116) {
            y *= 2;
            goto block_7;
        }
    } else {
    block_7:
        diCpuDrawCrashString(x, y, s);
    }
}

// Zeroes out `otherScreen`
void diCpuClearCrashScreen(void) {
    UNUSED s32 pad;
    s32 height;
    s32 width;
    s32 screenSize;
    u16 *pixel;

    viGetCurrentSize(&height, &width);
    screenSize = height * width;
    pixel = (u16 *) otherScreen;
    while (screenSize--) {
        *pixel++ = 0;
    }
}

extern u32 __osRdbSend(u8 *buf, u32 size, u32 type);
void __rmonSendFault(OSThread *thread) {
    volatile float f UNUSED;
    u8 *tPtr;
    u32 sent = 0;

    /* touch fpu to ensure registers are saved to the context structure */
    f = 0.0f;

    tPtr = (u8 *) thread;
    // sizeof(OSThread) in original, 0x230 in this.
    // TrapDanglingJump is __osRdbSend in the orginal
    while (sent < 0x230) {
        sent += __osRdbSend(tPtr + sent, 0x230 - sent, RDB_TYPE_GtoH_FAULT);
    }
}
