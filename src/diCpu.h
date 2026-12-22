#ifndef _DICPU_H_
#define _DICPU_H_

#include <PR/ultratypes.h>
#include <PR/os_thread.h>
#include <PR/os_message.h>
#include "stacks.h"

void _bcopy(const void *, void *, size_t);

extern OSThread diCpuOSThread;
void diCpuThread(void *);
extern u64 diCpuThreadStack[STACKSIZE(STACK_EPC)];
extern OSMesgQueue D_801024E0_BCD20;
extern OSMesg D_801024F8_BCD38[8];
extern OSMesg D_80102518_BCD58[8];
extern OSMesgQueue D_80102538_BCD78;
extern s32 D_800A64C8_A70C8;
extern s32 D_800A64CC_A70CC;
extern s32 D_800A651C_A711C;

void diCpuHandleFaultedThread(void);
void stop_all_threads_except_main(void);
void diCpuWriteCrashDumpToPak(void *arg0);
void diCpuTraceInit(void);
void diCpuDrawCrashString(s32 x, s32 y, char *s);
void cpuXYPrintf(s32 x, s32 y, const char *format, ...);
void diCpuClearCrashScreen(void);
void diCpuShowCrashScreens(OSThread *);

#endif
