// ##############################################################################################
// # The 3DS program: start, log, quit                                                          #
// #                                                                                            #
// # main() checks the console, starts the screens, the log and the debug options, sets up the  #
// # emulated Wii OS (platform/3ds/rvl) and the game data, then hands over to the game          #
// # (smgMain), which never returns. This file also holds the log, fatal errors, the per-frame  #
// # main loop, the controls and quitting.                                                      #
// ##############################################################################################
#include "host.h"
#include "showcase.h"
#include "build_version.h"

#include <3ds.h>
#include <3ds/romfs.h>
#include <3ds/services/fs.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <arpa/inet.h>
#include <fcntl.h>
#include <malloc.h>
#include <netinet/in.h>
#include <poll.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <unistd.h>

// Entry point of the game, defined in src/Game/System/GameSystem.cpp. It never returns.
void smgMain(void);

static FILE* sLogFile;
const int gHostShowcase = SMG_SHOWCASE;
static bool sConsoleLog = !SMG_SHOWCASE;  // log lines also on the bottom screen
static bool sCstick;  // irrst (C-Stick, ZL/ZR) available
static bool sAccel;   // accelerometer turned on (shake the console to spin, rvl/kpad.cpp)

// ##############################################################################################
// # The log over the network                                                                   #
// #                                                                                            #
// # Only for a .3dsx started from the PC with 3dslink (development): the CIA never has a       #
// # 3dslink host and skips this.                                                               #
// ##############################################################################################
// Started from the PC with 3dslink: the log also goes to the PC (stderr over the network,
// shown by "3dslink -s"); the bottom screen keeps its own copy on stdout.
static bool sLinked;

static void connectToPc(void) {
    if (__3dslink_host.s_addr == 0) {
        return;
    }
    static const u32 kSocBufferSize = 0x40000;
    u32* buffer = (u32*)memalign(0x1000, kSocBufferSize);
    if (buffer == NULL || R_FAILED(socInit(buffer, kSocBufferSize))) {
        return;
    }
    // Like link3dsConnectToHost(false, true), but giving up after about 10 seconds: with no
    // receiver on the PC (or a firewall dropping the packets) that call waits for minutes, and
    // right after the launch the Wi-Fi may not be up yet, so failed attempts are retried.
    printf("Connecting to the PC for the log...\n");
    gfxFlushBuffers();
    struct sockaddr_in address;
    memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_port = htons(LINK3DS_COMM_PORT);
    address.sin_addr = __3dslink_host;
    for (int attempt = 0; attempt < 10 && !sLinked; attempt++) {
        int sock = socket(AF_INET, SOCK_STREAM, 0);
        if (sock < 0) {
            return;
        }
        int flags = fcntl(sock, F_GETFL, 0);
        fcntl(sock, F_SETFL, flags | O_NONBLOCK);
        u64 started = osGetTime();
        connect(sock, (struct sockaddr*)&address, sizeof(address));
        struct pollfd wait = {sock, POLLOUT, 0};
        // Connected when the socket becomes writable without an error flag (the 3DS sockets do
        // not report SO_ERROR).
        if (poll(&wait, 1, 1000) == 1 && (wait.revents & (POLLERR | POLLHUP)) == 0 && (wait.revents & POLLOUT) != 0) {
            fcntl(sock, F_SETFL, flags);
            dup2(sock, STDERR_FILENO);
            sLinked = true;
        } else {
            close(sock);
            u64 spent = osGetTime() - started;
            if (spent < 1000) {
                svcSleepThread((1000 - spent) * 1000000LL);
            }
        }
    }
    if (!sLinked) {
        printf("No PC log (the log is in sdmc:/smg/log.txt).\n");
    }
}

// ##############################################################################################
// # The log file                                                                               #
// #                                                                                            #
// # sdmc:/smg/log.txt, overwritten at every start. Lines collect in one of two buffers in      #
// # memory. Every quarter second a thread of its own swaps them and writes the filled one to   #
// # the card, so the log reaches the card even while the game hangs. The swap keeps the game   #
// # from waiting for the card: with a single buffer, every line logged during a write waited   #
// # for it, 0.5 to 1.2 seconds in total at each start (CIA 0.25.26 and 0.25.54). In            #
// # development builds the lines also show on the bottom screen.                               #
// ##############################################################################################
// Committing every line (O_SYNC) took the loading thread to the card a thousand times before
// the first frame, hence the buffers.
#define LOG_BUFFER_SIZE (32 * 1024)
#define LOG_FLUSH_MS 250
static char sLogBuffers[2][LOG_BUFFER_SIZE];
static LightLock sLogLock;       // the buffer being filled: the two lines below
static unsigned sLogFilling;     // which of the two it is
static unsigned long sLogLength; // its bytes in use
static LightLock sLogCardLock;   // held while the other one is written to the card
static void logFlushThread(void* arg);
static Thread sLogThread;
static volatile bool sLogThreadRunning = true;

static void openLogFile(void) {
    mkdir("sdmc:/smg", 0777);
    // O_SYNC: libctru's SD driver only commits a write to the card (FS_WRITE_FLUSH) for files
    // opened with it. Without it the log reached the card at fclose only, and a run that did not
    // quit cleanly (a hang, then the power button) left no log at all.
    int fd = open("sdmc:/smg/log.txt", O_WRONLY | O_CREAT | O_TRUNC | O_SYNC, 0666);
    sLogFile = fd >= 0 ? fdopen(fd, "w") : NULL;
    LightLock_Init(&sLogLock);
    LightLock_Init(&sLogCardLock);
    if (sLogFile != NULL) {
        // Above the game threads (0x30), so it runs even while one of them never yields.
        sLogThread = threadCreate(logFlushThread, NULL, 0x2000, 0x2E, 0, false);
    }
}

// Time the game's threads spent logging (lines buffered or written), for hostLogLoadProfile.
static unsigned long long sLogTicks;
static u64 sStartTime;  // osGetTime at main
static unsigned long sLogWrites;

// Writes the lines so far to the card. Takes sLogLock only to swap the buffers.
static void hostLogFlush(void) {
    LightLock_Lock(&sLogCardLock);
    LightLock_Lock(&sLogLock);
    const char* lines = sLogBuffers[sLogFilling];
    const unsigned long length = sLogLength;
    sLogFilling ^= 1;
    sLogLength = 0;
    LightLock_Unlock(&sLogLock);
    if (sLogFile != NULL && length != 0) {
        fwrite(lines, 1, length, sLogFile);
        fflush(sLogFile);
    }
    LightLock_Unlock(&sLogCardLock);
}

static void logFlushThread(void* arg) {
    (void)arg;
    while (sLogThreadRunning) {
        svcSleepThread(LOG_FLUSH_MS * 1000000LL);
        hostLogFlush();
    }
}

// At quit, before exit frees the heap the threads' stacks live on: a thread still running then
// faults (Luma crash dump after START+SELECT in CIA 0.11.15). Game threads are all blocked.
static void stopHostThreads(void) {
    hostInterruptShutdown();
    hostStreamShutdown();  // before ndsp stops (stream.c)
    hostNw4cShutdown();    // the NW4C loader thread (nw4c_io.c)
    hostAudioShutdown();
    hostGfxStopWorker();
    hostEarlyReadStop();
    if (sLogThread != NULL) {
        sLogThreadRunning = false;
        threadJoin(sLogThread, U64_MAX);
        threadFree(sLogThread);
        sLogThread = NULL;
    }
}

// A line with the time and the card reads so far, before the first line of each second: where a
// load's seconds go, the card or the processor.
static void logTime(void) {
    static u64 sLastTime;
    const u64 now = osGetTime();
    if (now - sLastTime < 1000 || sStartTime == 0) {
        return;
    }
    sLastTime = now;  // first: the line below comes back here
    unsigned long opens, reads;
    unsigned long long openTicks, readTicks, readBytes;
    hostFileStats(&opens, &openTicks, &reads, &readTicks, &readBytes);
    const unsigned long long msTicks = SYSCLOCK_ARM11 / 1000;
    hostLog("time: %lu ms; card: %lu opens %lu ms, %lu reads %lu KB %lu ms\n",
            (unsigned long)(now - sStartTime), opens, (unsigned long)(openTicks / msTicks),
            reads, (unsigned long)(readBytes / 1024), (unsigned long)(readTicks / msTicks));
}

// Formats a line straight into the buffer being filled. With sLogLock held. False, and nothing
// added, when it does not fit whole. cut: it is added anyway, cut at the buffer's end.
static bool appendLineLocked(const char* fmt, va_list args, bool cut) {
    const unsigned long room = LOG_BUFFER_SIZE - sLogLength;
    va_list copy;
    va_copy(copy, args);
    const int length = vsnprintf(sLogBuffers[sLogFilling] + sLogLength, room, fmt, copy);
    va_end(copy);
    if (length > 0 && (unsigned long)length >= room) {
        if (cut) {
            sLogLength += room - 1;
        }
        return cut;
    }
    sLogLength += length > 0 ? (unsigned long)length : 0;
    return true;
}

void hostVLog(const char* fmt, va_list args) {
    logTime();
    va_list copy;
    va_copy(copy, args);
    if (sConsoleLog) {
        vprintf(fmt, args);
        // The console is on the single-buffered bottom screen: flushing is enough. Swapping
        // would also flip the top screen, which belongs to the renderer.
        gfxFlushBuffers();
    }
    if (sLinked) {
        va_list net;
        va_copy(net, copy);
        vfprintf(stderr, fmt, net);
        va_end(net);
    }

    if (sLogFile != NULL) {
        unsigned long long start = svcGetSystemTick();
        LightLock_Lock(&sLogLock);
        if (!appendLineLocked(fmt, copy, false)) {
            // No room left: the card takes this buffer, and the line goes to the other one.
            LightLock_Unlock(&sLogLock);
            hostLogFlush();
            LightLock_Lock(&sLogLock);
            appendLineLocked(fmt, copy, true);
        }
        LightLock_Unlock(&sLogLock);
        sLogTicks += svcGetSystemTick() - start;
        sLogWrites++;
    }

    va_end(copy);
}

void hostLog(const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    hostVLog(fmt, args);
    va_end(args);
}

// ##############################################################################################
// # Mii data from the console                                                                  #
// #                                                                                            #
// # The game shows the player's Miis (rvl/rfl.cpp). The 3DS keeps them in Mii Maker's          #
// # database, CFL_DB.dat in the shared extdata, and their face parts in CFL_Res.dat inside a   #
// # system title; both are read from the console itself, never shipped with the port.          #
// ##############################################################################################
int hostMiiDatabase(void* pData, unsigned long capacity, unsigned long* pSize) {
    if (pSize != NULL) {
        *pSize = 0;
    }
    if (pData == NULL || pSize == NULL) {
        return 0;
    }
    // The shared extdata of Miis and Play Coins, on the NAND.
    static const u32 kPath[3] = {MEDIATYPE_NAND, 0xF000000B, 0};
    FS_Archive archive;
    Result rc = FSUSER_OpenArchive(&archive, ARCHIVE_SHARED_EXTDATA, (FS_Path){PATH_BINARY, sizeof(kPath), kPath});
    if (R_FAILED(rc)) {
        hostLog("mii: shared extdata not opened (%08lx)\n", (unsigned long)rc);
        return 0;
    }
    Handle file;
    rc = FSUSER_OpenFile(&file, archive, fsMakePath(PATH_ASCII, "/CFL_DB.dat"), FS_OPEN_READ, 0);
    if (R_FAILED(rc)) {
        hostLog("mii: CFL_DB.dat not opened (%08lx)\n", (unsigned long)rc);
        FSUSER_CloseArchive(archive);
        return 0;
    }
    u32 read = 0;
    rc = FSFILE_Read(file, &read, 0, pData, (u32)capacity);
    FSFILE_Close(file);
    FSUSER_CloseArchive(archive);
    if (R_FAILED(rc)) {
        hostLog("mii: CFL_DB.dat not read (%08lx)\n", (unsigned long)rc);
        return 0;
    }
    *pSize = read;
    return 1;
}

int hostCflResource(const void** data, unsigned long* size) {
    static void* resource;
    static unsigned long resourceSize;
    static int attempted;
    static const u64 titleId = 0x0004009B00010202ULL;
    static const char* archiveName = "$CFLRES";
    if (data == NULL || size == NULL) {
        return 0;
    }
    if (attempted) {
        *data = resource;
        *size = resourceSize;
        return resource != NULL;
    }
    attempted = 1;
    // ##############################################################################################
    // # The Mii face parts, read once at the start                                                 #
    // #                                                                                            #
    // # main() reads them before the game starts. Read when a Mii was first drawn, after hours of  #
    // # play, the read failed and the Mii icons and heads stayed invisible for the whole session   #
    // # (owner, CIA 0.21.10; 3.8 MB free, likely not in one 1 MB block). The cause of a failure is #
    // # logged.                                                                                    #
    // ##############################################################################################
    const char* failure = NULL;
    long fileSize = 0;
    Result rc = romfsMountFromTitle(titleId, MEDIATYPE_NAND, archiveName);
    if (R_SUCCEEDED(rc)) {
        FILE* file = fopen("$CFLRES:/CFL_Res.dat", "rb");
        if (file == NULL || fseek(file, 0, SEEK_END) != 0) {
            failure = "file not opened";
        } else {
            fileSize = ftell(file);
            rewind(file);
            if (fileSize <= 0 || fileSize > 8 * 1024 * 1024) {
                failure = "bad size";
            } else {
                resource = malloc((size_t)fileSize);
                if (resource == NULL) {
                    failure = "no memory";
                } else if (fread(resource, 1, (size_t)fileSize, file) != (size_t)fileSize) {
                    failure = "read failed";
                    free(resource);
                    resource = NULL;
                } else {
                    resourceSize = (unsigned long)fileSize;
                    hostLog("mii: loaded system CFL resource (%lu bytes)\n", resourceSize);
                }
            }
        }
        if (file != NULL) {
            fclose(file);
        }
        romfsUnmount(archiveName);
    } else {
        failure = "system archive not mounted";
    }
    if (resource == NULL) {
        hostLog("mii: system CFL_Res.dat unavailable: %s (mount 0x%08lX, size %ld, %lu KB free)\n", failure != NULL ? failure : "?",
                (unsigned long)rc, fileSize, (unsigned long)(hostGetFreeMemory() / 1024));
    }
    *data = resource;
    *size = resourceSize;
    return resource != NULL;
}

// ##############################################################################################
// # Fatal errors, the main loop and quitting                                                   #
// #                                                                                            #
// # hostFatal shows its message on the bottom screen even in a showcase build, and waits for   #
// # START. hostMainLoop runs once per game frame: it reads the controls and ends the game when #
// # START and SELECT are held together; hostQuit then runs the Wii shutdown callbacks and      #
// # stops the host threads before exit frees the heap their stacks are on.                     #
// ##############################################################################################
void hostFatal(const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    if (!sConsoleLog) {
        consoleClear();
        sConsoleLog = true;
    }
    hostLog("\nFATAL: ");
    hostVLog(fmt, args);
    hostLog("\nPress START to exit.\n");
    va_end(args);

    while (aptMainLoop()) {
        hidScanInput();
        if (hidKeysDown() & KEY_START) {
            break;
        }
        // The message out of the CPU cache, as in refuseOriginal3DS.
        gfxFlushBuffers();
        gspWaitForVBlank();
    }

    stopHostThreads();
    hostLogFlush();
    if (sLogFile != NULL) {
        fclose(sLogFile);
    }
    gfxExit();
    exit(1);
}

void hostStubHit(const char* name) {
    hostLog("stub: %s\n", name);
}

// Old 3DS in its 96 MB layout only: HOME Menu crashes in that layout, when the game leaves for it
// with the HOME button (CIA 0.27.0) as after every quit (CIA 0.25.22).
static bool homeMenuCrashes(void) {
    return OS_KernelConfig->app_memtype == 2 && !envIsHomebrew();
}

int hostMainLoop(void) {
    // There HOME quits the game as START+SELECT does, and so does the power button, which also goes
    // to HOME Menu. aptMainLoop would go there itself, so the question comes first.
    if (homeMenuCrashes() && (aptCheckHomePressRejected() || aptShouldJumpToHome())) {
        return 0;
    }
    if (!aptMainLoop()) {
        return 0;
    }

    hidScanInput();
    if (sCstick) {
        irrstScanInput();
    }
    if ((hidKeysHeld() & (KEY_START | KEY_SELECT)) == (KEY_START | KEY_SELECT)) {
        return 0;
    }

    return 1;
}

// Where HOME Menu crashes, NS restarts the console in the normal layout (0) instead, the launcher's
// restart with no title of its own, so HOME Menu comes up as after power-on.
static void restartOld3DSInNormalLayout(void) {
    if (!homeMenuCrashes()) {
        return;
    }
    Handle nsHandle = 0;
    Result result = srvGetServiceHandle(&nsHandle, "ns:s");
    if (R_FAILED(result)) {
        return;
    }
    u32* command = getThreadCommandBuffer();
    command[0] = IPC_MakeHeader(0x10, 6, 0); // NSS RebootSystem, as NS_RebootToTitle
    command[1] = 0;                          // no title to start: HOME Menu comes up
    command[2] = 0;
    command[3] = 0;
    command[4] = 0;
    command[5] = 0;
    command[6] = 0; // the normal layout
    result = svcSendSyncRequest(nsHandle);
    if (R_SUCCEEDED(result)) {
        result = (Result)command[1];
    }
    if (R_SUCCEEDED(result)) {
        for (;;) {
            svcSleepThread(1000000000LL);
        }
    }
    svcCloseHandle(nsHandle);
}

void hostQuit(void) {
    hostLog("Quit requested.\n");
    rvlShutdown();
    hostLog("Quitting.\n");
    stopHostThreads();
    if (sAccel) {
        HIDUSER_DisableAccelerometer();
    }
    hostLogFlush();
    if (sLogFile != NULL) {
        fclose(sLogFile);
    }
    restartOld3DSInNormalLayout();
    gfxExit();
    exit(0);
}

unsigned long long hostGetTick(void) {
    return svcGetSystemTick();
}

unsigned long long hostGetTickFrequency(void) {
    return SYSCLOCK_ARM11;
}

// ##############################################################################################
// # The main thread's stack                                                                    #
// #                                                                                            #
// # Its size, and how much of it the game has used: the free part is painted with a pattern at #
// # the start, and the lowest word no longer holding it is the deepest point reached (logged   #
// # with the memory line of gfx.c).                                                            #
// ##############################################################################################
// The game runs on the main thread. libctru gives it a stack of __stacksize__ bytes at the start of
// the heap (system/stack_adjust.s), not the rsf's StackSize; its default of 32 KB overflowed after
// falling off the Observatory (Luma dump in CIA 0.19.13: sp 0x08000000, write at 0x07FFFFD8).
u32 __stacksize__ = 256 * 1024;

// Stack use measured by painting the free part at start and finding the lowest overwritten word.
extern char* fake_heap_start;  // the stack's top, set by libctru before main
#define STACK_PAINT 0x5AC3A55Au
static u32* sStackBottom;

static __attribute__((noinline)) void paintMainStack(void) {
    u32* top = (u32*)fake_heap_start;
    sStackBottom = top - __stacksize__ / 4;
    u32* below = (u32*)__builtin_frame_address(0) - 256;  // leave this frame and the callers alone
    for (u32* word = sStackBottom; word < below; word++) {
        *word = STACK_PAINT;
    }
}

unsigned long hostMainStackUsed(void) {
    u32* word = sStackBottom;
    if (word == NULL) {
        return 0;
    }
    u32* top = word + __stacksize__ / 4;
    while (word < top && *word == STACK_PAINT) {
        word++;
    }
    return (unsigned long)((char*)top - (char*)word);
}

// ##############################################################################################
// # The right package for the console                                                          #
// #                                                                                            #
// # An original 3DS runs the game only in its 96 MB mode, which the New 3DS's CIA does not     #
// # ask for (DETAILS.md, section 11, the builder makes both). A CIA installer cannot refuse a  #
// # console model, so the check happens here, before anything else: the bottom screen explains #
// # why and the app closes on START. The low-memory mode (hostLowMemory) is separate: it is    #
// # the memory layout the app was started with, while this checks the console itself, so the   #
// # Old 3DS's CIA still runs on a New model. On an original 3DS that CIA gets the              #
// # 96 MB mode its rsf asks for and is let through. HOME Menu crashes in that mode, so a       #
// # second title with the same program in the 64 MB mode (the launcher) restarts into it.      #
// ##############################################################################################
static void refuseOriginal3DS(void) {
    bool isNew = false;
    // A failed query is treated as a New model: refusing a console by mistake is worse.
    if (R_FAILED(APT_CheckNew3DS(&isNew)) || isNew) {
        return;
    }
    if (osGetMemRegionSize(MEMREGION_APPLICATION) >= 96 * 1024 * 1024) {
        return;
    }
    // A 96 MB CIA started from HOME Menu crashed HOME Menu on a real Old 3DS (CIA 0.25.1), so
    // did a 64 MB one restarting into itself in 96 MB (0.25.16). The launcher's title asks for
    // 64 MB and the game's for 96 MB, which the system checks after the restart.
    u64 titleId = 0;
    if (!envIsHomebrew() && R_SUCCEEDED(APT_GetProgramID(&titleId)) &&
        titleId == 0x000400000F3D5C00ULL) {
        Result result = nsInit();
        // 2 is the Old 3DS's 96 MB layout. On success the console restarts here.
        if (R_SUCCEEDED(result)) {
            result = NS_RebootToTitle(MEDIATYPE_SD, 0x000400000F3D5B00ULL, 2);
            if (R_SUCCEEDED(result)) {
                for (;;) {
                    svcSleepThread(1000000000LL);
                }
            }
            nsExit();
        }
    }
    gfxInitDefault();
    consoleInit(GFX_BOTTOM, NULL);
    printf("\x1b[10;1HThis is not the Old 3DS version, or");
    printf("\x1b[11;1Hone of its 2 CIA files is missing.");
    printf("\x1b[13;1HRun the builder, choose Old 3DS and");
    printf("\x1b[14;1Hinstall both CIA files it makes.");
    printf("\x1b[17;1HPress START to exit.");
    while (aptMainLoop()) {
        // The text is written through the CPU cache: without the flush the screen showed it with
        // pixels missing, garbled (an Old 3DS owner's photo, Discord, 7 Nov 2026).
        gfxFlushBuffers();
        gfxSwapBuffers();
        gspWaitForVBlank();
        hidScanInput();
        if (hidKeysDown() & KEY_START) {
            break;
        }
    }
    gfxExit();
    exit(0);
}

// ##############################################################################################
// # main                                                                                       #
// #                                                                                            #
// # The order matters: the console check before the screens are set up, the CPU speed before   #
// # the work starts, the screens before the log (which writes to the bottom screen), the       #
// # renderer before the game world, and the game data (rvl/port_data.cpp) after the emulated   #
// # Wii OS and before the game.                                                                #
// ##############################################################################################
int main(void) {
    refuseOriginal3DS();
    if (homeMenuCrashes()) {
        aptSetHomeAllowed(false);  // hostMainLoop quits instead
    }
    paintMainStack();
    sStartTime = osGetTime();
    // Run the CPU at 804 MHz and enable the extra cache on New 3DS models, through ptm:sysm: without
    // that service in the rsf this does nothing, silently (CIAs up to 0.16.9). Not in 96 MB, which is
    // the Old 3DS's mode: a New model running the Old 3DS test build must have its speed too.
    if (!hostLowMemory()) {
        osSetSpeedupEnable(true);
    }

    gfxInitDefault();
    consoleInit(GFX_BOTTOM, NULL);

    // ##############################################################################################
    // # Bottom screen text of the showcase and public beta builds                                  #
    // #                                                                                            #
    // # These builds show a fixed text instead of the log (showcase.h); the log still goes to      #
    // # sdmc:/smg/log.txt, which the next start overwrites: hence the beta's request to send it,   #
    // # with any crash dump, first. The console is 40 x 30 characters; "\x1b[row;columnH" places a #
    // # line, 1-based, and each line is centred by its column.                                     #
    // ##############################################################################################
    if (SMG_PUBLIC_BETA) {
        printf("\x1b[12;7HGalaxyCTR - Second Open Beta");     // 28 characters
        printf("\x1b[15;9HREPORT CRASH FILE + LOGS");         // 24 characters
        printf("\x1b[16;12HBEFORE RE-PLAYING!");              // 18 characters
        if (hostLowMemory()) {  // the Old 3DS's build, the only one that runs in 96 MB
            printf("\x1b[19;7HOLD 3DS: Experimental Build!");  // 28 characters
        }
        gfxFlushBuffers();
    } else if (SMG_SHOWCASE) {
        printf("\x1b[13;3HSuper Mario Galaxy - 3DS Native Port");
        printf("\x1b[15;2HTHIS IS UNFINISHED, WORK IN PROGRESS.");
        gfxFlushBuffers();
    }
    openLogFile();
    connectToPc();
    hostGfxInit();
    sCstick = R_SUCCEEDED(irrstInit());
    sAccel = R_SUCCEEDED(HIDUSER_EnableAccelerometer());
    // The game's saving window while the port loads, until the first scene (loading.c).
    hostLoadingStart();

    hostLog("Super Mario Galaxy - 3DS port\n");
    hostLog("CIA version: %s\n", SMG_CIA_VERSION);
    hostLog("Hold START+SELECT to quit%s.\n\n", homeMenuCrashes() ? ", or press HOME" : "");
    hostLogMemoryCosts();
    if (!hostLowMemory()) {
        // Asked here as well, with its results: osSetSpeedupEnable alone left a CIA slow (0.16.10).
        Result init = ptmSysmInit();
        Result config = R_SUCCEEDED(init) ? PTMSYSM_ConfigureNew3DSCPU(3) : 0;
        if (R_SUCCEEDED(init)) {
            ptmSysmExit();
        }
        hostLog("New 3DS speedup: service 0x%08lX, configure 0x%08lX\n", (unsigned long)init, (unsigned long)config);
    }
    hostDebugInit();
    hostGfxStartWorker();

    rvlInit();
    rvlLoadPortData();  // game data from main.dol, converted on the PC (platform/3ds/rvl/port_data.cpp)
    // The Mii face parts (hostCflResource), read now: 1 MB in one block, which after hours of
    // play the heap may no longer have (see hostCflResource).
    {
        const void* cfl;
        unsigned long cflSize;
        hostCflResource(&cfl, &cflSize);
    }
    smgMain();

    hostFatal("smgMain returned");
}

// ##############################################################################################
// # Controls                                                                                   #
// #                                                                                            #
// # The 3DS's buttons, circle pad, C-Stick (New 3DS, through irrst) and touch screen, once per #
// # frame for rvl/kpad.cpp; debug.txt press= adds simulated buttons.                           #
// ##############################################################################################
void hostInputGet(HostInput* pInput) {
    circlePosition circle;
    touchPosition touch;
    hidCircleRead(&circle);
    hidTouchRead(&touch);

    pInput->held = hidKeysHeld() | hostDebugPressedKeys();
    pInput->stickX = circle.dx;
    pInput->stickY = circle.dy;
    pInput->cstickX = pInput->cstickY = 0;
    if (sCstick) {
        circlePosition cstick;
        irrstCstickRead(&cstick);
        pInput->cstickX = cstick.dx;
        pInput->cstickY = cstick.dy;
    }
    pInput->touching = (pInput->held & KEY_TOUCH) != 0;
    pInput->touchX = touch.px;
    pInput->touchY = touch.py;
    pInput->hasAccel = sAccel;
    pInput->accelX = pInput->accelY = pInput->accelZ = 0;
    if (sAccel) {
        accelVector accel;
        hidAccelRead(&accel);
        pInput->accelX = accel.x;
        pInput->accelY = accel.y;
        pInput->accelZ = accel.z;
    }
}

// ##############################################################################################
// # Loading profile                                                                            #
// #                                                                                            #
// # Logged at the first scene frame (debug.c): where the seconds since the start went.         #
// ##############################################################################################
// Where the time before the first scene frame went: game file opens and reads, and log writes.
void hostLogLoadProfile(void) {
    unsigned long opens, reads;
    unsigned long long openTicks, readTicks, readBytes;
    hostFileStats(&opens, &openTicks, &reads, &readTicks, &readBytes);
    const unsigned long long msTicks = SYSCLOCK_ARM11 / 1000;
    const unsigned long long logTicks = sLogTicks;
    hostLog("load profile: %lu ms since start; files: %lu opens %lu ms, %lu reads %lu KB %lu ms; log: %lu lines %lu ms\n",
            (unsigned long)(osGetTime() - sStartTime), opens, (unsigned long)(openTicks / msTicks), reads,
            (unsigned long)(readBytes / 1024), (unsigned long)(readTicks / msTicks), sLogWrites, (unsigned long)(logTicks / msTicks));
}
