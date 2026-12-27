// ##############################################################################################
// # Core Wii OS functions                                                                      #
// #                                                                                            #
// # Memory arenas, logging, time, interrupts and cache control; threads, mutexes and message   #
// # queues are in os_thread.cpp.                                                               #
// ##############################################################################################

#include "host.h"
#include "rvl_internal.h"
#include <revolution.h>
#include <revolution/os/OSBootInfo.h>

// ##############################################################################################
// # Memory arenas                                                                              #
// #                                                                                            #
// # The Wii has two memory banks, MEM1 and MEM2, and the game builds its heaps inside the      #
// # "arenas" the OS gives it in each. Here both arenas come from the 3DS application heap, at  #
// # sizes that keep the game's own heap layout working (the comments below say why each size   #
// # is what it is), with a smaller reserve for the port's own allocations.                     #
// ##############################################################################################
// Sizes of the two Wii memory arenas. MEM1 holds the root heap; the first 14 MB of MEM2
// stand in for the audio RAM and the rest becomes the "GDDR3" heap.
// On the Wii the game's code and data take the first 6.7 MB of MEM1 (its arena is about
// 17 MB); here they live elsewhere, so MEM1 is 20 MB and the rest goes to MEM2.
static const u32 kMem1ArenaSize = 20 * 1024 * 1024;
// With the 96 MB of an Old 3DS, the size of the Wii's arena: the game's scene heaps are made for it.
static const u32 kMem1ArenaLowSize = 17 * 1024 * 1024;
// The Wii's dummy ARAM takes the bottom 14 MB of MEM2 for JAudio's waves. With NW4C audio no
// JAudio wave is loaded (snd/OverwriteJAudio.cpp) and it is 1 MB (HeapMemoryWatcher.cpp,
// GameSystem.cpp, AudParams.cpp, __3DS__): MEM2 is 13 MB smaller, the game's heaps unchanged.
static const u32 kDummyAramSize = 0x100000;
static const u32 kDummyAramSaved = 0xE00000 - kDummyAramSize;
static const u32 kMem2ArenaMinSize = kDummyAramSize + 24 * 1024 * 1024;
// The Wii's MEM2 arena for this game (0x90000000-0x933E0000), plus headroom: the port's
// stationed data fill the GDDR3 heaps more than the Wii's apparently do (with the Wii's size,
// the scene heap left for a stage was 1.8 MB, too small for the bloom textures of
// EggStarGalaxy), so MEM2 grows by up to 5 MB when the 3DS has the memory. Less the 13 MB of
// dummy ARAM no longer needed (above).
static const u32 kMem2ArenaWiiSize = 0x33E0000 - kDummyAramSaved;
static const u32 kMem2ArenaMaxSize = kMem2ArenaWiiSize + 5 * 1024 * 1024;

// Memory the host keeps for itself from the application heap. Textures and GPU buffers come
// from the separate linear heap, so this only covers small allocations (about 1.7 MB are in
// use with the title scene loaded). With 4 MB, MEM2 ended up 320 KB smaller than the Wii's,
// and stages ran out of scene heap.
static const u32 kHostReserve = 3 * 1024 * 1024;
// About 1.5 MB stayed in use through the stages of the console logs. With 2.5 MB the NW4C sound
// index (about 1.2 MB while it is built, 167 KB kept) found 133 KB free (CIA 0.25.2).
static const u32 kHostLowReserve = 3 * 1024 * 1024;

// Emulated Wii low memory (0x80000000-0x80003FFF). Only the boot info is filled in.
u8 rvlLowMemory[0x4000] ATTRIBUTE_ALIGN(32);

static void initLowMemory() {
    OSBootInfo* info = reinterpret_cast< OSBootInfo* >(rvlLowMemory);
    memcpy(info->DVDDiskID.gameName, "RMGE", 4);
    memcpy(info->DVDDiskID.company, "01", 2);
    info->memorySize = 0x01800000;
}

static void* sArenaLo;
static void* sArenaHi;
static void* sMem2ArenaLo;
static void* sMem2ArenaHi;

static void initArenas() {
    if (sArenaLo != nullptr) {
        return;
    }

    initLowMemory();

    u32 freeBytes = hostGetFreeMemory();
    const u32 mem1Size = hostLowMemory() ? kMem1ArenaLowSize : kMem1ArenaSize;
    const u32 reserve = hostLowMemory() ? kHostLowReserve : kHostReserve;
    u32 mem2Size = kMem2ArenaMaxSize;
    if (freeBytes < mem1Size + mem2Size + reserve) {
        mem2Size = freeBytes > mem1Size + reserve ? freeBytes - mem1Size - reserve : 0;
        mem2Size &= ~0xFFFFu;
    }

    hostLog("Memory: %lu KB free, MEM1 %lu KB, MEM2 %lu KB\n", freeBytes / 1024, mem1Size / 1024, mem2Size / 1024);
    if (mem2Size < kMem2ArenaMinSize) {
        // RAM, not SD space: a tester with 19 GB free on the SD read it that way (GitHub issue 6).
        // A New 3DS can give the app only the smaller memory mode (about 33 MB free), e.g. when it
        // is started while another CFW app is still open (owner, 24 Nov 2026); started again from
        // the HOME Menu it gets the full mode. The text stays general: the cause may be another.
        // Lines of at most 40 characters, the bottom screen's width.
        hostFatal("Not enough RAM for the game\n"
                  "(%lu KB free). This is the console's\n"
                  "memory, not the SD card.\n\n"
                  "Close the game, go back to the HOME\n"
                  "Menu and start it again from its icon.\n"
                  "If it keeps happening, report it in\n"
                  "#bug-reports on the official GalaxyCTR\n"
                  "Discord server.\n\n"
                  "The game needs a New 3DS, New 3DS XL\n"
                  "or New 2DS XL.",
                  freeBytes / 1024);
    }

    u8* mem1 = static_cast< u8* >(hostAllocAligned(mem1Size, 32));
    u8* mem2 = static_cast< u8* >(hostAllocAligned(mem2Size, 32));
    if (mem1 == nullptr || mem2 == nullptr) {
        hostFatal("Could not allocate the game arenas.");
    }

    sArenaLo = mem1;
    sArenaHi = mem1 + mem1Size;
    sMem2ArenaLo = mem2;
    sMem2ArenaHi = mem2 + mem2Size;
}

extern "C" {

// ##############################################################################################
// # Arena bounds, and the OS log                                                               #
// #                                                                                            #
// # The game reads and moves the arena bounds as it carves out its heaps. OSReport goes to the #
// # port's log (host/main.c); OSPanic stops with a fatal error.                                #
// ##############################################################################################
void* OSGetArenaLo(void) {
    initArenas();
    return sArenaLo;
}

void* OSGetArenaHi(void) {
    initArenas();
    return sArenaHi;
}

void OSSetArenaLo(void* pAddr) {
    sArenaLo = pAddr;
}

void OSSetArenaHi(void* pAddr) {
    sArenaHi = pAddr;
}

void* OSGetMEM2ArenaLo(void) {
    initArenas();
    return sMem2ArenaLo;
}

void* OSGetMEM2ArenaHi(void) {
    initArenas();
    return sMem2ArenaHi;
}

void OSSetMEM2ArenaLo(void* pAddr) {
    sMem2ArenaLo = pAddr;
}

void OSSetMEM2ArenaHi(void* pAddr) {
    sMem2ArenaHi = pAddr;
}

// The game only uses OSInitAlloc to give the OS heap a range; the SDK heap itself is unused.
void* OSInitAlloc(void* pArenaStart, void* pArenaEnd, int maxHeaps) {
    return pArenaStart;
}

void OSReport(const char* pFormat, ...) {
    va_list args;
    va_start(args, pFormat);
    hostVLog(pFormat, args);
    va_end(args);
}

void OSVReport(const char* pFormat, va_list args) {
    hostVLog(pFormat, args);
}

void OSPanic(const char* pFile, int line, const char* pFormat, ...) {
    va_list args;
    va_start(args, pFormat);
    hostLog("OSPanic at %s:%d\n", pFile, line);
    hostVLog(pFormat, args);
    va_end(args);
    hostFatal("The game stopped (OSPanic).");
}

void OSRegisterVersion(const char* pVersion) {
}

// ##############################################################################################
// # Time                                                                                       #
// #                                                                                            #
// # Wii time from the 3DS clock and system tick (details below).                               #
// ##############################################################################################
// Time is reported in Wii timer ticks (OS_TIMER_CLOCK) so that game timing stays unchanged.
// Like on the Wii, OSGetTime counts from 2000-01-01: the wall clock is read once at startup
// and the high-resolution system tick provides the elapsed time from then on.
static bool sTimeInitialized;
static OSTime sBaseTime;
static u64 sBaseTick;

static void initTime() {
    if (!sTimeInitialized) {
        sTimeInitialized = true;
        sBaseTime = static_cast< OSTime >(hostGetMillisecondsSince2000()) * (OS_TIMER_CLOCK / 1000);
        sBaseTick = hostGetTick();
    }
}

OSTime OSGetTime(void) {
    initTime();
    u64 tick = hostGetTick() - sBaseTick;
    u64 freq = hostGetTickFrequency();
    return sBaseTime + static_cast< OSTime >((tick / freq) * OS_TIMER_CLOCK + (tick % freq) * OS_TIMER_CLOCK / freq);
}

OSTick OSGetTick(void) {
    return static_cast< OSTick >(OSGetTime());
}

OSTime __OSGetSystemTime(void) {
    return OSGetTime();
}

void OSTicksToCalendarTime(OSTime ticks, OSCalendarTime* pTime) {
    s64 msec = ticks / (OS_TIMER_CLOCK / 1000);
    hostGetCalendarTime(msec, &pTime->year, &pTime->mon, &pTime->mday, &pTime->hour, &pTime->min, &pTime->sec, &pTime->wday, &pTime->yday);
    pTime->msec = static_cast< int >(msec % 1000);
    pTime->usec = 0;
}

// ##############################################################################################
// # Interrupts                                                                                 #
// #                                                                                            #
// # Disabling interrupts postpones the handlers; enabling them again delivers what is pending  #
// # (os_thread.cpp). Each thread keeps its own enable state, as the Wii keeps it in each       #
// # thread's saved MSR register.                                                               #
// ##############################################################################################
// Only one game thread runs at a time (see os_thread.cpp), so disabling interrupts only
// has to postpone interrupt handlers: they are delivered once interrupts are enabled again.
static BOOL sInterruptsEnabled = TRUE;

BOOL OSDisableInterrupts(void) {
    BOOL prev = sInterruptsEnabled;
    sInterruptsEnabled = FALSE;
    return prev;
}

BOOL OSEnableInterrupts(void) {
    BOOL prev = sInterruptsEnabled;
    sInterruptsEnabled = TRUE;
    if (!prev) {
        rvlInterruptsEnabled();
    }
    return prev;
}

// For loops that wait for an interrupt handler to change a variable (the Wii delivers
// interrupts at any instruction; here only at the points above): delivers pending
// interrupts if interrupts are enabled.
extern "C" void rvlPollInterrupts(void) {
    if (sInterruptsEnabled) {
        rvlInterruptsEnabled();
    }
}

BOOL rvlInterruptLevel() {
    return sInterruptsEnabled;
}

void rvlSetInterruptLevel(BOOL level) {
    sInterruptsEnabled = level;
}

BOOL OSRestoreInterrupts(BOOL level) {
    BOOL prev = sInterruptsEnabled;
    sInterruptsEnabled = level;
    if (level && !prev) {
        rvlInterruptsEnabled();
    }
    return prev;
}

// ##############################################################################################
// # Caches and PowerPC registers                                                               #
// #                                                                                            #
// # The Wii game flushes its caches for the Wii's GPU and DMA; on the 3DS the renderer flushes #
// # what the GPU reads itself, so these do nothing. The PowerPC registers the game touches     #
// # read as their neutral values.                                                              #
// ##############################################################################################
// The CPU caches are coherent from the game's point of view; the GPU layer flushes what it needs
// (the native renderer uploads its own vertices: nothing the game writes is read by the GPU).
void DCFlushRange(void* pAddr, u32 size) {
}

void DCStoreRange(void* pAddr, u32 size) {
}

void DCStoreRangeNoSync(void* pAddr, u32 size) {
}

void DCInvalidateRange(void* pAddr, u32 size) {
}

void DCZeroRange(void* pAddr, u32 size) {
    memset(pAddr, 0, size);
}

void LCEnable(void) {
}

void LCDisable(void) {
}

u32 PPCMfmsr(void) {
    return 0;
}

void PPCMtmsr(u32 value) {
}

void PPCSync(void) {
}

void OSProtectRange(u32 channel, void* pAddr, u32 size, u32 control) {
}

BOOL OSGetResetButtonState(void) {
    return 0;
}

u32 OSGetStackPointer(void) {
    return reinterpret_cast< u32 >(__builtin_frame_address(0));
}

void OSFillFPUContext(OSContext* pContext) {
}

}  // extern "C"

u64 rvlOSTimeToHostTick(OSTime time) {
    initTime();
    if (time <= sBaseTime) {
        return sBaseTick;
    }

    u64 delta = static_cast< u64 >(time - sBaseTime);
    u64 freq = hostGetTickFrequency();
    return sBaseTick + (delta / OS_TIMER_CLOCK) * freq + (delta % OS_TIMER_CLOCK) * freq / OS_TIMER_CLOCK;
}
