// ##############################################################################################
// # Memory, time and system settings                                                           #
// #                                                                                            #
// # Small services for the game half: the size of the console's memory, the heaps libctru sets #
// # up, the clock in the Wii's terms, the system language, and address checks for the debug    #
// # tools.                                                                                     #
// ##############################################################################################
#include "host.h"

#include <3ds.h>
#include <malloc.h>
#include <time.h>
#include <unistd.h>

// ##############################################################################################
// # Memory                                                                                     #
// #                                                                                            #
// # libctru splits the application's memory into the normal heap (malloc, the game's Wii       #
// # heaps) and the linear heap (memory the GPU and DSP can read: textures, vertex buffers,     #
// # audio). With 96 MB or less (an Old 3DS) the linear heap is made smaller than libctru's 32  #
// # MB, because its textures can be dropped and made again (rvl/jut_texture.cpp) while the     #
// # game's heaps cannot. __wrap___system_allocateHeaps replaces libctru's own function at link #
// # time (tools/3ds/configure.py, --wrap).                                                     #
// ##############################################################################################
// Bounds of the application heap that libctru sets up for malloc.
extern u32 __ctru_heap;
extern u32 __ctru_heap_size;

int hostLowMemory(void) {
    return osGetMemRegionSize(MEMREGION_APPLICATION) <= 96 * 1024 * 1024;
}

// libctru's split gives the linear heap 32 MB: too much of 96 MB, where the textures it holds can
// be dropped and made again (jut_texture.cpp) while the game's heaps cannot.
#define LOW_MEMORY_LINEAR_HEAP (22 * 1024 * 1024)
extern u32 __ctru_linear_heap;
extern u32 __ctru_linear_heap_size;
void __real___system_allocateHeaps(void);

// ##############################################################################################
// # Heaps in large pages                                                                       #
// #                                                                                            #
// # The processor remembers where 64 pages of memory are, and for any other page it reads the  #
// # tables the system keeps in memory. With pages of 4 KB a loop at the Star Festival does it  #
// # about 13000 times, with pages of 1 MB about 350 (tests/world). The system uses pages of    #
// # 1 MB only where the address the program sees and the real one agree in their last 20 bits. #
// # The linear heap always does, and tools/3ds/place_program.py gives the program a size that  #
// # makes it so. The normal heap ends right under the program, so here its size is moved by up #
// # to 512 KB, taken from or given to the linear heap, until it begins on a whole megabyte.    #
// #                                                                                            #
// # The real address comes from a system call of Luma3DS, asked only where Luma3DS answers     #
// # for its version. Without it the heaps keep the sizes they had.                             #
// ##############################################################################################
#define SECTION_BYTES 0x100000u

static u32 realAddress(u32 address) {
    s64 version;
    if (R_FAILED(svcGetSystemInfo(&version, 0x10000, 0))) {
        return 0;
    }
    register u32 r0 __asm__("r0") = address;
    register u32 r1 __asm__("r1") = 0;  // for reading
    __asm__ volatile("svc 0x90" : "+r"(r0), "+r"(r1) : : "r2", "r3", "r12", "memory", "cc");
    return r0;
}

// Where the memory taken next will end: a page is taken from there and given back.
static u32 heapEndAddress(void) {
    u32 page, unused;
    if (R_FAILED(svcControlMemory(&page, OS_HEAP_AREA_BEGIN, 0, 0x1000, MEMOP_ALLOC,
                                  MEMPERM_READWRITE))) {
        return 0;
    }
    const u32 real = realAddress(page);
    svcControlMemory(&unused, page, 0, 0x1000, MEMOP_FREE, MEMPERM_DONTCARE);
    return real != 0 ? real + 0x1000 : 0;
}

static void beginHeapOnSection(u32 remaining) {
    const u32 end = heapEndAddress();
    if (end <= __ctru_heap_size) {
        return;
    }
    const u32 before = (end - __ctru_heap_size) % SECTION_BYTES;
    const u32 larger = __ctru_heap_size + before;
    if (before <= SECTION_BYTES / 2 && larger <= OS_HEAP_AREA_END - OS_HEAP_AREA_BEGIN) {
        __ctru_heap_size = larger;
    } else {
        __ctru_heap_size = larger - SECTION_BYTES;
    }
    __ctru_linear_heap_size = remaining - __ctru_heap_size;
}

void __wrap___system_allocateHeaps(void) {
    Handle limit = 0;
    s64 maxCommit = 0, currentCommit = 0;
    ResourceLimitType type = RESLIMIT_COMMIT;
    if (hostLowMemory() && R_SUCCEEDED(svcGetResourceLimit(&limit, CUR_PROCESS_HANDLE))) {
        svcGetResourceLimitLimitValues(&maxCommit, limit, &type, 1);
        svcGetResourceLimitCurrentValues(&currentCommit, limit, &type, 1);
        svcCloseHandle(limit);
        u32 remaining = (u32)(maxCommit - currentCommit) & ~0xFFFu;
        if (remaining > LOW_MEMORY_LINEAR_HEAP) {
            __ctru_linear_heap_size = LOW_MEMORY_LINEAR_HEAP;
            __ctru_heap_size = remaining - LOW_MEMORY_LINEAR_HEAP;
            beginHeapOnSection(remaining);
        }
    }
    __real___system_allocateHeaps();
}

unsigned long hostGetFreeMemory(void) {
    u32 heapEnd = __ctru_heap + __ctru_heap_size;
    u32 brk = (u32)sbrk(0);
    struct mallinfo info = mallinfo();
    return (heapEnd - brk) + info.fordblks;
}

void* hostAllocAligned(unsigned long size, unsigned long alignment) {
    return memalign(alignment, size);
}

// ##############################################################################################
// # What memory costs on this console                                                          #
// #                                                                                            #
// # Written to the log once, at the start (about 5 ms): where the program and the heaps are,   #
// # and how many cycles the processor waits for a line of memory that is not in its cache. If  #
// # a line of another page costs much more than one of the same page, the system gave that     #
// # memory pages of 4 KB ("Heaps in large pages", above). The other numbers tell what is worth #
// # doing about the waits: lines asked for together or in advance, and the price of the        #
// # system's own calls. The cost test on the PC (tests/world) counts with these numbers.       #
// ##############################################################################################
enum { WAIT_EACH, FOUR_TOGETHER, ASK_AHEAD };

// Cycles for each of 256 lines, step bytes apart: the best of 4 tries, each on lines of its own.
static u32 lineCycles(u32 from, u32 step, int way) {
    u32 best = ~0u;
    for (u32 pass = 0; pass < 4; pass++) {
        u32 at = from + pass * (step == 32 ? 0x2000 : 0x420), count = 256, value = 0;
        const u64 start = svcGetSystemTick();
        if (way == WAIT_EACH) {
            __asm__ volatile("1: ldr %1, [%0]\n and %1, %1, #0\n add %0, %0, %3\n"
                             " add %0, %0, %1\n subs %2, %2, #1\n bne 1b"
                             : "+r"(at), "+r"(value), "+r"(count) : "r"(step) : "cc");
        } else if (way == FOUR_TOGETHER) {
            __asm__ volatile("1: ldr %1, [%0]\n ldr r3, [%0, #32]\n ldr r12, [%0, #64]\n"
                             " ldr lr, [%0, #96]\n add %0, %0, #128\n add r3, r3, r12\n"
                             " add %1, %1, lr\n subs %2, %2, #4\n bne 1b"
                             : "+r"(at), "+r"(value), "+r"(count) : : "r3", "r12", "lr", "cc");
        } else {
            __asm__ volatile("1: pld [%0, #128]\n ldr %1, [%0]\n and %1, %1, #0\n"
                             " add %0, %0, #32\n add %0, %0, %1\n subs %2, %2, #1\n bne 1b"
                             : "+r"(at), "+r"(value), "+r"(count) : : "cc");
        }
        const u32 cycles = (u32)(svcGetSystemTick() - start) / 256;
        best = cycles < best ? cycles : best;
    }
    return best;
}

void hostLogMemoryCosts(void) {
    extern u8 __start__[], __end__[];
    const u32 size = 0x110000;  // what lineCycles reaches, 256 pages and a little more
    const u32 at[4] = {(u32)__start__ + 0x10000, ((u32)__end__ - size) & ~0xFFFu,
                       __ctru_heap + 0x800000, __ctru_linear_heap + 0x800000};
    static const char* const kNames[4] = {"program", "variables", "heap", "linear"};
    for (int i = 0; i < 4; i++) {
        hostLog("memory: %s 0x%08lX is at 0x%08lX, a line costs %lu cycles, of another page %lu\n",
                kNames[i], at[i], realAddress(at[i]), lineCycles(at[i], 32, WAIT_EACH),
                lineCycles(at[i], 0x1020, WAIT_EACH));
    }
    const u32 together = lineCycles(at[2] + 0x200000, 32, FOUR_TOGETHER);
    const u32 ahead = lineCycles(at[2] + 0x300000, 32, ASK_AHEAD);
    u64 ticks[4] = {svcGetSystemTick()};
    for (int i = 0; i < 16; i++) {
        svcGetSystemTick();
    }
    ticks[1] = svcGetSystemTick();
    svcFlushProcessDataCache(CUR_PROCESS_HANDLE, at[3], 32);
    ticks[2] = svcGetSystemTick();
    GSPGPU_FlushDataCache((void*)at[3], 32);
    ticks[3] = svcGetSystemTick();
    hostLog("memory: a line of 4 read together %lu cycles, asked for 4 lines ahead %lu; the clock "
            "%lu, writing 1 line back %lu, through the GSP service %lu\n", together, ahead,
            (u32)(ticks[1] - ticks[0]) / 17, (u32)(ticks[2] - ticks[1]), (u32)(ticks[3] - ticks[2]));
}

// ##############################################################################################
// # Clock and language                                                                         #
// #                                                                                            #
// # The Wii's OS counts time from 2000-01-01 and gives the calendar with months from 0         #
// # (rvl/os_core.cpp converts it into OSCalendarTime). The language comes from the console's   #
// # settings.                                                                                  #
// ##############################################################################################
// osGetTime() counts milliseconds from 1900-01-01; the Wii counts from 2000-01-01.
#define MS_FROM_1900_TO_2000 3155673600000ULL
#define SECONDS_FROM_1970_TO_2000 946684800LL

long long hostGetMillisecondsSince2000(void) {
    return (long long)(osGetTime() - MS_FROM_1900_TO_2000);
}

void hostGetCalendarTime(long long msecSince2000, int* pYear, int* pMonth, int* pDay, int* pHour, int* pMinute,
                         int* pSecond, int* pWeekDay, int* pYearDay) {
    time_t seconds = (time_t)(msecSince2000 / 1000 + SECONDS_FROM_1970_TO_2000);
    struct tm date;
    gmtime_r(&seconds, &date);

    // Same conventions as the Wii's OSCalendarTime: full year, month from 0.
    *pYear = date.tm_year + 1900;
    *pMonth = date.tm_mon;
    *pDay = date.tm_mday;
    *pHour = date.tm_hour;
    *pMinute = date.tm_min;
    *pSecond = date.tm_sec;
    *pWeekDay = date.tm_wday;
    *pYearDay = date.tm_yday;
}

int hostGetSystemLanguage(void) {
    u8 language = CFG_LANGUAGE_EN;

    if (R_SUCCEEDED(cfguInit())) {
        CFGU_GetSystemLanguage(&language);
        cfguExit();
    }

    return language;
}

// ##############################################################################################
// # Sound setting                                                                              #
// #                                                                                            #
// # The console's System Settings > Sound (config block 0x70001): 0 mono, 1 stereo, 2         #
// # surround, as 3DS games follow it. Stereo when the block cannot be read.                    #
// ##############################################################################################
int hostGetSoundMode(void) {
    u8 mode = HOST_SOUND_STEREO;

    if (R_SUCCEEDED(cfguInit())) {
        if (R_FAILED(CFGU_GetConfigInfoBlk2(1, 0x70001, &mode)) || mode > HOST_SOUND_SURROUND) {
            mode = HOST_SOUND_STEREO;
        }
        cfguExit();
    }
    return mode;
}

// ##############################################################################################
// # Address checks                                                                             #
// #                                                                                            #
// # For code that follows a pointer it cannot trust (the texture lookups of                    #
// # rvl/jut_texture.cpp read game structures that may be stale): true when the range lies in   #
// # the program or the heap, so reading it cannot fault.                                       #
// ##############################################################################################
int hostIsValidRange(unsigned long address, unsigned long size) {
    // The program (from 0x00100000) and the heap that holds the game's memory.
    unsigned long heapEnd = __ctru_heap + __ctru_heap_size;
    return address >= 0x00100000 && address < heapEnd && size <= heapEnd - address;
}

void hostGetHeapRange(unsigned long* pStart, unsigned long* pEnd) {
    *pStart = __ctru_heap;
    *pEnd = __ctru_heap + __ctru_heap_size;
}

void* hostLinearAlloc(unsigned long size) {
    return linearAlloc(size);
}

void hostLinearFree(void* memory) {
    linearFree(memory);
}
