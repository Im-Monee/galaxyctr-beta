// Files and waves of the NW4C engine (nw4c/nw4c.h): loaded from Galaxy.bcsar when a sound needs
// them, kept in two caches.
//
// A sound is ready when its sequence, its banks and the waves its notes can play are in
// memory: the waves its sequence names (nw4c_waves.c, worked out once, the first time). The
// waves a sequence picks at run time (most sound effects: Mario's voices take the program
// from a game port) are not known before: a note asks for its wave (nw4cHostWantWave), the
// loader reads it ahead of everything else and the note starts a few milliseconds late
// (nw4c_seq.c). Before, every wave of the banks had to be in memory: one bank of 4.8 MB
// does not fit the cache, so Mario's hip drop emptied it, and his voices (1.3 MB) and
// footsteps pushed each other out, thousands of reloads in a level.
// The game asks (hostNw4cPrepare, from snd/JAUSeqCollection.cpp) every frame until it
// is: the first time, the sound goes to a queue, and a thread of its own reads what is missing
// from the SD card. JAudio does the same with its own data ("retry next frame"), so a sound
// heard for the first time starts a frame or two late, like on the Wii.
//
// The caches:
//   sequences and banks  the heap, up to FILE_CACHE_BYTES (most are a few hundred bytes)
//   waves                linear memory, where the DSP reads them, up to a budget set at start
//                        from the free linear memory (the textures share it)
// When a cache is full, the entry used longest ago goes first, but never one a playing sound
// holds (nw4cHostHold) or one used in the last KEEP_MS (a sound just prepared, not started).

#include "host.h"
#include "nw4c/nw4c.h"

#include <3ds.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FILE_CACHE_BYTES (384 * 1024)
#define WAVE_CACHE_MIN (1024 * 1024)
#define WAVE_CACHE_MAX (3 * 1024 * 1024)
#define WAVE_CACHE_LOW_MAX (2560 * 1024)  // with 96 MB: the pictures' textures need the rest more
#define KEEP_MS 2000
#define RETRY_MS 5000
#define QUEUE_SIZE 64
#define SOUND_WAVES_MAX 1024
#define WAVE_QUEUE_SIZE 64

typedef struct {
    u8* data;
    u32 size;
    u32 used;  // now() of the last use
    u16 holds;
} Entry;

enum { STATE_IDLE, STATE_QUEUED, STATE_FAILED };

static const Nw4cArchive* sArchive;
static Entry* sFiles;
static Entry* sWaves;
static u8* sState;
static u32* sRetryAt;
static u32 sFileBytes, sWaveBytes, sWaveBudget;
static unsigned long sLoads, sEvictions;
static LightLock sLock;
static LightEvent sWake;
static Thread sThread;
static volatile bool sQuit;
static FILE* sFile;
static s16 sQueue[QUEUE_SIZE];
static int sQueueHead, sQueueTail;
static u16 sWaveQueue[WAVE_QUEUE_SIZE];
static int sWaveQueueHead, sWaveQueueTail;
static u8* sWaveQueued;
// Per sound, once worked out: the waves its sequence names, count first. NULL: not yet.
static u16** sSoundWaves;
static u16 sNoWaves[1];
static unsigned long sWaveRequests, sSoundsWalked, sSoundsPartial, sSoundsUnfollowed;
static int sReady;

// Milliseconds, wrapping every 49 days: only differences are used.
static u32 now(void) {
    return (u32)osGetTime();
}

// ##############################################################################################
// # The files and waves of a sound                                                             #
// ##############################################################################################
// Calls fn for the sequence, the banks and the waves the sequence names (once known). Under
// the lock.
typedef void (*EntryFn)(Entry* e, void* arg);

static void forEachEntry(int sound, EntryFn fn, void* arg) {
    const Nw4cSound* s = &sArchive->sounds[sound];
    if (s->file < sArchive->fileCount) {
        fn(&sFiles[s->file], arg);
    }
    for (int b = 0; b < NW4C_SOUND_BANKS; b++) {
        if (s->bank[b] != NW4C_NONE && s->bank[b] < sArchive->bankCount) {
            fn(&sFiles[sArchive->bankFile[s->bank[b]]], arg);
        }
    }
    const u16* waves = sSoundWaves[sound];
    if (waves != NULL) {
        for (int i = 1; i <= waves[0]; i++) {
            fn(&sWaves[waves[i]], arg);
        }
    }
}

static void checkResident(Entry* e, void* arg) {
    if (e->data == NULL) {
        *(int*)arg = 0;
    }
}

static void touch(Entry* e, void* arg) {
    e->used = *(u32*)arg;
}

// Counted also for a file not in memory yet: it may arrive before the sound lets go of it, and
// a release without its hold would take another sound's.
static void hold(Entry* e, void* arg) {
    if (*(int*)arg) {
        e->holds++;
    } else if (e->holds > 0) {
        e->holds--;
    }
}

static int resident(int sound) {
    if (sSoundWaves[sound] == NULL) {
        return 0;
    }
    int all = 1;
    forEachEntry(sound, checkResident, &all);
    return all;
}

// ##############################################################################################
// # Loading                                                                                    #
// #                                                                                            #
// # Only the loader thread allocates and frees; the lock guards the tables against the game    #
// # (prepare) and the audio thread (players: holds and lookups).                               #
// ##############################################################################################
// Frees the unheld entry of a table used longest ago (not in the last KEEP_MS). 0: none left.
static int evictOne(Entry* table, int count, u32* bytes, int linear) {
    u32 time = now();
    LightLock_Lock(&sLock);
    int best = -1;
    for (int i = 0; i < count; i++) {
        Entry* e = &table[i];
        if (e->data != NULL && e->holds == 0 && time - e->used > KEEP_MS && (best < 0 || time - e->used > time - table[best].used)) {
            best = i;
        }
    }
    u8* data = NULL;
    if (best >= 0) {
        data = table[best].data;
        *bytes -= table[best].size;
        table[best].data = NULL;
        table[best].size = 0;
        sEvictions++;
    }
    LightLock_Unlock(&sLock);
    if (data != NULL) {
        if (linear) {
            linearFree(data);
        } else {
            free(data);
        }
    }
    return best >= 0;
}

static int loadEntry(Entry* table, int count, int index, const Nw4cSpan* span, u32* bytes, u32 budget, int linear) {
    if (table[index].data != NULL) {
        return 1;
    }
    if (span->size == 0) {
        return 0;
    }
    while (*bytes + span->size > budget && evictOne(table, count, bytes, linear)) {
    }
    u8* data;
    while ((data = linear ? linearAlloc(span->size) : malloc(span->size)) == NULL) {
        if (!evictOne(table, count, bytes, linear)) {
            return 0;
        }
    }
    if (fseek(sFile, (long)span->offset, SEEK_SET) != 0 || fread(data, 1, span->size, sFile) != span->size) {
        if (linear) {
            linearFree(data);
        } else {
            free(data);
        }
        return 0;
    }
    if (linear) {
        DSP_FlushDataCache(data, span->size);
    }
    LightLock_Lock(&sLock);
    table[index].data = data;
    table[index].size = span->size;
    table[index].used = now();
    *bytes += span->size;
    sLoads++;
    LightLock_Unlock(&sLock);
    return 1;
}

static int loadFile(u16 file) {
    return file < sArchive->fileCount && loadEntry(sFiles, sArchive->fileCount, file, &sArchive->files[file], &sFileBytes, FILE_CACHE_BYTES, 0);
}

static int loadWave(u16 wave) {
    return wave < sArchive->waveCount && loadEntry(sWaves, sArchive->waveCount, wave, &sArchive->waves[wave], &sWaveBytes, sWaveBudget, 1);
}

// The waves notes asked for, ahead of the sounds being prepared.
static void loadWantedWaves(void) {
    for (;;) {
        LightLock_Lock(&sLock);
        if (sWaveQueueHead == sWaveQueueTail) {
            LightLock_Unlock(&sLock);
            return;
        }
        u16 wave = sWaveQueue[sWaveQueueHead];
        sWaveQueueHead = (sWaveQueueHead + 1) % WAVE_QUEUE_SIZE;
        LightLock_Unlock(&sLock);
        loadWave(wave);
        LightLock_Lock(&sLock);
        sWaveQueued[wave] = 0;
        LightLock_Unlock(&sLock);
    }
}

// Works out the waves a sound's sequence names (its files are in memory). Only this thread
// frees files, so they stay while it reads them.
static void walkSound(int sound) {
    const Nw4cSound* s = &sArchive->sounds[sound];
    static u16 waves[SOUND_WAVES_MAX];
    const u8* bank[NW4C_SOUND_BANKS];
    u32 bankSize[NW4C_SOUND_BANKS];
    for (int b = 0; b < NW4C_SOUND_BANKS; b++) {
        const Entry* e = s->bank[b] != NW4C_NONE ? &sFiles[sArchive->bankFile[s->bank[b]]] : NULL;
        bank[b] = e != NULL ? e->data : NULL;
        bankSize[b] = e != NULL ? e->size : 0;
    }
    const Entry* seq = &sFiles[s->file];
    int complete;
    int n = nw4cSoundWaves(seq->data, seq->size, s->startOffset, bank, bankSize, waves, SOUND_WAVES_MAX, &complete);
    u16* list = n > 0 ? malloc(((size_t)n + 1) * sizeof(u16)) : NULL;
    if (list != NULL) {
        list[0] = (u16)n;
        memcpy(list + 1, waves, (size_t)n * sizeof(u16));
    } else {
        list = sNoWaves;  // the notes ask for every wave as they play
    }
    LightLock_Lock(&sLock);
    sSoundWaves[sound] = list;
    sSoundsWalked++;
    sSoundsPartial += n >= 0 && !complete;
    sSoundsUnfollowed += n < 0;
    LightLock_Unlock(&sLock);
}

static int loadSound(int sound) {
    const Nw4cSound* s = &sArchive->sounds[sound];
    if (!loadFile(s->file)) {
        return 0;
    }
    for (int b = 0; b < NW4C_SOUND_BANKS; b++) {
        if (s->bank[b] == NW4C_NONE) {
            continue;
        }
        if (s->bank[b] >= sArchive->bankCount || !loadFile(sArchive->bankFile[s->bank[b]])) {
            return 0;
        }
    }
    if (sSoundWaves[sound] == NULL) {
        walkSound(sound);
    }
    const u16* waves = sSoundWaves[sound];
    for (int i = 1; i <= waves[0]; i++) {
        loadWantedWaves();
        if (!loadWave(waves[i])) {
            return 0;
        }
    }
    return 1;
}

static void loaderThread(void* arg) {
    (void)arg;
    while (!sQuit) {
        LightEvent_Wait(&sWake);
        for (;;) {
            loadWantedWaves();
            LightLock_Lock(&sLock);
            if (sQueueHead == sQueueTail) {
                LightLock_Unlock(&sLock);
                break;
            }
            int sound = sQueue[sQueueHead];
            sQueueHead = (sQueueHead + 1) % QUEUE_SIZE;
            LightLock_Unlock(&sLock);

            int ok = loadSound(sound);
            LightLock_Lock(&sLock);
            sState[sound] = ok ? STATE_IDLE : STATE_FAILED;
            sRetryAt[sound] = now() + RETRY_MS;
            LightLock_Unlock(&sLock);
            if (!ok) {
                hostLog("nw4c: sound %d could not be loaded (files %lu KB, waves %lu of %lu KB)\n", sound, (unsigned long)sFileBytes / 1024,
                        (unsigned long)sWaveBytes / 1024, (unsigned long)sWaveBudget / 1024);
            }
        }
    }
}

// ##############################################################################################
// # Starting                                                                                   #
// ##############################################################################################
int hostNw4cInit(void) {
    if (sReady) {
        return 1;
    }
    static int sTried;
    if (sTried) {
        return 0;
    }
    sTried = 1;
    sArchive = hostNw4cArchive();
    if (sArchive == NULL) {
        return 0;
    }
    char path[160];
    hostBcsarPath(path, sizeof(path));
    sFile = hostFileOpenUnbuffered(path);
    sFiles = calloc((size_t)sArchive->fileCount + 1, sizeof(Entry));
    sWaves = calloc((size_t)sArchive->waveCount + 1, sizeof(Entry));
    sState = calloc((size_t)sArchive->soundCount + 1, 1);
    sRetryAt = calloc((size_t)sArchive->soundCount + 1, sizeof(u32));
    sSoundWaves = calloc((size_t)sArchive->soundCount + 1, sizeof(u16*));
    sWaveQueued = calloc((size_t)sArchive->waveCount + 1, 1);
    if (sFile == NULL || sFiles == NULL || sWaves == NULL || sState == NULL || sRetryAt == NULL || sSoundWaves == NULL ||
        sWaveQueued == NULL) {
        hostLog("nw4c: no memory for the caches, no NW4C sound effects\n");
        return 0;
    }
    LightLock_Init(&sLock);
    LightEvent_Init(&sWake, RESET_ONESHOT);
    u32 linearBytes = (u32)linearSpaceFree();
    const u32 most = hostLowMemory() ? WAVE_CACHE_LOW_MAX : WAVE_CACHE_MAX;
    sWaveBudget = linearBytes / 2;
    sWaveBudget = sWaveBudget < WAVE_CACHE_MIN ? WAVE_CACHE_MIN : sWaveBudget > most ? most : sWaveBudget;
    sThread = threadCreate(loaderThread, NULL, 0x4000, 0x2E, 0, false);
    if (sThread == NULL) {
        hostLog("nw4c: the loader thread did not start, no NW4C sound effects\n");
        return 0;
    }
    nw4cInit(sArchive);
    sReady = 1;
    hostLog("nw4c: engine ready, %d voices, waves up to %lu KB of linear memory (%lu KB free)\n", nw4cHostVoiceCount(),
            (unsigned long)sWaveBudget / 1024, (unsigned long)linearBytes / 1024);
    return 1;
}

void hostNw4cShutdown(void) {
    if (!sReady) {
        return;
    }
    sQuit = true;
    LightEvent_Signal(&sWake);
    threadJoin(sThread, U64_MAX);
    threadFree(sThread);
    fclose(sFile);
    sReady = 0;
}

int hostNw4cPrepare(int sound) {
    if (!sReady || sound < 0 || sound >= sArchive->soundCount || sArchive->sounds[sound].type != NW4C_SOUND_SEQ) {
        return 0;
    }
    u32 time = now();
    int result = 1, signal = 0;
    LightLock_Lock(&sLock);
    if (resident(sound)) {
        forEachEntry(sound, touch, &time);
        result = 2;
    } else if (sState[sound] == STATE_FAILED && (s32)(time - sRetryAt[sound]) < 0) {
        result = 0;
    } else if (sState[sound] != STATE_QUEUED && (sQueueTail + 1) % QUEUE_SIZE != sQueueHead) {
        sQueue[sQueueTail] = (s16)sound;
        sQueueTail = (sQueueTail + 1) % QUEUE_SIZE;
        sState[sound] = STATE_QUEUED;
        signal = 1;
    }
    LightLock_Unlock(&sLock);
    if (signal) {
        LightEvent_Signal(&sWake);
    }
    return result;
}

// ##############################################################################################
// # The engine lock (nw4c/nw4c.h)                                                              #
// #                                                                                            #
// # nw4cTick runs on the sound mixer's core (rvl/dsp.cpp), the game's tracks call the engine   #
// # from the game's core. Taken before sLock, never the other way round: nothing here calls     #
// # the engine while it holds sLock. Ready before main, so a call can never find it unset.     #
// ##############################################################################################
static LightLock sEngineLock;

__attribute__((constructor)) static void initEngineLock(void) {
    LightLock_Init(&sEngineLock);
}

void nw4cHostLock(void) {
    LightLock_Lock(&sEngineLock);
}

void nw4cHostUnlock(void) {
    LightLock_Unlock(&sEngineLock);
}

void hostNw4cLogStats(void) {
    if (sReady) {
        hostLog("nw4c: %lu loads, %lu evictions, files %lu KB, waves %lu of %lu KB\n", sLoads, sEvictions, (unsigned long)sFileBytes / 1024,
                (unsigned long)sWaveBytes / 1024, (unsigned long)sWaveBudget / 1024);
        unsigned long waited, late;
        nw4cPendingStats(&waited, &late);
        hostLog("nw4c: %lu sounds read (%lu with waves known only as they play, %lu not followed), %lu waves asked for by "
                "notes, %lu notes waited for their wave, %lu too late\n",
                sSoundsWalked, sSoundsPartial, sSoundsUnfollowed, sWaveRequests, waited, late);
        unsigned long stolen[2], refused[2], full[5];
        nw4cVoiceStats(stolen, refused, full);
        hostLog("nw4c: voices taken from music %lu, from effects %lu, notes with no voice: music %lu, effects %lu\n", stolen[1],
                stolen[0], refused[1], refused[0]);
        hostLog("nw4c: all %d voices busy %lu times, the last time silent %lu, held %lu, released %lu, music %lu\n",
                nw4cHostVoiceCount(), full[4], full[0], full[1], full[2], full[3]);
    }
}

// ##############################################################################################
// # What the engine asks for (nw4c/nw4c.h)                                                     #
// ##############################################################################################
const uint8_t* nw4cHostFile(uint16_t file, uint32_t* size) {
    if (!sReady || file >= sArchive->fileCount) {
        return NULL;
    }
    LightLock_Lock(&sLock);
    Entry* e = &sFiles[file];
    const u8* data = e->data;
    *size = e->size;
    e->used = now();
    LightLock_Unlock(&sLock);
    return data;
}

const uint8_t* nw4cHostWave(uint16_t wave, uint32_t* size) {
    if (!sReady || wave >= sArchive->waveCount) {
        return NULL;
    }
    LightLock_Lock(&sLock);
    Entry* e = &sWaves[wave];
    const u8* data = e->data;
    *size = e->size;
    e->used = now();
    LightLock_Unlock(&sLock);
    return data;
}

void nw4cHostWantWave(uint16_t wave) {
    if (!sReady || wave >= sArchive->waveCount) {
        return;
    }
    int signal = 0;
    LightLock_Lock(&sLock);
    if (sWaves[wave].data == NULL && !sWaveQueued[wave] && (sWaveQueueTail + 1) % WAVE_QUEUE_SIZE != sWaveQueueHead) {
        sWaveQueue[sWaveQueueTail] = wave;
        sWaveQueueTail = (sWaveQueueTail + 1) % WAVE_QUEUE_SIZE;
        sWaveQueued[wave] = 1;
        sWaveRequests++;
        signal = 1;
    }
    LightLock_Unlock(&sLock);
    if (signal) {
        LightEvent_Signal(&sWake);
    }
}

void nw4cHostHoldWave(uint16_t wave, int holding) {
    if (!sReady || wave >= sArchive->waveCount) {
        return;
    }
    LightLock_Lock(&sLock);
    hold(&sWaves[wave], &holding);
    LightLock_Unlock(&sLock);
}

void nw4cHostHold(int sound, int holding) {
    if (!sReady || sound < 0 || sound >= sArchive->soundCount) {
        return;
    }
    LightLock_Lock(&sLock);
    forEachEntry(sound, hold, &holding);
    LightLock_Unlock(&sLock);
}
