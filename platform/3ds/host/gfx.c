// ##############################################################################################
// # The 3DS renderer (citro3d)                                                                 #
// #                                                                                            #
// # Everything the game draws reaches the GPU here, through host.h. The game world             #
// # (platform/3ds/gx) has already turned the Wii's draws into the 3DS GPU's terms: vertices,   #
// # combiner stages and pixel state. Two kinds of draws arrive: vertices already in clip       #
// # space, made on the CPU (layouts, particles, effects: hostGfxDraw), and the native models,  #
// # whose vertices stay in model space and are transformed, lit and texture-mapped by the      #
// # vertex shader (shaders/gx.v.pica) from the uniforms of HostGfxTransform (hostGfxDrawArena, #
// # hostGfxDrawNativeIndexed).                                                                 #
// #                                                                                            #
// # The render target is the 400x240 top screen on its side (240x400): the Wii's 640x456 frame #
// # buffer coordinates are turned onto it in the shader and in the frame buffer reads below.   #
// # This file also paces the frames (at most 30 a second, fewer when the game runs behind),    #
// # starts the GPU while the frame is still being drawn, makes the Wii's EFB copies and reads, #
// # and keeps the diagnostics of a GPU stall.                                                  #
// ##############################################################################################
#include "host.h"
#include "showcase.h"

#include <3ds.h>
#include <citro3d.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "gx_shbin.h"

#define DISPLAY_TRANSFER_FLAGS                                                                                         \
    (GX_TRANSFER_FLIP_VERT(0) | GX_TRANSFER_OUT_TILED(0) | GX_TRANSFER_RAW_COPY(0) |                                  \
     GX_TRANSFER_IN_FORMAT(GX_TRANSFER_FMT_RGBA8) | GX_TRANSFER_OUT_FORMAT(GX_TRANSFER_FMT_RGB8) |                    \
     GX_TRANSFER_SCALING(GX_TRANSFER_SCALE_NO))

// ##############################################################################################
// # Vertex arena and index buffers                                                             #
// #                                                                                            #
// # All vertices live in one array in linear memory, split into windows of 65536 vertices      #
// # because indices are 16 bits: a draw binds one window. Persistent vertices (models uploaded #
// # once, gx/native.cpp) stay until their room is needed (the pieces, below), and are uploaded #
// # again when drawn after that. Transient ones last one frame. The sizes shrink in the 96 MB  #
// # of an Old 3DS.                                                                             #
// ##############################################################################################
// Vertex arena in linear memory (I-4): windows of 65536 vertices, the reach of 16-bit indices.
#define ARENA_WINDOW 65536
// The current frame's vertices take the start of the arena (about 1700 a frame in Good Egg);
// persistent vertices go on after them, to its end. Talking to a penguin in
// Loopdeeloop, the penguins near the camera (high detail, their vertices made each frame) took
// all 16384: the rest of their draws and the dialogue's text, drawn last, were dropped (a
// penguin losing parts, the balloon showing only the text's blue shadow; AppleBerries, 11 Nov,
// 16380 of 16384 in the log).
#define ARENA_TRANSIENT 24576
// Of the frame's vertices, the last ARENA_2D_RESERVE are for the draws made on the CPU (layouts,
// text, the HUD), not models' (HOST_GFX_ARENA_MODEL_FRAME): a dialogue page with its shadow
// takes about 1200.
#define ARENA_2D_RESERVE 2048
// After them, the vertices of the render worker's native jobs (hostGfxRunNativeJob): the draws cut
// or subdivided on the CPU, up to 4000 a drawn frame (native_clip.cpp kSubBudget). Those that can
// serve the next frames too stay, from the start; the frame's own come from the end. When a frame
// like the last one might not find room, it starts with all of them free.
#define ARENA_JOB_TRANSIENT 9216
#define ARENA_JOB_FRAME 4096
#define ARENA_TRANSIENT_ALL (ARENA_TRANSIENT + ARENA_JOB_TRANSIENT)
// ##############################################################################################
// # The pieces of the kept models                                                              #
// #                                                                                            #
// # After the frame's vertices (window ARENA_TRANSIENT_WINDOW, whole vertices) the arena is    #
// # cut in pieces of ARENA_PIECE bytes. A window takes 1 piece, or as many in a row as a large #
// # group needs. Its vertices fill it from the start and the indices that draw them from the   #
// # end. All its vertices have 1 size: whole (68 bytes) or compact (HOST_GFX_COMPACT_VERTEX,   #
// # 44: units 1 and 2 take no input, most of the game's), read with units 1 and 2 as fixed     #
// # attributes (bindWindow). An arena index is window * ARENA_WINDOW + vertex.                 #
// #                                                                                            #
// # With no room left, the window drawn longest ago gives its pieces back, if it was not drawn #
// # in the last ARENA_IDLE_FRAMES pictures: the planet left behind. Only when every window is  #
// # in use is the arena emptied whole, at the next picture's start. Before, that was the only  #
// # way, and what was on screen had to be read from the card again: at Gateway Galaxy's        #
// # flights the game stopped 4 times, up to 1.5 s (Old 3DS, CIA 0.25.61). A model drawn again  #
// # later is uploaded again.                                                                   #
// ##############################################################################################
#define ARENA_PIECE (512 * 1024)
#define ARENA_PIECES 24
// With 96 MB.
#define ARENA_LOW_PIECES 21
// More than the pictures the render worker and the GPU can still be reading.
#define ARENA_IDLE_FRAMES 15
#define ARENA_MAX_WINDOWS 48
#define ARENA_TRANSIENT_WINDOW ARENA_MAX_WINDOWS
typedef struct {
    u8* base;
    u32 used;         // vertices
    u32 stride;       // bytes of a vertex
    u32 bytes;        // of its pieces, 0 for no window
    u32 indexBytes;   // taken from the end
    u32 epoch;        // of its contents, a number no other contents had; 0 for none
    u32 lastDrawn;    // sArenaFrame then
} ArenaWindow;
static ArenaWindow sWindows[ARENA_MAX_WINDOWS + 1];  // by their first piece
static u8* sArenaPool;                               // the pieces
static u32 sArenaPieces;
static u32 sArenaFrame;     // pictures begun
static u32 sLastEpoch;      // the last window's
static u32 sWindowsFreed;   // windows that gave their pieces back
static bool sWindowsLeft;   // some did since the picture's start
_Static_assert(offsetof(HostGfxModelVertex, tex[1]) == HOST_GFX_COMPACT_VERTEX, "compact vertex: the fields before tex[1]");
// Indices of one frame. With 96 MB: the garden took about 1200 a frame.
#define INDEX_BUFFER_SIZE (512 * 1024)
#define INDEX_BUFFER_LOW_SIZE (256 * 1024)
static u32 sIndexBufferSize;
// Internal primitive: a draw of persistent indices (never merged).
#define PRIM_CACHED_INDICES 3

// Command buffer space (in words) kept free for one draw's state changes and the frame end.
#define CMDBUF_RESERVE_WORDS 4096
#define NATIVE_DRAW_BUDGET 2048

// ##############################################################################################
// # Renderer state                                                                             #
// #                                                                                            #
// # What the renderer keeps between draws and frames: the target and the shader, the arena's   #
// # use and the parts of it the CPU wrote since the last cache writeback, counters for the     #
// # log, and the GPU's frame counts (a texture is freed only once the GPU has finished every   #
// # frame that reads it).                                                                      #
// ##############################################################################################
static C3D_RenderTarget* sTarget;
static C3D_RenderTarget* sOutputTarget;
static DVLB_s* sShaderDvlb;
// The shader's entry points (shaders/gx.v.pica, "The program and its variants"): 0 the
// pretransformed draws, 1-4 the model draws with 0-3 texture units, 5-7 those with 1-3 merged
// units (mergeUnits). sVariant is the one bound.
enum { VARIANT_PRETRANSFORMED, VARIANT_MODEL0, VARIANT_SIMPLE1 = VARIANT_MODEL0 + 4, VARIANT_COUNT = VARIANT_SIMPLE1 + 3 };
static shaderProgram_s sShaders[VARIANT_COUNT];
static int sVariant;
static HostGfxModelVertex* sArena;
static u32 sTransientUsed;
static u32 sTransientFrom, sIndicesFrom;  // where this frame's own start (beginFrame)
static u32 sPersistentDirtyLo = ~0u, sPersistentDirtyHi;  // bytes of the pool to write back before the GPU reads them
static u32 sTransientFlushed;
static bool sArenaResetPending;
static unsigned long sArenaEmptied, sArenaFreedLogged;  // for the log: since the last one, then
// Draws dropped since the last log, by reason.
enum { DROP_SKIPPED_FRAME, DROP_INDEX_BUFFER, DROP_COMMAND_BUFFER, DROP_NATIVE_BUDGET, DROP_TRANSIENT_VERTICES, DROP_REASONS };
static unsigned long sDropReasons[DROP_REASONS];
static unsigned long long sGpuWaitTicks;  // time C3D_FrameBegin waited for the GPU (hostGfxTakeGpuWait)
// GPU time of each finished frame from C3D_FrameEnd on (C3D_GetDrawingTime; kickGpu starts it
// earlier), read when the next frame begins.
static float sGpuDrawMsSum, sGpuDrawMsMax;
static unsigned long sGpuDrawSamples;
static unsigned long long sLastKickTick;  // last start of the GPU during the frame (kickGpu)
static unsigned long sGpuKicks;
static unsigned long long sLastFrameEndTick;
static float sFrameMs = 16.7f;  // hostGfxFrameMs
static float sLoopMs = 16.7f;   // the last loop, at most 100 ms
static float sWorkMs = 16.7f;   // the same without its wait for the retrace (planNextFrame)
static unsigned long sGpuBusyFrames;      // frames skipped because the previous Citro3D queue is still running
static bool sFrameLost;                   // this one is, for the worker
static unsigned long sArenaEpoch;  // times the arena was emptied whole
static int sBoundWindow = -1;
static int sBoundLayout = -1;  // attribute layout in use (bindWindow): 0 whole vertices, 1 + swap compact
static C3D_AttrInfo sAttrWhole, sAttrCompact[3];
static u16* sIndices;
static u32 sIndexCount, sIndicesFlushed;
static u32 sPersistentIndexDirtyLo = ~0u, sPersistentIndexDirtyHi;
// What the GPU may read and the cache writeback (flushWrittenData) has to cover. The counters
// and ranges above belong to core 0, which allocates and writes the vertices and indices; with
// the render worker (below) each draw carries what was written before it (WrittenData), and
// these copies are the worker's: the writeback never covers data still being written.
static u32 sFlushVertexLo = ~0u, sFlushVertexHi, sFlushIndexLo = ~0u, sFlushIndexHi;
static u32 sTransientPublished, sIndicesPublished;
static bool sInFrame;

// ##############################################################################################
// # The render worker's own vertices and indices                                               #
// #                                                                                            #
// # A native job (hostGfxRunNativeJob, gx/native_submit.cpp) works out its draw on the render  #
// # worker, and the draws it cuts or subdivides on the CPU need vertices and indices of the    #
// # frame there. They come from parts of the frame's buffers core 0 never takes: the           #
// # ARENA_JOB_TRANSIENT vertices after core 0's, and the last quarter of the frame's indices.  #
// # Vertices taken with HOST_GFX_ARENA_KEEP stay until hostGfxJobVertexEpoch changes.          #
// # Their counters are the worker's (runFrameBegin resets them), and it writes them back       #
// # itself (flushWrittenData). sInJob is set while a job runs: the draw calls it makes then    #
// # run at once, as they are already on the worker. It is the running thread's own (__thread): #
// # core 0 goes on drawing meanwhile.                                                          #
// ##############################################################################################
static __thread bool sInJob;
static u32 sJobTransientUsed, sJobTransientFlushed, sJobIndexUsed, sJobIndexFlushed;
static u32 sJobKeptUsed, sJobKeptFlushed;
static u32 sJobKeptBefore;  // sJobKeptUsed at the frame's start
static unsigned long sJobKeptEpoch = 1;
static bool sJobKeptFull;

// Where the jobs' indices start in sIndices: core 0's end there.
static u32 jobIndexBase(void) {
    return sIndexBufferSize - sIndexBufferSize / 4;
}
// EFB reads (hostGfxPeekEfb, hostGfxReadRgb565) since the last frame log.
static unsigned long sEfbReads;
static unsigned long sGpuFrameBeginCount, sGpuFrameEndCount;
// Frames the GPU has finished (all frames ended before the last successful C3D_FrameBegin).
static unsigned long sCompletedFrames;
static u32 sGpuLastP3dTotal, sGpuLastPpfTotal;
static bool sGpuPerfBaseline;

// ##############################################################################################
// # GPU stall reports                                                                          #
// #                                                                                            #
// # When the GPU never finishes a frame, every later frame waits for it: after 3 frames that   #
// # could not begin, reportGpuStall writes the stalled frame's command buffer, its draws and   #
// # the GPU's registers to the SD card (sdmc:/smg/c3d_stall*.bin), to find the draw that hung  #
// # it. With STALL_DRAW_DIAG the frame is also split into small groups of draws, which costs   #
// # time, so it is off unless a stall is being traced.                                         #
// ##############################################################################################
// What the frame being recorded did besides plain draws, kept for the last submitted frame so a
// GPU that never finishes it can be traced back to the operation that stalled it.
typedef struct {
    unsigned long frame;
    u32 draws, indices, transient;
    u32 splits, copies;
    u32 copyIn, copyInDim, copyOut, copyOutDim, copySize;
    u32 cmdWords;
} FrameOps;
static FrameOps sFrameOps, sSubmittedOps;
static u32* sFrameCmdBase;
static u32 sPeakCmdWords;  // the largest frame since the start, to size C3D_Init's buffer
static bool sStallReported;

// Until the first GPU stall, a frame's command list is ended every DIAG_GROUP draws, so the
// stalled queue entry names a small group of draws; each draw records where its commands start
// and what its vertices hold, and the report lists the draws of the stalled list.
#define DIAG_GROUP 3  // with the queue's room, the first ~66 draws of a frame
// It costs CPU per draw and GX queue entries. Off: the real Old 3DS stalls it traced from CIA
// 0.25.3 came with the 3dsx start-up and never with the CIA (0.25.22 and 0.25.23).
#define STALL_DRAW_DIAG 0
#define DIAG_RECORDS 2048
typedef struct {
    u32 cmd;                  // (virtual) address of the draw's first command word
    u16 count, window;
    u16 minIndex, maxIndex;
    u8 cpu, primitive;        // cpu: pretransformed (clip-space) vertices
    const u16* indices;
    u16 bad;                  // vertices with a NaN or infinite component
    float maxAbs;             // model draws: largest |x|, |y|, |z|
    float minW, maxRatio;     // pretransformed draws: smallest w, largest |x| / w or |y| / w
} DrawRecord;
static DrawRecord sDrawRecords[DIAG_RECORDS], sSubmittedRecords[DIAG_RECORDS];
static u32 sDrawRecordCount, sSubmittedRecordCount, sDrawsSinceSplit;

// Citro3D's context starts with its GX command queue (citro3d source/internal.h, C3D_Context).
// The queue advances one entry per GPU completion event; an entry whose event never comes
// stalls every later frame, so the stalled entry is the one at lastEntry.
extern gxCmdQueue_s __C3D_Context;
// Entries of that queue (hostGfxInit; citro3d makes 32). The GPU kicks take up to GPU_KICK_LIMIT
// of them; screen copies and EFB reads take the rest. With 128 the copies of heavy scenes were
// refused ("screen copy refused, GX queue 107 of 128"): a refused copy keeps its texture's last
// image, and Loopdeeloop's water, which adds the screen behind it in blue, stayed grey (owner,
// CIA 0.22.0). 32 bytes an entry.
#define GX_QUEUE_ENTRIES 256
// Screen copies refused because the GX queue had no room (hostGfxCaptureToTexture), since the
// last log line.
static unsigned long sCopiesRefused;

// Saves the command buffer of the frame the GPU never finished, the GX queue entries and the GPU
// status and PPF transfer registers. (Reading the P3D registers through GSP blocked the program.)
static void reportGpuStall(void) {
    if (sStallReported) {
        return;
    }
    sStallReported = true;
    const FrameOps* o = &sSubmittedOps;
    hostLog("gfx: GPU stall in frame %lu: draws %lu indices %lu transient %lu splits %lu "
            "copies %lu, %lu command words at %p phys %08lx\n",
            o->frame, (unsigned long)o->draws, (unsigned long)o->indices, (unsigned long)o->transient, (unsigned long)o->splits,
            (unsigned long)o->copies, (unsigned long)o->cmdWords, sFrameCmdBase,
            (unsigned long)osConvertVirtToPhys(sFrameCmdBase));
    if (o->copies != 0) {
        hostLog("gfx: GPU stall first copy in %08lx dim %08lx out %08lx dim %08lx size %lu\n", (unsigned long)o->copyIn,
                (unsigned long)o->copyInDim, (unsigned long)o->copyOut, (unsigned long)o->copyOutDim, (unsigned long)o->copySize);
    }

    FILE* file = sFrameCmdBase != NULL ? fopen("sdmc:/smg/c3d_stall.bin", "wb") : NULL;
    if (file != NULL) {
        // CMD2, physical address of the buffer, used words, then the raw PICA command stream.
        u32 header[3] = {0x32444D43, osConvertVirtToPhys(sFrameCmdBase), o->cmdWords};
        fwrite(header, sizeof(u32), 3, file);
        fwrite(sFrameCmdBase, sizeof(u32), o->cmdWords, file);
        fclose(file);
        hostLog("gfx: GPU stall command buffer saved to sdmc:/smg/c3d_stall.bin\n");
    }

    const gxCmdQueue_s* queue = &__C3D_Context;
    if (queue->lastEntry < queue->numEntries && (queue->entries[queue->lastEntry].data[0] & 0xFF) == 0x01) {
        // The stalled command list: its draws, by the address of their first command.
        u32 start = queue->entries[queue->lastEntry].data[1], end = start + queue->entries[queue->lastEntry].data[2];
        u32 listed = 0;
        for (u32 i = 0; i < sSubmittedRecordCount; i++) {
            const DrawRecord* r = &sSubmittedRecords[i];
            if (r->cmd < start || r->cmd >= end) {
                continue;
            }
            if (listed++ >= 80) {
                continue;
            }
            // %g would take printf's deep floating-point path: magnitudes as integers (w in 1/1000).
            hostLog("gfx: GPU stall draw %lu: %s prim %u count %u window %u index %u..%u bad %u max|xyz| %lu min w*1000 %ld max ratio %lu\n",
                    (unsigned long)i, r->cpu ? "cpu" : "model", r->primitive, r->count, r->window, r->minIndex,
                    r->maxIndex, r->bad, (unsigned long)(r->maxAbs < 4.0e9f ? r->maxAbs : 4.0e9f),
                    (long)(r->minW > 2.0e6f ? 2.0e9f : r->minW < -2.0e6f ? -2.0e9f : r->minW * 1000.0f),
                    (unsigned long)(r->maxRatio < 4.0e9f ? r->maxRatio : 4.0e9f));
        }
        // The stalled list's draws: indices and vertices, to replay the vertex shader off the console
        // (the uniforms are in c3d_stall.bin). Persistent data is intact; a frame's transient data
        // may already hold the next frame's.
        FILE* draws = fopen("sdmc:/smg/c3d_stall_draw.bin", "wb");
        if (draws != NULL) {
            for (u32 i = 0; i < sSubmittedRecordCount; i++) {
                const DrawRecord* r = &sSubmittedRecords[i];
                if (r->cmd < start || r->cmd >= end || r->minIndex > r->maxIndex) {
                    continue;
                }
                // DRW2, draw number, command address, index count, window, first and last vertex,
                // primitive, cpu, vertex size; then the indices and the vertices first..last.
                unsigned long stride;
                const u8* first = hostGfxArenaBytes((unsigned long)r->window * ARENA_WINDOW + r->minIndex, &stride);
                u32 header[10] = {0x32575244, i, r->cmd, r->count, r->window, r->minIndex, r->maxIndex, r->primitive, r->cpu, (u32)stride};
                fwrite(header, sizeof(u32), 10, draws);
                fwrite(r->indices, sizeof(u16), r->count, draws);
                fwrite(first, stride, r->maxIndex - r->minIndex + 1u, draws);
            }
            fclose(draws);
            hostLog("gfx: GPU stall draws saved to sdmc:/smg/c3d_stall_draw.bin\n");
        }
        hostLog("gfx: GPU stall list %08lx..%08lx holds %lu of the frame's %lu recorded draws\n", (unsigned long)start, (unsigned long)end,
                (unsigned long)listed, (unsigned long)sSubmittedRecordCount);
    }
    hostLog("gfx: GPU stall queue entries %u max %u submitted %u completed %u\n", queue->numEntries, queue->maxEntries,
            queue->curEntry, queue->lastEntry);
    for (u32 i = 0; i < queue->numEntries && i < queue->maxEntries; i++) {
        const u32* d = queue->entries[i].data;
        hostLog("gfx: GPU stall queue[%lu]%s %08lx %08lx %08lx %08lx %08lx %08lx %08lx %08lx\n", (unsigned long)i,
                i == queue->lastEntry ? " <" : "", (unsigned long)d[0], (unsigned long)d[1], (unsigned long)d[2],
                (unsigned long)d[3], (unsigned long)d[4], (unsigned long)d[5], (unsigned long)d[6], (unsigned long)d[7]);
    }

    static const struct { u32 addr; u8 words; const char* name; } kRegs[] = {
        {0x400000, 16, "ext 0x00"},  // memory fills, then status at 0x34
        {0x400C00, 12, "ppf"},       // display transfer / texture copy
    };
    for (u32 r = 0; r < sizeof(kRegs) / sizeof(kRegs[0]); r++) {
        u32 v[16] = {0};
        Result result = GSPGPU_ReadHWRegs(kRegs[r].addr, v, kRegs[r].words * 4);
        hostLog("gfx: GPU stall regs %s (0x%06lx) result %08lx: %08lx %08lx %08lx %08lx %08lx %08lx %08lx %08lx %08lx %08lx %08lx %08lx %08lx %08lx %08lx %08lx\n",
                kRegs[r].name, (unsigned long)kRegs[r].addr, (unsigned long)result, (unsigned long)v[0], (unsigned long)v[1],
                (unsigned long)v[2], (unsigned long)v[3], (unsigned long)v[4], (unsigned long)v[5], (unsigned long)v[6],
                (unsigned long)v[7], (unsigned long)v[8], (unsigned long)v[9], (unsigned long)v[10], (unsigned long)v[11],
                (unsigned long)v[12], (unsigned long)v[13], (unsigned long)v[14], (unsigned long)v[15]);
    }
}

// Read libctru's hardware performance log at sparse diagnostic points. Citro3D queues
// frames asynchronously; P3D/PPF progress and the pending top-screen swap separate a
// completed render from a completed display transfer/presentation.
static void logGpuProgress(const char* point) {
    GSPGPU_PerfLog perf = {};
    Result result = GSPGPU_GetPerfLog(&perf);
    if (R_FAILED(result)) {
        hostLog("gfx: GPU %s perf log read failed 0x%08lx\n", point, (unsigned long)result);
        return;
    }

    u32 p3d = perf.entries[GSPGPU_EVENT_P3D].totalDurationUs;
    u32 ppf = perf.entries[GSPGPU_EVENT_PPF].totalDurationUs;
    u32 p3dDelta = sGpuPerfBaseline ? p3d - sGpuLastP3dTotal : 0;
    u32 ppfDelta = sGpuPerfBaseline ? ppf - sGpuLastPpfTotal : 0;
    // Avoid printf's floating-point dtoa path in this recurring diagnostic. On 3DS that
    // path has a deep stack frame; a busy GPU can reach it repeatedly on the shallow game stack.
    unsigned long drawUs = (unsigned long)(C3D_GetDrawingTime() * 1000.0f);
    unsigned long cpuUs = (unsigned long)(C3D_GetProcessingTime() * 1000.0f);
    hostLog("gfx: GPU %s P3D last=%lu total=%lu (+%lu us), PPF last=%lu total=%lu (+%lu us), draw %lu us, CPU %lu us, top pending %d, C3D vblank %lu/%lu\n",
            point, (unsigned long)perf.entries[GSPGPU_EVENT_P3D].lastDurationUs, (unsigned long)p3d,
            (unsigned long)p3dDelta, (unsigned long)perf.entries[GSPGPU_EVENT_PPF].lastDurationUs,
            (unsigned long)ppf, (unsigned long)ppfDelta, drawUs, cpuUs,
            gspIsPresentPending(GSP_SCREEN_TOP), (unsigned long)C3D_FrameCounter(0), (unsigned long)C3D_FrameCounter(1));
    sGpuLastP3dTotal = p3d;
    sGpuLastPpfTotal = ppf;
    sGpuPerfBaseline = true;
}

// ##############################################################################################
// # Frame pacing state                                                                         #
// #                                                                                            #
// # The game updates at every retrace (60 Hz); the port draws at most every second one, and    #
// # fewer while the game runs behind the clock, so that its updates keep the game's speed.     #
// # planNextFrame decides at each frame's end whether the next loop draws.                     #
// ##############################################################################################
static u32 sFrameNumber;
static u32 sClearColor = 0x000000FF;
static bool sBlackScreen;
static unsigned long sLastFrameVBlank = ~0ul;  // vertical blank of the last submitted frame
static unsigned long sLastBeginVBlank = ~0ul;  // vertical blank the last drawn frame began in
// Vertical blank count when the last C3D_FrameBegin succeeded (see "Ending a frame on time").
static volatile unsigned long sBegunVBlank;
static bool sEndPending;  // core 0 ran the frame's end: C3D_FrameEnd waits for the next retrace
static void endFrameOnTime(void);
static bool sSkipFrame;                        // the current frame is dropped
// The port draws at most 30 frames a second: a frame is drawn only HOST_GFX_FRAME_VBLANKS vertical
// blanks or more after the last drawn one began. The game's update still runs every retrace (60 Hz),
// so it keeps its speed; the frames in between are not drawn (GameSystem::frameLoop).
#define HOST_GFX_FRAME_VBLANKS 2
// The game runs one update per loop, and a loop over a retrace slows the game down: the console's
// game logic alone costs 12-18 ms of the 16.7. While the game runs behind the retrace, frames are
// drawn only every HOST_GFX_LATE_FRAME_VBLANKS (20 a second), so that the cheap undrawn loops catch
// up on the clock (CIA 0.14.5: 17-50 ms loops, the game at 35-100% of its speed).
#define HOST_GFX_LATE_FRAME_VBLANKS 3
// A loop that begins later than this after the vertical blank did not wait for it: it is behind.
// (Waking up after the retrace can include the audio threads' work.)
#define HOST_GFX_LATE_MS 4.0f
static bool sNextFrameDrawn = true;  // hostGfxNextFrameDrawn
static bool sLoopLate;               // the current loop began behind the retrace
// hostPerfDetail: lowered while the game runs under ~88% of its speed, raised back above ~96%.
#define HOST_PERF_DETAIL_MIN 0.4f
static float sPerfDetail = 1.0f;
// What the native jobs get of the detail and of the frame's number: the values of the frame they
// draw, while core 0 goes on to the next loops (runFrameBegin sets them).
static float sDrawnDetail = 1.0f;
static unsigned long sDrawnFrame;
static u32 sNativeDrawsThisFrame;
static u32 sDrawCallsThisFrame;
static u32 sDroppedDrawsThisFrame;
static bool sNativeBudgetReported;
static void flushPendingDraw(void);
static void renderIdle(void);  // waits until the render worker has run every draw handed over
static void waitForGpu(void);
static char sShotPending[64];                  // screenshot to save once the frame is rendered
static char sShotNextFrame[64];                // screenshot of the next frame (hostGfxRequestShot)
static char sShotRequested[64];                // screenshot of the frame being drawn
static bool sDrawNextFrame;                    // a one-time screen capture waits for the next frame (hostGfxDrawNextFrame)
// Last state sent to the GPU this frame: unchanged parts are not sent again, which keeps the
// command buffer small (citro3d re-emits every setting it is handed).
static HostGfxState sLastState;
static bool sLastStateValid;
// Stencil: the ambient one (hostGfxSetStencilAmbient) and the one the GPU has now.
typedef struct {
    unsigned char enable, func, ref, mask, writeMask, fail, zfail, zpass;
} StencilState;
static StencilState sStencilAmbient, sStencilApplied;
static bool sStencilAppliedValid;
static C3D_Tex sBlankTexture;  // bound to texture units a draw does not use
// Fog LUTs already built, by their GX fog parameters: materials with different fog alternate
// within a frame, and building one costs 129 exponentials and a conversion.
#define FOG_CACHE_SIZE 8
static struct {
    bool valid;
    u32 a, b, shift, c;
    C3D_FogLut lut;
} sFogCache[FOG_CACHE_SIZE];
static u32 sFogCacheNext;
static unsigned long sFogLutBuilds;
// applyFog runs on the renderer thread, whose stack is shared with game code and is relatively
// shallow. Keep the LUT scratch buffers out of its stack frame (even the no-fog path).
static float sFogLutValues[129];
static float sFogLutData[256];

// ##############################################################################################
// # Shader uniforms                                                                            #
// #                                                                                            #
// # The locations of the vertex shader's uniforms, and the transform last sent: a draw sends   #
// # only the vectors that changed (uploadTransform).                                           #
// ##############################################################################################
// Shader uniforms (shaders/gx.v.pica) and what was last sent of them.
enum { MODE_NONE, MODE_PRETRANSFORMED, MODE_MODEL };
static int sMode;  // kind of the draws the shader is set up for
static bool sTransformValid;
static unsigned long sTransformVersion;
// The switches last sent. The vectors last sent are Citro3D's own copy, C3D_FVUnif.
static struct {
    unsigned char lit, lightCount, view[3], divide[3], nrmpalette, nrmcofactor, vtxmtx[3];
} sSent;
static s8 sLocClip, sLocPalette, sLocTexMtx, sLocTexPost, sLocTexFinal, sLocMaterial, sLocAmbient, sLocMaskMat, sLocMaskAmb,
    sLocMaskLit, sLocSrtg, sLocLights;
static s8 sLocLit, sLocHasLights, sLocView[3], sLocDivide[3], sLocNrmPalette, sLocLightLoop;
static s8 sLocVtxMtx[3], sLocNrmCofactor;

// ##############################################################################################
// # Initialization                                                                             #
// #                                                                                            #
// # citro3d with a larger command buffer and GX queue, the combiner buffer's constant 0.5, the #
// # render target on the top screen, the shader and its vertex layout (HostGfxModelVertex,     #
// # host.h), the arena and the index buffers, and the blank texture for unused units.          #
// ##############################################################################################
static void setKickInterval(void);  // Starting the GPU during the frame, below
static void writeBack(const void* from, u32 bytes);  // Cache writeback, below
static u32 sCmdBufBytes;            // the buffer of a picture's GPU commands

void hostGfxInit(void) {
    setKickInterval();
    // 2 MB, or 512 KB in the 96 MB of an Old 3DS, where a picture's commands took 104 KB at most
    // (CIA 0.25.58) while the textures of the same picture did not all fit in memory.
    sCmdBufBytes = C3D_DEFAULT_CMDBUF_SIZE * (hostLowMemory() ? 2 : 8);
    C3D_Init(sCmdBufBytes);
    // citro3d's GX queue holds 32 entries a frame (C3D_Init) and panics when full: the GPU
    // starts during the frame (kickGpu) and EFB copies each take entries. Its array is malloc'd
    // (C3D_Fini frees it); the queue is empty and idle here.
    gxCmdEntry_s* entries = malloc(GX_QUEUE_ENTRIES * sizeof(gxCmdEntry_s));
    if (entries != NULL) {
        free(__C3D_Context.entries);
        __C3D_Context.entries = entries;
        __C3D_Context.maxEntries = GX_QUEUE_ENTRIES;
    }
    // The combiner buffer is never updated, so every stage reads its initial colour as
    // GPU_PREVIOUS_BUFFER: 0.5, a second constant the material combiners use (mat.py half).
    C3D_TexEnvBufUpdate(C3D_Both, 0);
    C3D_TexEnvBufColor(0x80808080);
#if SMG_DIAG_CLEAR_ONLY && SMG_DIAG_FIRST_DRAW_ONLY
    sClearColor = 0xFF00FFFF;  // visible magenta: proves the top-screen clear/transfer path
    hostLog("gfx: diagnostic first clear is magenta\n");
#endif
    Result perfResult = GSPGPU_SetPerfLogMode(true);
    hostLog("gfx: GPU performance log enable result 0x%08lx\n", (unsigned long)perfResult);
    if (R_SUCCEEDED(perfResult)) {
        logGpuProgress("baseline");
    }

    sOutputTarget = C3D_RenderTargetCreate(240, 400, GPU_RB_RGBA8, GPU_RB_DEPTH24_STENCIL8);
    C3D_RenderTargetSetOutput(sOutputTarget, GFX_TOP, GFX_LEFT, DISPLAY_TRANSFER_FLAGS);
    sTarget = sOutputTarget;

    sShaderDvlb = DVLB_ParseFile((u32*)gx_shbin, gx_shbin_size);
    for (int i = 0; i < VARIANT_COUNT; i++) {
        shaderProgramInit(&sShaders[i]);
        shaderProgramSetVsh(&sShaders[i], &sShaderDvlb->DVLE[i]);
    }
    sVariant = VARIANT_PRETRANSFORMED;
    C3D_BindProgram(&sShaders[sVariant]);

    // Locations are register numbers minus 0x10: float c0-c95 from 0, integer i0-i3 from 0x60,
    // boolean b0-b15 from 0x68.
    shaderInstance_s* vsh = sShaders[VARIANT_PRETRANSFORMED].vertexShader;
    sLocClip = shaderInstanceGetUniformLocation(vsh, "clip");
    sLocPalette = shaderInstanceGetUniformLocation(vsh, "palette");
    sLocTexMtx = shaderInstanceGetUniformLocation(vsh, "texmtx");
    sLocTexPost = shaderInstanceGetUniformLocation(vsh, "texpost");
    sLocTexFinal = shaderInstanceGetUniformLocation(vsh, "texfinal");
    sLocMaterial = shaderInstanceGetUniformLocation(vsh, "material");
    sLocAmbient = shaderInstanceGetUniformLocation(vsh, "ambient");
    sLocMaskMat = shaderInstanceGetUniformLocation(vsh, "maskmat");
    sLocMaskAmb = shaderInstanceGetUniformLocation(vsh, "maskamb");
    sLocMaskLit = shaderInstanceGetUniformLocation(vsh, "masklit");
    sLocSrtg = shaderInstanceGetUniformLocation(vsh, "srtg");
    sLocLights = shaderInstanceGetUniformLocation(vsh, "lights");
    sLocLit = shaderInstanceGetUniformLocation(vsh, "lit");
    sLocHasLights = shaderInstanceGetUniformLocation(vsh, "haslights");
    sLocView[0] = shaderInstanceGetUniformLocation(vsh, "view0");
    sLocView[1] = shaderInstanceGetUniformLocation(vsh, "view1");
    sLocView[2] = shaderInstanceGetUniformLocation(vsh, "view2");
    sLocDivide[0] = shaderInstanceGetUniformLocation(vsh, "divide0");
    sLocDivide[1] = shaderInstanceGetUniformLocation(vsh, "divide1");
    sLocDivide[2] = shaderInstanceGetUniformLocation(vsh, "divide2");
    sLocNrmPalette = shaderInstanceGetUniformLocation(vsh, "nrmpalette");
    sLocNrmCofactor = shaderInstanceGetUniformLocation(vsh, "nrmcofactor");
    sLocVtxMtx[0] = shaderInstanceGetUniformLocation(vsh, "vtxmtx0");
    sLocVtxMtx[1] = shaderInstanceGetUniformLocation(vsh, "vtxmtx1");
    sLocVtxMtx[2] = shaderInstanceGetUniformLocation(vsh, "vtxmtx2");
    sLocLightLoop = shaderInstanceGetUniformLocation(vsh, "lightloop");
    hostLog("gfx: shader uniforms clip %d palette %d lights %d, bools %d..%d, loop %d\n", sLocClip, sLocPalette, sLocLights,
            sLocLit - 0x68, sLocDivide[2] - 0x68, sLocLightLoop - 0x60);

    C3D_AttrInfo* attr = C3D_GetAttrInfo();
    AttrInfo_Init(attr);
    AttrInfo_AddLoader(attr, 0, GPU_FLOAT, 3);          // position
    AttrInfo_AddLoader(attr, 1, GPU_FLOAT, 3);          // normal
    AttrInfo_AddLoader(attr, 2, GPU_UNSIGNED_BYTE, 4);  // colour
    AttrInfo_AddLoader(attr, 3, GPU_UNSIGNED_BYTE, 4);  // position matrix row
    AttrInfo_AddLoader(attr, 4, GPU_FLOAT, 3);          // texture coordinate generation inputs
    AttrInfo_AddLoader(attr, 5, GPU_FLOAT, 3);
    AttrInfo_AddLoader(attr, 6, GPU_FLOAT, 3);
    sAttrWhole = *attr;
    // Compact vertices: unit 0's input from the buffer into the register the swap gives it
    // (bindWindow's kOrders), the other two fixed (0, 0, 1, 1), what whole vertices hold there.
    for (int swap = 0; swap < 3; swap++) {
        static const int kUnit0Reg[3] = {4, 5, 6};
        C3D_AttrInfo* c = &sAttrCompact[swap];
        AttrInfo_Init(c);
        AttrInfo_AddLoader(c, 0, GPU_FLOAT, 3);
        AttrInfo_AddLoader(c, 1, GPU_FLOAT, 3);
        AttrInfo_AddLoader(c, 2, GPU_UNSIGNED_BYTE, 4);
        AttrInfo_AddLoader(c, 3, GPU_UNSIGNED_BYTE, 4);
        AttrInfo_AddLoader(c, kUnit0Reg[swap], GPU_FLOAT, 3);
        for (int reg = 4; reg <= 6; reg++) {
            if (reg != kUnit0Reg[swap]) {
                AttrInfo_AddFixed(c, reg);  // attributes 5 and 6
            }
        }
    }

    sArenaPieces = hostLowMemory() ? ARENA_LOW_PIECES : ARENA_PIECES;
    sArena = linearAlloc(ARENA_TRANSIENT_ALL * sizeof(HostGfxModelVertex) +
                         sArenaPieces * ARENA_PIECE);
    // The frame's vertices first, then the pieces.
    sWindows[ARENA_TRANSIENT_WINDOW].base = (u8*)sArena;
    sWindows[ARENA_TRANSIENT_WINDOW].stride = sizeof(HostGfxModelVertex);
    sArenaPool = (u8*)sArena + ARENA_TRANSIENT_ALL * sizeof(HostGfxModelVertex);
    sIndexBufferSize = hostLowMemory() ? INDEX_BUFFER_LOW_SIZE : INDEX_BUFFER_SIZE;
    sIndices = linearAlloc(sIndexBufferSize * sizeof(u16));
    if (sArena == NULL || sIndices == NULL) {
        hostFatal("Could not allocate the vertex buffers.");
    }
    C3D_TexInit(&sBlankTexture, 8, 8, GPU_RGBA8);
    memset(sBlankTexture.data, 0xFF, 8 * 8 * 4);
    writeBack(sBlankTexture.data, 8 * 8 * 4);
}

// ##############################################################################################
// # Textures                                                                                   #
// #                                                                                            #
// # Decoded RGBA8 pixels become a texture in the smallest GPU format that holds them as they   #
// # are, written in the GPU's 8x8 tiles and upside down (the GPU stores the bottom row first). #
// # Textures the converter already wrote in the GPU's layout (ETC1, ETC1A4, LA4) are copied as #
// # they are. A texture released while the GPU may still read it waits in sPendingDeletes      #
// # until the next frame begins.                                                               #
// ##############################################################################################
// Textures released during a frame are deleted once the GPU is done with it.
#define MAX_PENDING_DELETES 4096
static C3D_Tex* sPendingDeletes[MAX_PENDING_DELETES];
static int sPendingDeleteCount;
static bool sPendingDeleteOverflowReported;

// ##############################################################################################
// # Textures in the video memory                                                               #
// #                                                                                            #
// # Core 0 and the GPU share the main memory, and each line core 0 misses in its cache waits   #
// # behind what the GPU reads there. That is thought to be why the opening pages took core 0   #
// # about 1.5 ms a picture longer once the GPU drew them during its work instead of after (CIA #
// # 0.25.60 log). The video memory is the GPU's own: 6 MB, 5 of them free, and the textures a  #
// # scene uses take 0.5 to 2.8 MB. So on an Old 3DS a new texture is made in main memory as    #
// # ever, and the GPU copies it at the start of a picture (recordTextureMoves), as the CPU     #
// # cannot write there (cia_showcase.rsf). With no room left it stays where it is. The cache   #
// # (rvl/jut_texture.cpp) makes room in each memory apart. On a New 3DS nothing moves: not     #
// # measured there.                                                                            #
// #                                                                                            #
// # Formats of 4 bits a texel (ETC1) stay in main memory: bound to unit 1 from the video       #
// # memory they make the GPU stop for good after a random time (3dbrew, GPU/Pitfalls, "TEXUNIT1#
// # Corruption and Instability"). Good Egg Galaxy stopped so after 20 minutes (CIA 0.25.71:    #
// # 11 of the 24 draws in the command list it never finished had one there).                   #
// ##############################################################################################
#define TO_VIDEO 512            // shortcut: textures made past these before a picture stay
#define TO_VIDEO_AT_ONCE 32     // each copy is a GX command: the next ones wait for these
#define TO_VIDEO_SMALLEST 256u  // bytes
static C3D_Tex* sToVideo[TO_VIDEO];        // new ones, still to move
static C3D_Tex* sMoving[TO_VIDEO_AT_ONCE];  // handed to the worker, no frame finished since
static int sToVideoCount, sMovingCount;
static unsigned long sMovingFrame;  // hostGfxFrameId of their frame
static unsigned long sMovedTextures, sMovedBytes, sNotMoved;  // for the log

static bool usesVideoMemory(void) {
    return hostLowMemory() && !envIsHomebrew();
}

// Never the last bytes: libctru takes a video memory with nothing free for one never set up, and
// gives all of it out again (vramInit asks MemPool::Ready). Seen with the world test's
// "littlevideo".
static bool videoRoomFor(u32 bytes) {
    return usesVideoMemory() && vramSpaceFree() >= bytes + 4096;
}

static bool inVideoMemory(const void* data) {
    return (u32)data - OS_VRAM_VADDR < OS_VRAM_SIZE;
}

static bool hasFourBits(const C3D_Tex* tex) {
    return tex->fmt == GPU_ETC1 || tex->fmt == GPU_L4 || tex->fmt == GPU_A4;
}

static void* newTexture(C3D_Tex* tex) {
    if (usesVideoMemory() && tex->size >= TO_VIDEO_SMALLEST && sToVideoCount < TO_VIDEO &&
        !hasFourBits(tex)) {
        sToVideo[sToVideoCount++] = tex;
    }
    return tex;
}

static void forgetNewTexture(const C3D_Tex* tex) {
    for (int i = 0; i < sToVideoCount; i++) {
        if (sToVideo[i] == tex) {
            sToVideo[i] = sToVideo[--sToVideoCount];
            return;
        }
    }
}

int hostGfxTexturePlace(void* texture) {  // host.h
    for (int i = 0; i < sMovingCount && sCompletedFrames < sMovingFrame; i++) {
        if (sMoving[i] == texture) {
            return HOST_TEXTURE_MOVING;
        }
    }
    return inVideoMemory(((C3D_Tex*)texture)->data) ? HOST_TEXTURE_VIDEO : HOST_TEXTURE_MAIN;
}

unsigned long hostGfxVideoFree(void) {
    return usesVideoMemory() ? vramSpaceFree() : ~0ul;
}

// Position of texel (x, y) inside an 8x8 tile: x and y bits interleaved (Morton order).
static inline u32 mortonOffset(u32 x, u32 y) {
    return (x & 1) | ((y & 1) << 1) | ((x & 2) << 1) | ((y & 2) << 2) | ((x & 4) << 2) | ((y & 4) << 3);
}

static GPU_TEXTURE_WRAP_PARAM wrapMode(int wrap) {
    switch (wrap) {
    case 1:
        return GPU_REPEAT;
    case 2:
        return GPU_MIRRORED_REPEAT;
    default:
        return GPU_CLAMP_TO_EDGE;
    }
}

// The smallest GPU format that holds the decoded 0xRRGGBBAA texels as they are: grey images as
// L8, LA4 or LA8 (the Wii's I4, I8, IA4, IA8), opaque colour as RGB565, colour with on/off alpha
// as RGBA5551 (the Wii's CMPR, RGB565 and most RGB5A3 hold no more), anything else as RGBA8.
// The decoded RGBA8 of every texture filled the linear heap in Good Egg (CIA 0.10.14).
static GPU_TEXCOLOR textureFormat(const unsigned long* pPixels, unsigned count) {
    // Bits found set in any texel. A test for each texel would cost more than the sums.
    u32 colour = 0, translucent = 0, partial = 0, eightBits = 0;
    for (unsigned i = 0; i < count; i++) {
        const u32 p = pPixels[i];
        colour |= p ^ (p << 8);      // top half: red against green, green against blue
        translucent |= ~p;           // low byte: alpha under 255
        partial |= (p & 0xFF) + 1;   // bits 1 to 7: alpha neither 0 nor 255
        eightBits |= p ^ (p >> 4);   // the halves of each byte: what 4 bits a channel expand to
    }
    const bool opaque = (translucent & 0xFF) == 0;
    if ((colour >> 16) == 0) {
        return opaque ? GPU_L8 : (eightBits & 0x0F0F0F0F) == 0 ? GPU_LA4 : GPU_LA8;
    }
    return opaque ? GPU_RGB565 : (partial & 0xFE) == 0 ? GPU_RGBA5551 : GPU_RGBA8;
}

// Texels are stored in 8x8 tiles, Morton order inside a tile (RGBA8 as 0xRRGGBBAA little-endian
// words, the 16-bit formats as little-endian halfwords, LA8 with the alpha in the low byte,
// LA4 with it in the low half, as texreduce.py writes it). The GPU samples the first row in
// memory at t = 1 (images are stored bottom-up), while the Wii samples its top row at t = 0, so
// image row y goes to memory row (potHeight - 1 - y). Seen on the strap screen, a single large
// texture that was shown upside down and cut.
//
// Each format has a loop of its own (storeAs, with the format a constant), which stores 8 texels
// at known places of their tile. Choosing the format and computing the place for each texel cost
// most of the time of a new texture.
static inline __attribute__((always_inline)) void storeTexel(void* data, GPU_TEXCOLOR format,
                                                             u32 index, u32 p) {
    const u32 r = p >> 24, g = (p >> 16) & 0xFF, b = (p >> 8) & 0xFF, a = p & 0xFF;
    switch (format) {
    case GPU_L8:
        ((u8*)data)[index] = (u8)r;
        break;
    case GPU_LA4:
        ((u8*)data)[index] = (u8)((r & 0xF0) | (a >> 4));
        break;
    case GPU_LA8:
        ((u16*)data)[index] = (u16)((r << 8) | a);
        break;
    case GPU_RGB565:
        ((u16*)data)[index] = (u16)(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3));
        break;
    case GPU_RGBA5551:
        ((u16*)data)[index] =
            (u16)(((r >> 3) << 11) | ((g >> 3) << 6) | ((b >> 3) << 1) | (a >> 7));
        break;
    default:
        ((u32*)data)[index] = p;
        break;
    }
}

static inline __attribute__((always_inline)) void storeAs(
    void* data, GPU_TEXCOLOR format, u32 size, const unsigned long* pPixels, unsigned width,
    unsigned height, unsigned potWidth, unsigned potHeight) {
    for (u32 y = 0; y < height; y++) {
        const u32 row = potHeight - 1 - y;
        // Where the row starts in its first tile. The next tile is 64 texels on.
        u8* out = (u8*)data + ((row / 8) * potWidth * 8 + mortonOffset(0, row & 7)) * size;
        u32 x = 0;
        for (; x + 8 <= width; x += 8, pPixels += 8, out += 64 * size) {
#pragma GCC unroll 8
            for (u32 k = 0; k < 8; k++) {
                storeTexel(out, format, mortonOffset(k, 0), pPixels[k]);
            }
        }
        for (; x < width; x++) {
            storeTexel(out, format, mortonOffset(x & 7, 0), *pPixels++);
        }
    }
}

static void storeTexels(void* data, GPU_TEXCOLOR format, const unsigned long* pPixels,
                        unsigned width, unsigned height, unsigned potWidth, unsigned potHeight) {
    switch (format) {
    case GPU_L8:
        storeAs(data, GPU_L8, 1, pPixels, width, height, potWidth, potHeight);
        break;
    case GPU_LA4:
        storeAs(data, GPU_LA4, 1, pPixels, width, height, potWidth, potHeight);
        break;
    case GPU_LA8:
        storeAs(data, GPU_LA8, 2, pPixels, width, height, potWidth, potHeight);
        break;
    case GPU_RGB565:
        storeAs(data, GPU_RGB565, 2, pPixels, width, height, potWidth, potHeight);
        break;
    case GPU_RGBA5551:
        storeAs(data, GPU_RGBA5551, 2, pPixels, width, height, potWidth, potHeight);
        break;
    default:
        storeAs(data, GPU_RGBA8, 4, pPixels, width, height, potWidth, potHeight);
        break;
    }
}

void* hostGfxTextureCreate(const unsigned long* pPixels, unsigned width, unsigned height, unsigned potWidth, unsigned potHeight,
                           int wrapS, int wrapT, int linear, int minLinear) {
    GPU_TEXCOLOR format = textureFormat(pPixels, width * height);
    C3D_Tex* tex = malloc(sizeof(C3D_Tex));
    if (tex == NULL || !C3D_TexInit(tex, potWidth, potHeight, format)) {
        free(tex);
        return NULL;
    }
    memset(tex->data, 0, tex->size);
    storeTexels(tex->data, format, pPixels, width, height, potWidth, potHeight);
    writeBack(tex->data, tex->size);

    C3D_TexSetWrap(tex, wrapMode(wrapS), wrapMode(wrapT));
    C3D_TexSetFilter(tex, linear ? GPU_LINEAR : GPU_NEAREST, minLinear ? GPU_LINEAR : GPU_NEAREST);
    return newTexture(tex);
}

// ##############################################################################################
// # Textures with their own mipmaps                                                            #
// #                                                                                            #
// # A few Wii textures draw differently by distance through their mipmaps: the small levels    #
// # are not the large one halved (Beach Bowl's sea, TransparencyMM, is clear at level 0 and    #
// # opaque from level 2). The converter keeps their levels (texreduce.MIPMAPPED) and they are  #
// # uploaded here with all of them, the Wii's filter between levels and its LOD bias. pPixels  #
// # holds the levels one after the other, each half the one before, all power-of-two sizes.    #
// ##############################################################################################
void* hostGfxTextureCreateMipmap(const unsigned long* pPixels, unsigned width, unsigned height, unsigned levels, int wrapS, int wrapT,
                                 int linear, int minLinear, int mipLinear, float lodBias) {
    unsigned total = 0;
    for (unsigned l = 0; l < levels; l++) {
        total += (width >> l) * (height >> l);
    }
    GPU_TEXCOLOR format = textureFormat(pPixels, total);
    C3D_Tex* tex = malloc(sizeof(C3D_Tex));
    if (tex == NULL || !C3D_TexInitWithParams(tex, NULL, (C3D_TexInitParams){(u16)width, (u16)height, (u8)(levels - 1), format, GPU_TEX_2D, false})) {
        free(tex);
        return NULL;
    }
    const unsigned long* level = pPixels;
    for (unsigned l = 0; l < levels; l++) {
        const unsigned w = width >> l, h = height >> l;
        storeTexels(C3D_Tex2DGetImagePtr(tex, (int)l, NULL), format, level, w, h, w, h);
        level += w * h;
    }
    writeBack(tex->data, C3D_TexCalcTotalSize(tex->size, tex->maxLevel));  // size is level 0's alone

    C3D_TexSetWrap(tex, wrapMode(wrapS), wrapMode(wrapT));
    C3D_TexSetFilter(tex, linear ? GPU_LINEAR : GPU_NEAREST, minLinear ? GPU_LINEAR : GPU_NEAREST);
    C3D_TexSetFilterMipmap(tex, mipLinear ? GPU_LINEAR : GPU_NEAREST);
    C3D_TexSetLodBias(tex, lodBias);
    return newTexture(tex);
}

void* hostGfxTextureCreateNative(const void* pData, int nativeFormat, unsigned width, unsigned height, unsigned levels, int wrapS,
                                 int wrapT, int linear, int minLinear, int mipLinear, float lodBias) {
    static const GPU_TEXCOLOR kFormats[] = {GPU_ETC1, GPU_ETC1A4, GPU_LA4};
    C3D_Tex* tex = malloc(sizeof(C3D_Tex));
    if (tex == NULL || !C3D_TexInitWithParams(tex, NULL, (C3D_TexInitParams){(u16)width, (u16)height, (u8)(levels - 1),
                                                                             kFormats[nativeFormat], GPU_TEX_2D, false})) {
        free(tex);
        return NULL;
    }
    const u32 bytes = C3D_TexCalcTotalSize(tex->size, tex->maxLevel);  // size is level 0's alone
    memcpy(tex->data, pData, bytes);
    writeBack(tex->data, bytes);
    C3D_TexSetWrap(tex, wrapMode(wrapS), wrapMode(wrapT));
    C3D_TexSetFilter(tex, linear ? GPU_LINEAR : GPU_NEAREST, minLinear ? GPU_LINEAR : GPU_NEAREST);
    if (levels > 1) {
        C3D_TexSetFilterMipmap(tex, mipLinear ? GPU_LINEAR : GPU_NEAREST);
        C3D_TexSetLodBias(tex, lodBias);
    }
    return newTexture(tex);
}

void hostGfxTextureDestroy(void* texture) {
    forgetNewTexture(texture);
    if (sPendingDeleteCount < MAX_PENDING_DELETES) {
        sPendingDeletes[sPendingDeleteCount++] = texture;
    } else if (!sPendingDeleteOverflowReported) {
        hostLog("gfx: deferred texture deletion queue full; texture handle leaked\n");
        sPendingDeleteOverflowReported = true;
    }
}

void hostGfxTextureDestroyNow(void* texture) {
    forgetNewTexture(texture);
    C3D_TexDelete((C3D_Tex*)texture);
    free(texture);
}

// ##############################################################################################
// # Frame pacing                                                                               #
// #                                                                                            #
// # Whether the next loop draws, and the detail level (hostPerfDetail) the rest of the port    #
// # lowers its work by while the game runs behind: fewer particles and ribbon points. With a   #
// # drawn and an undrawn loop together over 37 ms, one loop in three is drawn, until they are  #
// # under 34 ms again (DETAILS.md, section 7). With 96 MB: HOST_GFX_THIRD_ENTER_LOW_MS below.  #
// ##############################################################################################
static void beginFrame(void);

int hostGfxFrameDropped(void) {
    beginFrame();
    return sSkipFrame;
}

float hostGfxFrameMs(void) {
    return sFrameMs;
}

int hostGfxNextFrameDrawn(void) {
    return sNextFrameDrawn;
}

// ##############################################################################################
// # The frame of a one-time screen capture is drawn                                            #
// #                                                                                            #
// # The game asks for a capture in its update (CaptureScreenDirector::requestCaptureTiming)    #
// # and takes it in the next draw, the scene still drawn. Entering a Terrace dome, it asks in  #
// # the same update for the capture and the stage change. In a frame the pacing skips nothing  #
// # is copied and the capture waits for the next drawn one, when the scene has stopped drawing:#
// # the wipe's frozen frame, and the lives count after a fall, were the blue clear colour     #
// # (owner, CIA 0.21.8). The next frame is drawn, as a debug screenshot's is.                  #
// ##############################################################################################
void hostGfxDrawNextFrame(void) {
    sNextFrameDrawn = true;
    sDrawNextFrame = true;
}

float hostPerfDetail(void) {
    return sInJob ? sDrawnDetail : sPerfDetail;
}

// At the end of a frame: whether the next loop draws, and the detail level. The next loop begins
// in the next vertical blank, or in this one when the game is behind (the retrace it would wait
// for has passed).
static unsigned long sPacingLoops, sPacingDrawn, sPacingLate;
static unsigned long sPacingVBlank = ~0ul;
// The game's speed before its smoothness: with a drawn loop and an undrawn one together over about
// 37ms, one loop in three is drawn, until the two are under 34 ms. They are measured whichever is in use.
// N3DS: the loops count without their wait for the retrace, like on O3DS. With the wait in, 3
// loops at full speed always add up to 50 ms, so after one busy moment it stayed at 20/15 fps
// even with half the time free (0.26.0 log on a N3DSXL, Observatory: the stuck parts needed 20ms
// for a drawn and an undrawn loop, the 30fps parts 23). 2 retraces are 33.4 ms, 3 are 50.1.
#define HOST_GFX_THIRD_ENTER_MS 37.0f
// Back to 1 in 2 as soon as the pair about fits its 2 retraces. The Comet Observatory and
// Honeyhive take 31-34 ms, with short peaks. At 35 and 29ms, then 35 and 32, a peak left them
// at 20-25fps with time to spare: 39 of the 44 slow stretches of the Observatory needed 33ms
// or less. One in two at 32-34ms gave 28 to 29fps at 98-99% speed (N3DSXL logs).
#define HOST_GFX_THIRD_LEAVE_MS 34.0f
// With 96 MB (light mode) one loop in two is drawn while a drawn and an undrawn one fit 2
// retraces, else one in three, always at that beat. Until CIA 0.25.45 a loop drew when it began
// within HOST_GFX_LATE_MS of a retrace, or 8 retraces after the last picture. A game that is
// always behind begins its loops anywhere in the retrace, so that was chance: 1 to 8 game steps
// passed between two pictures, and the motion jerked. In a simulation with the festival's loops
// (33 and 11 ms) pictures came every 65 ms +- 29, and at this beat every 55 +- 8, 3 steps each,
// at the same game speed. The loops count without their idle time: with the wait for the retrace
// two loops never take less than 33 ms, and a light scene would stay at one in three.
#define HOST_GFX_THIRD_ENTER_LOW_MS 32.0f
#define HOST_GFX_THIRD_LEAVE_LOW_MS 30.0f
static float sDrawnLoopMs = 16.7f, sUndrawnLoopMs = 16.7f;
static unsigned long sUndrawnLoops;
static bool sDrawOneInThree;
// Further behind, one loop in four is drawn: with one in three, a drawn loop and two undrawn ones
// together over 58 ms (under about 86% of the game's speed) until they are under 52 ms again.
// Honey Bee Kingdom's busiest parts: 38 ms drawn and 12 undrawn, the game at 55-70% of its
// speed (CIA 0.24.4); one in four trades 20 drawn frames a second for 15 there. Until CIA
// 0.24.15 the limits were 71 and 64 ms, which the Comet Observatory never reached after the
// render worker (CIA 0.24.14 log: about 45 ms drawn and 11 undrawn, so 67 ms for three loops,
// the game at 81-85%); one in four should bring it to about 90%.
#define HOST_GFX_FOURTH_ENTER_MS 53.0f
#define HOST_GFX_FOURTH_LEAVE_MS 47.0f
// With 96 MB only when far behind (the 3 loops over 71 ms, under 70% of the game's speed), as a
// picture takes longer there. The Comet Observatory: 67 ms drawn and 15 undrawn, the game at 57%
// with 11.3 pictures a second (CIA 0.25.62 log). One in four should bring it to 67% with 10.1.
#define HOST_GFX_FOURTH_ENTER_LOW_MS 71.0f
#define HOST_GFX_FOURTH_LEAVE_LOW_MS 64.0f
static bool sDrawOneInFour;

void hostGfxLogPacing(void) {
    const unsigned long vblank = hostVBlankCount();
    const unsigned long vblanks = sPacingVBlank == ~0ul ? 0 : vblank - sPacingVBlank;
    hostLog("pacing: %lu loops in %lu retraces (game at %lu%% speed), %lu drawn, %lu late, detail %lu%%, one in three %d (work %lu + %lu ms), one in four %d\n",
            sPacingLoops, vblanks, vblanks != 0 ? sPacingLoops * 100 / vblanks : 0, sPacingDrawn, sPacingLate,
            (unsigned long)(sPerfDetail * 100.0f + 0.5f), sDrawOneInThree, (unsigned long)sDrawnLoopMs, (unsigned long)sUndrawnLoopMs,
            sDrawOneInFour);
    sPacingVBlank = vblank;
    sPacingLoops = sPacingDrawn = sPacingLate = 0;
}

int hostGfxFallingBehind(void) {
    return sDrawOneInThree;
}

static void planNextFrame(void) {
    sPacingLoops++;
    sPacingDrawn += !sSkipFrame;
    sPacingLate += sLoopLate;

    if (sSkipFrame) {
        sUndrawnLoopMs += (sWorkMs - sUndrawnLoopMs) * 0.125f;
        sUndrawnLoops++;
    } else {
        sDrawnLoopMs += (sWorkMs - sDrawnLoopMs) * 0.125f;
        sUndrawnLoops = 0;
    }
    const float twoLoopsMs = sDrawnLoopMs + sUndrawnLoopMs;
    const bool low = OLD3DS_LIGHT_MODE();
    const float enterMs = low ? HOST_GFX_THIRD_ENTER_LOW_MS : HOST_GFX_THIRD_ENTER_MS;
    const float leaveMs = low ? HOST_GFX_THIRD_LEAVE_LOW_MS : HOST_GFX_THIRD_LEAVE_MS;
    sDrawOneInThree = sDrawOneInThree ? twoLoopsMs >= leaveMs : twoLoopsMs > enterMs;
    const float threeLoopsMs = sDrawnLoopMs + 2.0f * sUndrawnLoopMs;
    const float fourthEnterMs = low ? HOST_GFX_FOURTH_ENTER_LOW_MS : HOST_GFX_FOURTH_ENTER_MS;
    const float fourthLeaveMs = low ? HOST_GFX_FOURTH_LEAVE_LOW_MS : HOST_GFX_FOURTH_LEAVE_MS;
    sDrawOneInFour = sDrawOneInThree &&
                     (sDrawOneInFour ? threeLoopsMs >= fourthLeaveMs : threeLoopsMs > fourthEnterMs);
    if (sDrawOneInThree) {
        sNextFrameDrawn = sUndrawnLoops >= (sDrawOneInFour ? 3u : 2u);
    } else {
        // Always one in two: a drawn loop that runs over its retrace makes the next one start
        // late, but the two still fit 2 retraces.
        sNextFrameDrawn = sUndrawnLoops >= 1;
    }
    if (sDrawNextFrame) {
        sNextFrameDrawn = true;  // its views are calculated (GameScene::calcAnim)
    }

    if (sFrameMs > 19.0f) {
        sPerfDetail -= 0.01f;
    } else if (sFrameMs < 17.4f) {
        sPerfDetail += 0.005f;
    }
    sPerfDetail = sPerfDetail < HOST_PERF_DETAIL_MIN ? HOST_PERF_DETAIL_MIN : sPerfDetail > 1.0f ? 1.0f : sPerfDetail;
}

// ##############################################################################################
// # Frame ids                                                                                  #
// #                                                                                            #
// # For texture lifetimes (rvl/jut_texture.cpp): the frame being recorded, and the last one    #
// # the GPU has finished.                                                                      #
// ##############################################################################################
unsigned long hostGfxFrameId(void) {
    return (sInJob ? sDrawnFrame : sGpuFrameEndCount) + 1;
}

unsigned long hostGfxCompletedFrameId(void) {
    return sCompletedFrames;
}

unsigned long hostGfxLinearFree(void) {
    return (unsigned long)linearSpaceFree();
}

// The first count textures released: those the GPU can no longer read (waitForGpu).
static void deletePendingTextures(int count) {
    for (int i = 0; i < count; i++) {
        C3D_TexDelete(sPendingDeletes[i]);
        free(sPendingDeletes[i]);
    }
    sPendingDeleteCount -= count;
    memmove(sPendingDeletes, sPendingDeletes + count,
            sPendingDeleteCount * sizeof(sPendingDeletes[0]));
}

// ##############################################################################################
// # Screenshots                                                                                #
// #                                                                                            #
// # debug.txt shot= and the capture tool: the render target and single textures, as they are   #
// # in memory.                                                                                 #
// ##############################################################################################
// Saves the render target of the last frame (240x400 RGBA8 in the GPU's 8x8 tiled layout) for
// the debug.txt "shot" option. The game's screen is read from the render target rather than
// the display frame buffer, which emulators with a hardware renderer do not keep up to date.
static void saveShot(const char* path) {
    C3D_RenderTarget* target = sTarget;
    u32 size = C3D_CalcColorBufSize(target->frameBuf.width, target->frameBuf.height, GPU_RB_RGBA8);
    GSPGPU_InvalidateDataCache(target->frameBuf.colorBuf, size);
    FILE* file = fopen(path, "wb");
    if (file != NULL) {
        u32 header[4] = {0x48534D53, 0x31544F, target->frameBuf.width, target->frameBuf.height};  // "SMSHOT1"
        fwrite(header, 1, sizeof(header), file);
        fwrite(target->frameBuf.colorBuf, 1, size, file);
        fclose(file);
    }
}

void hostGfxSaveTexture(void* texture, const char* path) {
    C3D_Tex* tex = (C3D_Tex*)texture;
    if (tex == NULL || tex->data == NULL) {
        return;
    }
    GSPGPU_InvalidateDataCache(tex->data, tex->size);
    FILE* file = fopen(path, "wb");
    if (file != NULL) {
        u32 header[4] = {0x58455454, (u32)tex->fmt, tex->width, tex->height};  // "TTEX"
        fwrite(header, 1, sizeof(header), file);
        fwrite(tex->data, 1, tex->size, file);
        fclose(file);
    }
    hostLog("gfx: texture %ux%u saved to %s\n", tex->width, tex->height, path);
}

// ##############################################################################################
// # Beginning a frame                                                                          #
// #                                                                                            #
// # Each frame begins lazily, at its first draw or query. A frame is dropped (its draws thrown #
// # away) when it is not due (pacing), or when the GPU is still busy after                     #
// # GPU_BUSY_TIMEOUT_MS. A frame that begins frees the textures released before it, empties    #
// # the persistent arena if it was full, clears the target and forgets the state last sent:    #
// # the first draw sends it in full.                                                           #
// #                                                                                            #
// # Core 0 waits neither for the GPU to finish the last frame nor for the worker to end it:    #
// # the start is an op too (runFrameBegin), and core 0 goes on with the frame's draws. It      #
// # waits (waitForGpu) where it needs what the last frame's draws read: to write over their    #
// # vertices, free their textures or read the copy of the frame buffer. In the attack on the   #
// # festival both waits, at every start, took 250 ms of every 2350 (CIA 0.25.59 log).          #
// ##############################################################################################
#define GPU_BUSY_TIMEOUT_MS 2000
// The frame's own vertices and indices go after the last frame's when that ended before these
// (most take fewer than 1000 vertices), else from the start.
#define FRAME_FEW_VERTICES 4096
#define FRAME_FEW_INDICES 16384

static bool sStartPending;  // the last start may not have run yet: the GPU may still draw
static u32 sStartOp;
static unsigned long sStartEnds;  // frames ended before it
static int sStartDeletes;         // textures released before it
static u32 sLastTransient[2], sLastIndices[2];  // the last frame's own, from and to
static void recordFrameBegin(void);
static void waitForRun(u32 seq);

// Core 0: until the GPU has finished the last frame.
static void waitForGpu(void) {
    if (!sStartPending) {
        return;
    }
    const unsigned long long start = hostGetTick();
    waitForRun(sStartOp + 1);
    sGpuWaitTicks += hostGetTick() - start;
    sStartPending = false;
    if (sGpuBusyFrames != 0) {
        return;  // it never did
    }
    if (sStartEnds != 0) {
        float gpuMs = C3D_GetDrawingTime();
        sGpuDrawMsSum += gpuMs;
        sGpuDrawMsMax = gpuMs > sGpuDrawMsMax ? gpuMs : sGpuDrawMsMax;
        sGpuDrawSamples++;
    }
    sCompletedFrames = sStartEnds;
    deletePendingTextures(sStartDeletes);
}

void hostGfxWaitForGpu(void) {
    waitForGpu();
}

// Core 0, about to write count of the frame's vertices or indices.
static void beforeWriting(u32 from, u32 count, const u32* last) {
    if (from < last[1] && from + count > last[0]) {
        waitForGpu();
    }
}

static void beginFrame(void) {
    if (sInFrame) {
        return;
    }

    // The game paces itself on the retrace (VIWaitForRetrace), where other game threads run.
    // After a slow frame it renders frames back to back to catch up; the GPU takes one frame
    // per vertical blank, so the extra ones are dropped instead of waited for here.
    const unsigned long vblank = hostVBlankCount();
    const float sinceVBlankMs = (float)(svcGetSystemTick() - hostVBlankTick()) * (1000.0f / SYSCLOCK_ARM11);
    sLoopLate = sinceVBlankMs > HOST_GFX_LATE_MS;
    // A frame planned as undrawn has no view calculation (GameScene::calcAnim): it is not drawn.
    sSkipFrame = hostDebugTurbo() || !sNextFrameDrawn || vblank == sLastFrameVBlank ||
                 (sLastBeginVBlank != ~0ul && vblank - sLastBeginVBlank < HOST_GFX_FRAME_VBLANKS);
    // Submit an initial clear even while the title scene is still loading.
    if (gHostShowcase && sGpuFrameEndCount == 0) {
        sSkipFrame = false;
    }
    if (sShotNextFrame[0] != '\0' && sNextFrameDrawn) {
        // A frame to screenshot is always drawn.
        memcpy(sShotRequested, sShotNextFrame, sizeof(sShotRequested));
        sShotNextFrame[0] = '\0';
        sSkipFrame = hostDebugTurbo();
    }
    if (sDrawNextFrame) {
        // A one-time screen capture is taken in this frame (hostGfxDrawNextFrame).
        sDrawNextFrame = false;
        sSkipFrame = hostDebugTurbo();
    }
    sInFrame = true;
    if (sSkipFrame) {
        return;
    }
    waitForGpu();  // for the start before this one: no more than 2 frames are under way
    sLastBeginVBlank = vblank;
    sNativeDrawsThisFrame = 0;
    sDroppedDrawsThisFrame = 0;
    sNativeBudgetReported = false;
    sLastTransient[0] = sTransientFrom;
    sLastTransient[1] = sTransientUsed;
    sTransientFrom = sTransientUsed = sTransientUsed < FRAME_FEW_VERTICES ? sTransientUsed : 0;
    sLastIndices[0] = sIndicesFrom;
    sLastIndices[1] = sIndexCount;
    sIndicesFrom = sIndexCount = sIndexCount < FRAME_FEW_INDICES ? sIndexCount : 0;
    sStartEnds = sGpuFrameEndCount;
    sStartDeletes = sPendingDeleteCount;
    recordFrameBegin();
    sArenaFrame++;
    sWindowsLeft = false;
    if (sArenaResetPending) {
        // Once the GPU has finished the last frame the cached vertices can go.
        waitForGpu();
        sArenaResetPending = false;
        for (u32 w = 0; w < ARENA_MAX_WINDOWS; w++) {
            sWindows[w].bytes = sWindows[w].epoch = 0;
        }
        sArenaEpoch++;
    }
}

// ##############################################################################################
// # Texture combiners                                                                          #
// #                                                                                            #
// # The draw's combiner stages, sent only when they differ from the last draw's. GX's          #
// # destination alpha (the alpha written to the frame buffer is a constant) becomes one more   #
// # stage that replaces the alpha with it.                                                     #
// ##############################################################################################
// The stages past stageCount are whatever they were (rvlNativeDrawSubmit does not copy them).
static bool isSameState(const HostGfxState* pOne, const HostGfxState* pTwo) {
    const size_t used = offsetof(HostGfxState, stages) + pOne->stageCount * sizeof(HostGfxStage);
    return memcmp(pOne, pTwo, used) == 0 &&
           memcmp(pOne->scissor, pTwo->scissor,
                  sizeof(HostGfxState) - offsetof(HostGfxState, scissor)) == 0;
}

static u32 effectiveStageCount(const HostGfxState* pState) {
    u32 count = pState->stageCount;
    if (pState->dstAlphaEnable && count < HOST_GFX_STAGES) {
        count++;
    }
    return count;
}

static HostGfxStage effectiveStage(const HostGfxState* pState, u32 index) {
    HostGfxStage stage = {};
    if (index < pState->stageCount) {
        stage = pState->stages[index];
    } else {
        stage.colorSrc[0] = GPU_PREVIOUS;
        stage.colorSrc[1] = stage.colorSrc[2] = GPU_PREVIOUS;
        stage.colorFunc = GPU_REPLACE;
        stage.alphaSrc[0] = GPU_CONSTANT;
        stage.alphaSrc[1] = stage.alphaSrc[2] = GPU_CONSTANT;
        stage.alphaFunc = GPU_REPLACE;
    }

    if (pState->dstAlphaEnable && index == effectiveStageCount(pState) - 1) {
        stage.alphaSrc[0] = stage.alphaSrc[1] = stage.alphaSrc[2] = GPU_CONSTANT;
        stage.alphaOp[0] = stage.alphaOp[1] = stage.alphaOp[2] = 0;
        stage.alphaFunc = GPU_REPLACE;
        stage.alphaScale = GPU_TEVSCALE_1;
        stage.constant = (stage.constant & 0x00FFFFFF) | ((u32)pState->dstAlpha << 24);
    }
    return stage;
}

// The frame cleared again to its own clear colour, as at its start (beginFrame): after a copy
// made before the scene draws, like GXCopyTex's clear after the Wii's copy.
void hostGfxClearAgain(void) {
    hostGfxClearFrame(sBlackScreen ? 0x000000FF : sClearColor);
}

void hostGfxClearFrame(unsigned long clearColor) {
    const bool begins = !sInFrame;
    beginFrame();
    if (sSkipFrame) {
        return;
    }
    // The game clears at the start of every picture, and the start does it already
    // (runFrameBegin). To clear again here core 0 had to finish the last picture itself: a
    // quarter of its draws and the 8 ms of the GPU (Old 3DS, CIA 0.25.68 log).
    if (begins && clearColor == (sBlackScreen ? 0x000000FF : sClearColor)) {
        return;
    }
    renderIdle();
    if (!sFrameLost) {
        C3D_RenderTargetClear(sTarget, C3D_CLEAR_ALL, clearColor, 0);
    }
}

static void applyStages(const HostGfxState* pState) {
    // Most draws repeat the last draw's combiners: nothing to compare stage by stage.
    const bool sameStages = sLastStateValid && pState->stageCount == sLastState.stageCount &&
                            pState->dstAlphaEnable == sLastState.dstAlphaEnable &&
                            (!pState->dstAlphaEnable || pState->dstAlpha == sLastState.dstAlpha) &&
                            memcmp(pState->stages, sLastState.stages, pState->stageCount * sizeof(HostGfxStage)) == 0;
    u32 count = sameStages ? 0 : effectiveStageCount(pState);
    u32 previousCount = sLastStateValid ? effectiveStageCount(&sLastState) : 0;
    for (int i = 0; i < HOST_GFX_STAGES && !sameStages; i++) {
        bool used = (u32)i < count;
        bool wasUsed = sLastStateValid && (u32)i < previousCount;
        HostGfxStage stage = {0};
        HostGfxStage previous = {0};
        if (used) {
            stage = effectiveStage(pState, i);
        }
        if (wasUsed) {
            previous = effectiveStage(&sLastState, i);
        }
        if (sLastStateValid && used == wasUsed && (!used || memcmp(&stage, &previous, sizeof(HostGfxStage)) == 0)) {
            continue;
        }

        C3D_TexEnv* env = C3D_GetTexEnv(i);
        C3D_TexEnvInit(env);
        if (!used) {
            continue;  // passes the previous stage through
        }
        C3D_TexEnvSrc(env, C3D_RGB, stage.colorSrc[0], stage.colorSrc[1], stage.colorSrc[2]);
        C3D_TexEnvSrc(env, C3D_Alpha, stage.alphaSrc[0], stage.alphaSrc[1], stage.alphaSrc[2]);
        C3D_TexEnvOpRgb(env, stage.colorOp[0], stage.colorOp[1], stage.colorOp[2]);
        C3D_TexEnvOpAlpha(env, stage.alphaOp[0], stage.alphaOp[1], stage.alphaOp[2]);
        C3D_TexEnvFunc(env, C3D_RGB, stage.colorFunc);
        C3D_TexEnvFunc(env, C3D_Alpha, stage.alphaFunc);
        C3D_TexEnvScale(env, C3D_RGB, stage.colorScale);
        C3D_TexEnvScale(env, C3D_Alpha, stage.alphaScale);
        C3D_TexEnvColor(env, stage.constant);
    }

    // Stages that save their result in the combiner buffer (a material reading a stage's input
    // after its first combiner, mat.py); the buffer starts each draw at 0.5 (hostGfxInit).
    static unsigned char sBufferRgb, sBufferAlpha;
    if (pState->bufferUpdateRgb != sBufferRgb || pState->bufferUpdateAlpha != sBufferAlpha) {
        sBufferRgb = pState->bufferUpdateRgb;
        sBufferAlpha = pState->bufferUpdateAlpha;
        C3D_TexEnvBufUpdate(C3D_RGB, sBufferRgb);
        C3D_TexEnvBufUpdate(C3D_Alpha, sBufferAlpha);
    }
}

// ##############################################################################################
// # Fog                                                                                        #
// #                                                                                            #
// # The Wii's fog registers (BP 0xEE-0xF2) carry the parameters of a curve of the depth; the   #
// # PICA takes a table of 128 steps from far to near (C3D_FogLut). The table is computed from  #
// # the Wii's formula, for each of its curves, and the last few are cached: materials with     #
// # different fog alternate within a frame.                                                    #
// ##############################################################################################
static float decodeFogFloat(unsigned int value) {
    u32 bits = ((value & 0x7FF) << 12) | (((value >> 11) & 0xFF) << 23) | (((value >> 19) & 1) << 31);
    float decoded;
    memcpy(&decoded, &bits, sizeof(decoded));
    return decoded;
}

static void applyFog(const HostGfxState* pState) {
    u32 fogMode = (pState->fogParamC >> 21) & 7;
    bool orthographic = (pState->fogParamC >> 20) & 1;
    u32 shift = pState->fogParamShift & 0x1F;

    // GX fog curves (fsel): 2 linear, 4 exp, 5 exp2, 6 reverse exp, 7 reverse exp2, perspective
    // or orthographic. 0, 1 and 3 are no fog.
    if (fogMode < 2 || fogMode == 3 || (!orthographic && shift == 0)) {
        C3D_FogGasMode(GPU_NO_FOG, GPU_PLAIN_DENSITY, false);
        C3D_FogLutBind(NULL);
        return;
    }

    u32 color = ((pState->fogColor >> 16) & 0xFF) | (pState->fogColor & 0xFF00) | ((pState->fogColor & 0xFF) << 16);
    for (u32 i = 0; i < FOG_CACHE_SIZE; i++) {
        if (sFogCache[i].valid && sFogCache[i].a == pState->fogParamA && sFogCache[i].b == pState->fogParamB &&
            sFogCache[i].shift == pState->fogParamShift && sFogCache[i].c == pState->fogParamC) {
            C3D_FogLutBind(&sFogCache[i].lut);
            C3D_FogColor(color);
            C3D_FogGasMode(GPU_FOG, GPU_PLAIN_DENSITY, false);
            return;
        }
    }

    float a = orthographic ? decodeFogFloat(pState->fogParamA) : ldexpf(decodeFogFloat(pState->fogParamA), shift);
    float b = orthographic ? 0.0f : ldexpf((float)(pState->fogParamB & 0xFFFFFF) / 8388638.0f, (int)shift - 1);
    float c = decodeFogFloat(pState->fogParamC);
    if (!isfinite(a) || !isfinite(b) || !isfinite(c)) {
        C3D_FogGasMode(GPU_NO_FOG, GPU_PLAIN_DENSITY, false);
        C3D_FogLutBind(NULL);
        return;
    }

    for (u32 i = 0; i <= 128; i++) {
        // Citro3D's fog LUT input runs from far (0) to near (1); Wii perspective depth does
        // the reverse. GXPixel.c encodes f = A / (B - z) - C, the amount of fog to apply.
        // Orthographic fog is linear in depth: ze = A z (the Wii hardware, as Dolphin's).
        float picaDepth = (float)i / 128.0f;
        float wiiDepth = 1.0f - picaDepth;
        float fog;
        if (orthographic) {
            fog = a * wiiDepth - c;
        } else {
            float denominator = b - wiiDepth;
            fog = denominator == 0.0f ? (a > 0.0f ? 1.0f : 0.0f) : a / denominator - c;
        }
        if (!isfinite(fog)) {
            fog = fog > 0.0f ? 1.0f : 0.0f;
        }
        if (fog < 0.0f) {
            fog = 0.0f;
        } else if (fog > 1.0f) {
            fog = 1.0f;
        }
        switch (fogMode) {
        case 4: fog = 1.0f - exp2f(-8.0f * fog); break;
        case 5: fog = 1.0f - exp2f(-8.0f * fog * fog); break;
        case 6: fog = exp2f(-8.0f * (1.0f - fog)); break;
        case 7: fog = exp2f(-8.0f * (1.0f - fog) * (1.0f - fog)); break;
        default: break;
        }
        sFogLutValues[i] = 1.0f - fog;  // PICA's fog LUT stores the unfogged fraction.
    }
    for (u32 i = 0; i < 128; i++) {
        sFogLutData[i] = sFogLutValues[i];
        sFogLutData[i + 128] = sFogLutValues[i + 1] - sFogLutValues[i];
    }
    // Citro3D copies a bound LUT into the command list, so a slot can be rebuilt at once.
    u32 slot = sFogCacheNext;
    sFogCacheNext = (sFogCacheNext + 1) % FOG_CACHE_SIZE;
    sFogCache[slot].valid = true;
    sFogCache[slot].a = pState->fogParamA;
    sFogCache[slot].b = pState->fogParamB;
    sFogCache[slot].shift = pState->fogParamShift;
    sFogCache[slot].c = pState->fogParamC;
    FogLut_FromArray(&sFogCache[slot].lut, sFogLutData);
    C3D_FogLutBind(&sFogCache[slot].lut);
    sFogLutBuilds++;
    C3D_FogColor(color);
    C3D_FogGasMode(GPU_FOG, GPU_PLAIN_DENSITY, false);
}

// ##############################################################################################
// # Issuing draws, and merging them                                                            #
// #                                                                                            #
// # A triangle list waits as the pending draw; the next one with the same state, transform and #
// # window extends it, and anything else sends it first (flushPendingDraw). Most of the game's #
// # small CPU-made draws thus reach the GPU as one draw call.                                  #
// ##############################################################################################
// Draws are indexed triangle lists into the vertex arena; consecutive triangle lists with the
// same state, transform and arena window are sent as one draw call. The pending draw is
// issued when anything changes.
static bool sPendingDraw;

unsigned long long hostGfxTakeGpuWait(void) {
    unsigned long long ticks = sGpuWaitTicks;
    sGpuWaitTicks = 0;
    return ticks;
}

void hostGfxTakeGpuTime(float* pAverage, float* pMax) {
    *pAverage = sGpuDrawSamples != 0 ? sGpuDrawMsSum / (float)sGpuDrawSamples : 0.0f;
    *pMax = sGpuDrawMsMax;
    sGpuDrawMsSum = sGpuDrawMsMax = 0.0f;
    sGpuDrawSamples = 0;
}
static u32 sPendingFirstIndex, sPendingIndexCount;
static unsigned long sDiagnosticDrawInputCount;

static u32 diagnosticFloatBits(const float* value) {
    u32 bits;
    memcpy(&bits, value, sizeof(bits));
    return bits;
}

static const u32* sDrawnList;  // the command list Citro3D's own C3D_DrawElements drew in
static u32 sBufferBase;        // where its indices count from
void hostGpuDrawElements(int primitive, u32 count, u32 place);  // gpu_commands.c

static void drawElements(GPU_Primitive_t primitive, u32 count, const u16* indices) {
    if (SMG_DIAG_FIRST_DRAW_ONLY && sFrameNumber == 1 && sDiagnosticDrawInputCount++ == 0) {
        C3D_BufInfo* info = C3D_GetBufInfo();
        u32 indexPhys = osConvertVirtToPhys(indices);
        const bool bound = sBoundWindow >= 0 && sBoundWindow <= ARENA_TRANSIENT_WINDOW;
        u32 vertexPhys = bound ? osConvertVirtToPhys(sWindows[sBoundWindow].base) : 0;
        hostLog("gfx: first draw inputs primitive %d count %lu window %d index %p phys %08lx base %08lx offset %08lx vertex %p phys %08lx stride %lu\n",
                (int)primitive, (unsigned long)count, sBoundWindow, indices, (unsigned long)indexPhys,
                info ? (unsigned long)info->base_paddr : 0, info ? (unsigned long)info->buffers[0].offset : 0,
                bound ? (void*)sWindows[sBoundWindow].base : NULL, (unsigned long)vertexPhys,
                bound ? (unsigned long)sWindows[sBoundWindow].stride : 0ul);
        u32 n = count < 12 ? count : 12;
        for (u32 i = 0; i < n; i++) {
            u16 index = indices[i];
            if (!bound) {
                hostLog("gfx: first draw index %lu = %u (no bound arena window)\n", (unsigned long)i, index);
                continue;
            }
            HostGfxModelVertex whole;
            hostGfxArenaReadVertex((unsigned long)sBoundWindow * ARENA_WINDOW + index, &whole);
            const HostGfxModelVertex* v = &whole;
            hostLog("gfx: first draw index %lu = %u vertex %08lx %08lx %08lx normal %08lx %08lx %08lx rgba %02x%02x%02x%02x matrix %u texrow %u,%u,%u tex0 %08lx %08lx %08lx\n",
                    (unsigned long)i, index, (unsigned long)diagnosticFloatBits(&v->x), (unsigned long)diagnosticFloatBits(&v->y),
                    (unsigned long)diagnosticFloatBits(&v->z), (unsigned long)diagnosticFloatBits(&v->nx),
                    (unsigned long)diagnosticFloatBits(&v->ny), (unsigned long)diagnosticFloatBits(&v->nz), v->rgba[0],
                    v->rgba[1], v->rgba[2], v->rgba[3], v->matrix, v->texRow[0], v->texRow[1], v->texRow[2],
                    (unsigned long)diagnosticFloatBits(&v->tex[0][0]), (unsigned long)diagnosticFloatBits(&v->tex[0][1]),
                    (unsigned long)diagnosticFloatBits(&v->tex[0][2]));
        }
    }
    if (STALL_DRAW_DIAG && !sStallReported && sDrawRecordCount < DIAG_RECORDS && sBoundWindow >= 0 && sBoundWindow <= ARENA_TRANSIENT_WINDOW) {
        DrawRecord* r = &sDrawRecords[sDrawRecordCount++];
        memset(r, 0, sizeof(*r));
        r->cmd = (u32)(gpuCmdBuf + gpuCmdBufOffset);  // virtual, as the GX queue entries hold it
        r->count = (u16)(count < 0xFFFF ? count : 0xFFFF);
        r->window = (u16)sBoundWindow;
        r->indices = indices;
        r->cpu = sMode == MODE_PRETRANSFORMED;
        r->primitive = (u8)(primitive >> 8);
        r->minIndex = 0xFFFF;
        r->minW = 1.0e30f;
        for (u32 i = 0; i < count; i++) {
            u16 index = indices[i];
            r->minIndex = index < r->minIndex ? index : r->minIndex;
            r->maxIndex = index > r->maxIndex ? index : r->maxIndex;
        }
        for (u32 index = r->minIndex; index <= r->maxIndex && r->minIndex <= r->maxIndex; index++) {
            HostGfxModelVertex whole;
            hostGfxArenaReadVertex((unsigned long)sBoundWindow * ARENA_WINDOW + index, &whole);
            const HostGfxModelVertex* v = &whole;
            if (!isfinite(v->x) || !isfinite(v->y) || !isfinite(v->z) || (sMode == MODE_PRETRANSFORMED && !isfinite(v->nx))) {
                r->bad++;
                continue;
            }
            if (sMode == MODE_PRETRANSFORMED) {
                float w = v->nx;
                r->minW = w < r->minW ? w : r->minW;
                float a = fabsf(v->x) > fabsf(v->y) ? fabsf(v->x) : fabsf(v->y);
                float ratio = w > 0.0f ? a / w : 4.0e9f;
                r->maxRatio = ratio > r->maxRatio ? ratio : r->maxRatio;
            } else {
                float a = fabsf(v->x) > fabsf(v->y) ? fabsf(v->x) : fabsf(v->y);
                a = fabsf(v->z) > a ? fabsf(v->z) : a;
                r->maxAbs = a > r->maxAbs ? a : r->maxAbs;
            }
        }
        sDrawsSinceSplit++;
    }
    if (sDrawnList != gpuCmdBuf) {  // the first of this list
        sDrawnList = gpuCmdBuf;
        sBufferBase = C3D_GetBufInfo()->base_paddr;  // marks them to be sent, as all is then
        C3D_DrawElements(primitive, count, C3D_UNSIGNED_SHORT, indices);
    } else {
        hostGpuDrawElements(primitive, count, osConvertVirtToPhys(indices) - sBufferBase);
    }
}

static void flushPendingDraw(void) {
    if (sPendingDraw) {
        if (!sBlackScreen) {
            drawElements(GPU_TRIANGLES, sPendingIndexCount, &sIndices[sPendingFirstIndex]);
        }
        sPendingDraw = false;
    }
}

void hostGfxSetBlack(int black) {
    if (sBlackScreen == (black != 0)) {
        return;
    }
    renderIdle();  // the worker's merged draw reads it
    sBlackScreen = black != 0;
}

static void recordStencilAmbient(const StencilState* s);

void hostGfxSetStencilAmbient(int enable, int func, int ref, int mask, int writeMask, int fail, int zfail, int zpass) {
    StencilState s = {0};
    if (enable) {
        s.enable = 1;
        s.func = (unsigned char)func;
        s.ref = (unsigned char)ref;
        s.mask = (unsigned char)mask;
        s.writeMask = (unsigned char)writeMask;
        s.fail = (unsigned char)fail;
        s.zfail = (unsigned char)zfail;
        s.zpass = (unsigned char)zpass;
    }
    recordStencilAmbient(&s);  // in order with the draws (the render worker)
}

// The worker's side.
static void setStencilAmbient(const StencilState* s) {
    if (memcmp(s, &sStencilAmbient, sizeof(*s)) != 0) {
        flushPendingDraw();  // a merged draw keeps the stencil it began with
        sStencilAmbient = *s;
    }
}

// ##############################################################################################
// # Vertex arena                                                                               #
// #                                                                                            #
// # Allocating arena vertices and indices. Persistent ones take a window (The pieces of the    #
// # kept models): when none has room and none is idle, the request fails and the arena is      #
// # emptied at the next frame's start (the caller uploads again then).                         #
// # Transient vertices fail while the frame is dropped: the GPU may still read the last        #
// # frame's.                                                                                   #
// ##############################################################################################
// The vertex buffer of an arena window. inputSwap (HostGfxTransform) sends the texture inputs of
// unit 1 or 2 to the shader's unit 0 input and unit 0's to theirs: the buffer's components 4-6
// (tex[0..2]) go to attributes v4-v6 in another order, all three being float x 3.
static int sBoundSwap;

static void bindWindow(int window, int swap) {
    if (window == sBoundWindow && swap == sBoundSwap) {
        return;
    }
    flushPendingDraw();
    static const u64 kOrders[3] = {0x6543210, 0x6453210, 0x4563210};
    const int order = swap >= 0 && swap < 3 ? swap : 0;
    const ArenaWindow* w = &sWindows[window >= 0 && window <= ARENA_TRANSIENT_WINDOW ? window : ARENA_TRANSIENT_WINDOW];
    const bool compact = w->stride != sizeof(HostGfxModelVertex);
    // The attribute layout: whole vertices, or compact ones with units 1 and 2 fixed. Set again,
    // with the fixed values, after a split or a frame start (sBoundWindow -1).
    const int layout = compact ? 1 + order : 0;
    if (layout != sBoundLayout || sBoundWindow < 0) {
        *C3D_GetAttrInfo() = compact ? sAttrCompact[order] : sAttrWhole;
        if (compact) {
            C3D_FixedAttribSet(5, 0.0f, 0.0f, 1.0f, 1.0f);
            C3D_FixedAttribSet(6, 0.0f, 0.0f, 1.0f, 1.0f);
        }
        sBoundLayout = layout;
    }
    C3D_BufInfo* buf = C3D_GetBufInfo();
    BufInfo_Init(buf);
    if (compact) {
        BufInfo_Add(buf, w->base, HOST_GFX_COMPACT_VERTEX, 5, 0x43210);
    } else {
        BufInfo_Add(buf, w->base, sizeof(HostGfxModelVertex), 7, kOrders[order]);
    }
    sBoundWindow = window;
    sBoundSwap = swap;
}

// A new window over pieces in a row with room for bytes, or NULL.
static ArenaWindow* cutWindow(u32 bytes, u32 stride) {
    const u32 wanted = (bytes + ARENA_PIECE - 1) / ARENA_PIECE;
    for (u32 p = 0; p + wanted <= sArenaPieces;) {
        if (sWindows[p].bytes != 0) {
            p += sWindows[p].bytes / ARENA_PIECE;
            continue;
        }
        u32 free = 1;
        while (free < wanted && sWindows[p + free].bytes == 0) {
            free++;
        }
        if (free < wanted) {
            p += free;
            continue;
        }
        // Its number's low byte is no other window's: native_clip.cpp finds grids by it.
        for (u32 w = 0; w < sArenaPieces; w++) {
            if (w == 0) {
                sLastEpoch++;
            }
            if (sLastEpoch == 0 || ((sWindows[w].epoch ^ sLastEpoch) & 0xFF) == 0) {
                w = ~0u;  // from the start again with the next number
            }
        }
        sWindows[p] = (ArenaWindow){sArenaPool + p * ARENA_PIECE, 0, stride,
                                    wanted * ARENA_PIECE, 0, sLastEpoch, sArenaFrame};
        return &sWindows[p];
    }
    return NULL;
}

// Gives back the pieces of the window drawn longest ago. False when all were drawn lately.
static bool freeIdleWindow(void) {
    ArenaWindow* oldest = NULL;
    for (u32 w = 0; w < sArenaPieces; w++) {
        if (sWindows[w].bytes != 0 && sArenaFrame - sWindows[w].lastDrawn > ARENA_IDLE_FRAMES &&
            (oldest == NULL ||
             sArenaFrame - sWindows[w].lastDrawn > sArenaFrame - oldest->lastDrawn)) {
            oldest = &sWindows[w];
        }
    }
    if (oldest != NULL) {
        oldest->bytes = oldest->epoch = 0;
        sWindowsFreed++;
        sWindowsLeft = true;
    }
    return oldest != NULL;
}

unsigned long hostGfxArenaAllocKept(unsigned long count, unsigned long indexCount, int compact,
                                    unsigned char** ppOut, unsigned short** ppIndices) {
    beginFrame();
    const u32 stride = compact ? HOST_GFX_COMPACT_VERTEX : sizeof(HostGfxModelVertex);
    const u32 indexBytes = (indexCount * sizeof(u16) + 3) & ~3u;
    const u32 bytes = count * stride + indexBytes;
    if (count == 0 || count > ARENA_WINDOW || indexCount > sArenaPieces * ARENA_PIECE / 2 ||
        bytes > sArenaPieces * ARENA_PIECE) {
        return HOST_GFX_NO_ARENA;
    }
    ArenaWindow* win = NULL;
    for (u32 w = 0; w < sArenaPieces && win == NULL; w++) {
        ArenaWindow* open = &sWindows[w];
        if (open->bytes != 0 && open->stride == stride && open->used + count <= ARENA_WINDOW &&
            open->used * stride + open->indexBytes + bytes <= open->bytes) {
            win = open;
        }
    }
    while (win == NULL && (win = cutWindow(bytes, stride)) == NULL) {
        if (!freeIdleWindow()) {
            // Emptied at the start of the next drawn frame (the GPU has finished with it then).
            sArenaEmptied += !sArenaResetPending;
            sArenaResetPending = true;
            return HOST_GFX_NO_ARENA;
        }
    }
    const u32 first = win->used;
    win->used += count;
    win->indexBytes += indexBytes;
    win->lastDrawn = sArenaFrame;
    *ppOut = win->base + first * stride;
    *ppIndices = (u16*)(win->base + win->bytes - win->indexBytes);
    const u32 lo = (u32)(*ppOut - sArenaPool), hi = lo + count * stride;
    sPersistentDirtyLo = lo < sPersistentDirtyLo ? lo : sPersistentDirtyLo;
    sPersistentDirtyHi = hi > sPersistentDirtyHi ? hi : sPersistentDirtyHi;
    const u32 from = (u32)((u8*)*ppIndices - sArenaPool), to = from + indexBytes;
    sPersistentIndexDirtyLo = from < sPersistentIndexDirtyLo ? from : sPersistentIndexDirtyLo;
    sPersistentIndexDirtyHi = to > sPersistentIndexDirtyHi ? to : sPersistentIndexDirtyHi;
    return (unsigned long)(win - sWindows) * ARENA_WINDOW + first;
}

unsigned long hostGfxArenaAlloc(unsigned long count, int kind, HostGfxModelVertex** ppOut) {
    if (!sInJob) {
        beginFrame();  // on core 0 only: a native job runs inside a frame core 0 began
    }
    if (count == 0 || count > ARENA_WINDOW) {
        return HOST_GFX_NO_ARENA;
    }
    unsigned long first;
    if (sInJob) {
        // A native job's, on the render worker.
        // (No sSkipFrame here: the job was taken in a drawn frame, and sSkipFrame is core 0's.)
        const bool keep = kind == HOST_GFX_ARENA_KEEP;
        if (sJobKeptUsed + sJobTransientUsed + count > ARENA_JOB_TRANSIENT) {
            sJobKeptFull = true;
            return HOST_GFX_NO_ARENA;
        }
        const u32 at = ARENA_TRANSIENT +
                       (keep ? sJobKeptUsed : ARENA_JOB_TRANSIENT - sJobTransientUsed - count);
        *(keep ? &sJobKeptUsed : &sJobTransientUsed) += count;
        *ppOut = &sArena[at];
        return (unsigned long)ARENA_TRANSIENT_WINDOW * ARENA_WINDOW + at;
    }
    // This frame's vertices: nothing while the frame is dropped (the GPU may still read the
    // previous frame's).
    const u32 limit = ARENA_TRANSIENT -
                      (kind == HOST_GFX_ARENA_MODEL_FRAME ? ARENA_2D_RESERVE : 0);
    if (sSkipFrame || sTransientUsed + count > limit) {
        if (!sSkipFrame) {
            static int sReports;
            if (sReports < 3) {
                sReports++;
                hostLog("gfx: transient vertices full (frame %lu)\n", sFrameNumber);
            }
        }
        return HOST_GFX_NO_ARENA;
    }
    beforeWriting(sTransientUsed, count, sLastTransient);
    *ppOut = &sArena[sTransientUsed];
    first = (unsigned long)ARENA_TRANSIENT_WINDOW * ARENA_WINDOW + sTransientUsed;
    sTransientUsed += count;
    return first;
}

unsigned short* hostGfxIndexAllocTransient(unsigned long count) {
    // A merged draw grows only over indices right after its own (beginDraw compares the draw's
    // place in sIndices), so indices taken here in between end the merge: no flush needed, and
    // the pending draw is the render worker's anyway.
    if (sInJob) {
        if (count == 0 || jobIndexBase() + sJobIndexUsed + count > sIndexBufferSize) {
            return NULL;
        }
        u16* first = &sIndices[jobIndexBase() + sJobIndexUsed];
        sJobIndexUsed += count;
        return first;
    }
    if (count == 0 || sIndexCount + count > jobIndexBase()) {
        return NULL;
    }
    beforeWriting(sIndexCount, count, sLastIndices);
    u16* first = &sIndices[sIndexCount];
    sIndexCount += count;
    return first;
}

const unsigned char* hostGfxArenaBytes(unsigned long index, unsigned long* pStride) {
    const unsigned long window = index / ARENA_WINDOW;
    const ArenaWindow* w = &sWindows[window <= ARENA_TRANSIENT_WINDOW ? window : ARENA_TRANSIENT_WINDOW];
    *pStride = w->stride;
    return w->base + (index % ARENA_WINDOW) * w->stride;
}

void hostGfxArenaReadVertex(unsigned long index, HostGfxModelVertex* pOut) {
    unsigned long stride;
    const unsigned char* bytes = hostGfxArenaBytes(index, &stride);
    memcpy(pOut, bytes, stride);
    for (u32 u = stride == sizeof(HostGfxModelVertex) ? 3u : 1u; u < 3; u++) {
        pOut->tex[u][0] = pOut->tex[u][1] = 0.0f;
        pOut->tex[u][2] = 1.0f;
    }
}

int hostGfxArenaIsKept(unsigned long index) {
    return index / ARENA_WINDOW != ARENA_TRANSIENT_WINDOW;
}

unsigned long hostGfxJobVertexEpoch(void) {
    return sJobKeptEpoch;
}

unsigned long hostGfxArenaEpochOf(unsigned long index) {
    return sWindows[index / ARENA_WINDOW].epoch;
}

int hostGfxArenaHolds(unsigned long index, unsigned long epoch) {
    // The frame's start may empty the persistent arena: vertices found before it would be drawn
    // while this frame overwrites them.
    beginFrame();
    return epoch != 0 && sWindows[index / ARENA_WINDOW].epoch == epoch;
}

int hostGfxArenaUse(unsigned long index, unsigned long epoch) {
    if (!hostGfxArenaHolds(index, epoch)) {
        return 0;
    }
    sWindows[index / ARENA_WINDOW].lastDrawn = sArenaFrame;
    return 1;
}

unsigned long hostGfxArenaFreed(void) {
    return sWindowsFreed;
}

void hostGfxArenaReset(void) {
    sArenaResetPending = true;
}

unsigned long hostGfxArenaEpoch(void) {
    beginFrame();  // which may empty it
    return sArenaEpoch;
}

// ##############################################################################################
// # Cache writeback                                                                            #
// #                                                                                            #
// # The GPU reads memory, not the CPU's cache: everything written since the last writeback is  #
// # flushed before the GPU can read it (before each early start of the GPU, copies and the     #
// # frame end).                                                                                #
// ##############################################################################################
// Writes the cache back for one piece of memory. The kernel does it at once. GSPGPU_FlushDataCache
// asks another process on the second core, which first waits for the sound's turn there, and the
// game waits with it, 5 or 6 times a picture. A homebrew launcher's title may not have the call.
static void writeBack(const void* from, u32 bytes) {
    if (envIsHomebrew()) {
        GSPGPU_FlushDataCache(from, bytes);
    } else {
        svcFlushProcessDataCache(CUR_PROCESS_HANDLE, (u32)from, bytes);
    }
}

// Writes the CPU's data cache back for everything the GPU reads that changed since the last
// time: new arena vertices and this frame's indices.
static void flushWrittenData(void) {
    if (sFlushVertexHi > sFlushVertexLo) {
        writeBack(sArenaPool + sFlushVertexLo, sFlushVertexHi - sFlushVertexLo);
    }
    sFlushVertexLo = ~0u;
    sFlushVertexHi = 0;
    if (sFlushIndexHi > sFlushIndexLo) {
        writeBack(sArenaPool + sFlushIndexLo, sFlushIndexHi - sFlushIndexLo);
    }
    sFlushIndexLo = ~0u;
    sFlushIndexHi = 0;
    if (sTransientPublished > sTransientFlushed) {
        writeBack(&sArena[sTransientFlushed], (sTransientPublished - sTransientFlushed) * sizeof(HostGfxModelVertex));
        sTransientFlushed = sTransientPublished;
    }
    if (sIndicesPublished > sIndicesFlushed) {
        writeBack(&sIndices[sIndicesFlushed], (sIndicesPublished - sIndicesFlushed) * sizeof(u16));
        sIndicesFlushed = sIndicesPublished;
    }
    // The native jobs' own (written on this core, or on core 0 with the worker idle).
    if (sJobTransientUsed > sJobTransientFlushed) {
        writeBack(&sArena[ARENA_TRANSIENT_ALL - sJobTransientUsed],
                              (sJobTransientUsed - sJobTransientFlushed) * sizeof(HostGfxModelVertex));
        sJobTransientFlushed = sJobTransientUsed;
    }
    if (sJobKeptUsed > sJobKeptFlushed) {
        writeBack(&sArena[ARENA_TRANSIENT + sJobKeptFlushed],
                              (sJobKeptUsed - sJobKeptFlushed) * sizeof(HostGfxModelVertex));
        sJobKeptFlushed = sJobKeptUsed;
    }
    if (sJobIndexUsed > sJobIndexFlushed) {
        writeBack(&sIndices[jobIndexBase() + sJobIndexFlushed], (sJobIndexUsed - sJobIndexFlushed) * sizeof(u16));
        sJobIndexFlushed = sJobIndexUsed;
    }
}

// What core 0 wrote since the last draw it handed over, for the writeback: the persistent
// vertex and index ranges, and how far the frame's vertices and indices go.
typedef struct {
    u32 vertexLo, vertexHi, indexLo, indexHi;
    u32 transient, indices;
} WrittenData;

// Core 0: takes what it wrote since the last time.
static void takeWritten(WrittenData* w) {
    w->vertexLo = sPersistentDirtyLo;
    w->vertexHi = sPersistentDirtyHi;
    w->indexLo = sPersistentIndexDirtyLo;
    w->indexHi = sPersistentIndexDirtyHi;
    sPersistentDirtyLo = sPersistentIndexDirtyLo = ~0u;
    sPersistentDirtyHi = sPersistentIndexDirtyHi = 0;
    w->transient = sTransientUsed;
    w->indices = sIndexCount;
}

// The writeback's side (the worker, or core 0 with the worker idle): adds it to what to flush.
static void addWritten(const WrittenData* w) {
    sFlushVertexLo = w->vertexLo < sFlushVertexLo ? w->vertexLo : sFlushVertexLo;
    sFlushVertexHi = w->vertexHi > sFlushVertexHi ? w->vertexHi : sFlushVertexHi;
    sFlushIndexLo = w->indexLo < sFlushIndexLo ? w->indexLo : sFlushIndexLo;
    sFlushIndexHi = w->indexHi > sFlushIndexHi ? w->indexHi : sFlushIndexHi;
    sTransientPublished = w->transient;
    sIndicesPublished = w->indices;
}

// Core 0, with the worker idle (renderIdle): everything written so far becomes flushable.
static void publishWritten(void) {
    WrittenData w;
    takeWritten(&w);
    addWritten(&w);
}

// ##############################################################################################
// # Starting the GPU during the frame                                                          #
// #                                                                                            #
// # So that the GPU draws while the CPU is still recording the frame (details below). After    #
// # each split the GPU state is sent again in full.                                            #
// ##############################################################################################
// citro3d runs a frame's command lists only from C3D_FrameEnd: the GPU (about 31 ms a frame in
// Good Egg) started after the whole draw phase, and the next frame waited for it in
// C3D_FrameBegin. Every GPU_KICK_MS of drawing the commands so far are sent and the queue runs,
// so the GPU draws while the CPU still fills the frame. Once the queue runs, a list starts
// before C3D_FrameEnd flushes the linear heap: every split sends its list flushed
// (GX_CMDLIST_FLUSH), after the vertices and indices (flushWrittenData).
#define GPU_KICK_MS 2
// With the 96 MB of an Old 3DS: every 16 ms. Its GPU drew 3-10 ms of a festival frame the CPU
// took about 95 ms over, yet the frame had about 75 kicks of about 0.16 ms each, and each sent
// the whole state again (CIA 0.25.32 log: 362 of 546 ms of draw state in kicks).
#define GPU_KICK_MS_LOW_MEMORY 16
// There the clock is read only every GPU_KICK_CHECK_LOW_MEMORY draws: a read is a kernel call
// (svcGetSystemTick, 3dbrew SVC 0x28), and a festival draw took about 0.3 ms, so a kick comes at
// most about 2.4 ms late.
#define GPU_KICK_CHECK_LOW_MEMORY 8
static unsigned long long sKickTicks;  // the interval in ticks, set once (setKickInterval)
static unsigned sKickCheckEvery = 1, sKickCheckCount;

static void setKickInterval(void) {
    const bool low = OLD3DS_LIGHT_MODE();
    sKickTicks = hostGetTickFrequency() / 1000 * (low ? GPU_KICK_MS_LOW_MEMORY : GPU_KICK_MS);
    sKickCheckEvery = low ? GPU_KICK_CHECK_LOW_MEMORY : 1;
}
// Kicks stop once this many queue entries are taken, the rest kept for the frame (EFB copies,
// the final list, the EFB read copy, the screen transfer): as many kicks as with the 128-entry
// queue (80 entries), the larger queue left to the copies.
#define GPU_KICK_LIMIT 80

// After a split the shader configuration and the state are sent again in full.
static void forgetStateAfterSplit(void) {
    sLastStateValid = false;
    sStencilAppliedValid = false;
    sMode = MODE_NONE;
    sTransformValid = false;
    sBoundWindow = -1;
}

// ##############################################################################################
// # No kicks inside a layout                                                                   #
// #                                                                                            #
// # A 2D layout is drawn without a kick between its draws (hostGfxHoldKicks, around            #
// # nw4r::lyt::Layout::Draw). The first pause star and the Observatory silhouette behind the   #
// # Universe map flickered while the GPU got the same commands every frame (CIA 0.22.15 log):  #
// # the one thing that changed from frame to frame was where a kick fell among them. Layouts   #
// # come at the end of the frame and are cheap, so holding the kicks there costs little.       #
// ##############################################################################################
static int sKickHolds;  // the render worker's, as the kicks are its (hostGfxHoldKicks hands it over)

static void holdKicks(int hold) {
    sKickHolds += hold ? 1 : -1;
    if (sKickHolds < 0) {
        sKickHolds = 0;
    }
}

// Everything drawn so far reaches the render target before what is queued next, a copy of it.
// The split restarts the GPU state: the shader program is configured again, which resets its
// boolean uniforms (lit, divide0...), so the mode and the transform are sent again.
static void endListForCopy(void) {
    flushPendingDraw();
    flushWrittenData();
    C3D_FrameSplit(GX_CMDLIST_FLUSH);  // flushed: the queue may be running (kickGpu)
    sFrameOps.splits++;
    forgetStateAfterSplit();
}

static void recordHoldKicks(int hold);

void hostGfxHoldKicks(int hold) {
    recordHoldKicks(hold);
}

static void kickGpu(void) {
    flushWrittenData();
    C3D_FrameSplit(GX_CMDLIST_FLUSH);
    gxCmdQueueRun(&__C3D_Context);
    sFrameOps.splits++;
    sGpuKicks++;
    sLastKickTick = hostGetTick();
    forgetStateAfterSplit();
}

// ##############################################################################################
// # Frame buffer reads                                                                         #
// #                                                                                            #
// # Some game objects read the Wii's frame buffer (the EFB): a pixel's colour or depth. They   #
// # read the copy of the last finished frame, made at each frame's end while reads keep        #
// # coming.                                                                                    #
// ##############################################################################################
// EFB reads (BrightObj, StarPointerPeekZ, TalkPeekZ, OdhConverter) come in the middle of the
// draw phase, when the GPU may have drawn part of the frame. They read the last finished frame,
// as before the GPU started early: a copy of the target's colour and depth the GPU makes at the
// end of each frame (while reads keep coming), done before the next C3D_FrameBegin returns.
// Each is made only while someone reads it: the pointer and the sun read the depth of a pixel,
// hardly anything the colour. On an Old 3DS the depth's is in the video memory.
#define EFB_COPY_FRAMES 120  // frames the copy goes on after the last read
static void* sEfbCopy[2];    // colour, depth
static u32 sEfbCopySize[2];
// The frame of each: set by the frame end (the render worker), and once the GPU has made it.
static volatile unsigned long sEfbCopyFrame[2] = {~0ul, ~0ul};
static volatile unsigned long sEfbDoneFrame[2] = {~0ul, ~0ul};
static volatile u32 sEfbCopyEntry[2];  // the GX queue's length after the copy's command
static unsigned long sLastEfbReadFrame[2] = {~0ul, ~0ul};
static unsigned long sDepthKeptFrame = ~0ul;  // hostGfxKeepDepthForReads: this frame's depth is copied

int rvl3DSFreeOneTexture(void);  // rvl/jut_texture.cpp: frees one cached texture the GPU no longer reads

// A buffer in one piece of linear memory. Linear memory can be free in total but not in one piece
// (CIA 0.25.9: 1497 KB free, no 512 KB block): as the movie decoder does (movie.c), cached textures
// the GPU no longer reads are freed one at a time until the buffer fits. They are decoded again
// when drawn. Core 0 only, as the texture cache.
static void* linearAllocFreeingTextures(u32 size) {
    void* block;
    while ((block = linearAlloc(size)) == NULL && rvl3DSFreeOneTexture()) {
    }
    return block;
}

static void efbSources(void** sources, u32* sizes) {
    sources[0] = sTarget->frameBuf.colorBuf;
    sources[1] = sTarget->frameBuf.depthBuf;
    sizes[0] = C3D_CalcColorBufSize(sTarget->frameBuf.width, sTarget->frameBuf.height, sTarget->frameBuf.colorFmt);
    sizes[1] = C3D_CalcDepthBufSize(sTarget->frameBuf.width, sTarget->frameBuf.height, sTarget->frameBuf.depthFmt);
}

// Core 0: whether the colour (0) or the depth (1) of this frame is copied for the next reads,
// with the copy's buffer made (linearAlloc and vramAlloc stay on core 0).
static bool prepareEfbCopy(int i) {
    if (sLastEfbReadFrame[i] == ~0ul || sFrameNumber - sLastEfbReadFrame[i] > EFB_COPY_FRAMES) {
        return false;
    }
    void* sources[2];
    u32 sizes[2];
    efbSources(sources, sizes);
    if (sEfbCopy[i] == NULL) {
        sEfbCopy[i] = i == 1 && videoRoomFor(sizes[i]) ? vramAlloc(sizes[i]) : NULL;
        if (sEfbCopy[i] == NULL) {
            sEfbCopy[i] = linearAllocFreeingTextures(sizes[i]);
        }
        sEfbCopySize[i] = sizes[i];
    }
    return sEfbCopy[i] != NULL && sources[i] != NULL && sEfbCopySize[i] == sizes[i];
}

// The worker's side: the copy just queued is of this frame (its queue entry first: efbCopyFrame).
static void noteEfbCopy(int i, unsigned long frame) {
    sEfbCopyEntry[i] = __C3D_Context.numEntries;
    __dmb();
    sEfbCopyFrame[i] = frame;
}

// The frame end's side (the render worker): queues the copies of frame `frame`, the depth only
// when hostGfxKeepDepthForReads has not copied it already.
static void copyEfbForReads(unsigned long frame, const bool* wanted, bool depthKept) {
    // Two copies and the screen transfer still to come in the queue.
    if (__C3D_Context.numEntries + 4 > __C3D_Context.maxEntries) {
        return;
    }
    void* sources[2];
    u32 sizes[2];
    efbSources(sources, sizes);
    for (int i = 0; i < 2; i++) {
        if (!wanted[i]) {
            continue;
        }
        if (i == 0 || !depthKept) {
            const u32 line = GX_BUFFER_DIM(sizes[i] / 16, 0);
            GX_TextureCopy((u32*)sources[i], line, (u32*)sEfbCopy[i], line, sizes[i], 8);
            noteEfbCopy(i, frame);
        }
    }
}

// The frame the copy holds now. The GPU can have made the last one before C3D_FrameBegin says so:
// the queue has then gone past its entry.
static unsigned long efbCopyFrame(int i) {
    const unsigned long queued = sEfbCopyFrame[i];
    __dmb();
    const bool isMade = queued != sEfbDoneFrame[i] && __C3D_Context.lastEntry >= sEfbCopyEntry[i];
    return isMade ? queued : sEfbDoneFrame[i];
}

// The buffer an EFB read takes (colour or depth): the copy of the last frame, or of the one
// before while the GPU still draws the last. Without either, the target once the GPU is done.
static const u32* efbReadSource(int depth) {
    const int i = depth ? 1 : 0;
    sLastEfbReadFrame[i] = sFrameNumber;
    if (sEfbCopy[i] != NULL) {
        if (sFrameNumber - efbCopyFrame(i) > 2) {
            waitForGpu();
        }
        if (sFrameNumber - efbCopyFrame(i) <= 2) {
            return (const u32*)sEfbCopy[i];
        }
    }
    waitForGpu();
    return (const u32*)(depth ? sTarget->frameBuf.depthBuf : sTarget->frameBuf.colorBuf);
}

// ##############################################################################################
// # Draws: uniforms and state                                                                  #
// #                                                                                            #
// # Statistics of the native submissions for the log, and the upload of a model draw's         #
// # transform: only the uniform vectors that changed are sent.                                 #
// ##############################################################################################
static unsigned long sSubmitCalls, sSubmitVectors, sSubmitBinds;
static unsigned long long sSubmitStateTicks, sSubmitDrawTicks;

void hostGfxTakeSubmitStats(unsigned long* pCalls, unsigned long long* pStateTicks, unsigned long long* pDrawTicks,
                            unsigned long* pVectors, unsigned long* pBinds) {
    *pCalls = sSubmitCalls;
    *pStateTicks = sSubmitStateTicks;
    *pDrawTicks = sSubmitDrawTicks;
    *pVectors = sSubmitVectors;
    *pBinds = sSubmitBinds;
    sSubmitCalls = sSubmitVectors = sSubmitBinds = 0;
    sSubmitStateTicks = sSubmitDrawTicks = 0;
}

// The rows of values that differ, bit by bit, from Citro3D's copy of the uniforms (C3D_FVUnif,
// stored w to x) go to it, each with its changed flag. Returns how many did. ARM assembly: a row
// is one load of 4 registers a side and 4 compares, where memcmp was a call of about 40
// instructions for each of a draw's 20 to 60 rows. Test: tools/3ds/tests/draw. count must not
// be 0.
__attribute__((naked, noinline)) static u32
setChangedRows(const float (*values)[4], C3D_FVec* uniforms, u32 count, bool* changed) {
    __asm__("push {r4-r11, lr}\n"
            "mov lr, #0\n"  // rows sent
            "1:\n"
            "ldmia r0!, {r4-r7}\n"
            "ldmia r1, {r8-r11}\n"
            "cmp r4, r11\n"
            "cmpeq r5, r10\n"
            "cmpeq r6, r9\n"
            "cmpeq r7, r8\n"
            "beq 2f\n"
            "mov r8, r7\n"
            "mov r9, r6\n"
            "mov r10, r5\n"
            "mov r11, r4\n"
            "stmia r1, {r8-r11}\n"
            "mov r12, #1\n"
            "strb r12, [r3]\n"
            "add lr, lr, #1\n"
            "2:\n"
            "add r1, r1, #16\n"
            "add r3, r3, #1\n"
            "subs r2, r2, #1\n"
            "bne 1b\n"
            "mov r0, lr\n"
            "pop {r4-r11, pc}\n");
}

static void setVec(int base, int count, const float (*values)[4], bool all) {
    if (all) {
        for (int i = 0; i < count; i++) {
            sSubmitVectors++;
            C3D_FVUnifSet(GPU_VERTEX_SHADER, base + i, values[i][0], values[i][1], values[i][2], values[i][3]);
        }
    } else if (count != 0) {
        sSubmitVectors += setChangedRows(values, &C3D_FVUnif[GPU_VERTEX_SHADER][base], (u32)count,
                                         &C3D_FVUnifDirty[GPU_VERTEX_SHADER][base]);
    }
}

// Whether all the draw's units can go merged (shaders/gx.v.pica, "Merged units"): a linear
// generation, so neither from the view space, nor from the palette rows, nor the lit colour (srtg).
static bool unitsMergeable(const HostGfxTransform* t) {
    for (int i = 0; i < t->unitCount; i++) {
        if (t->view[i] || t->vtxmtx[i] || t->srtg[i] != 0.0f) {
            return false;
        }
    }
    return t->unitCount != 0;
}

// A unit's texmtx and texfinal as one matrix (shaders/gx.v.pica, "Merged units"). The unit's
// input has w 1. texfinal reads (s, t, q) with divide and (s, t, 1) without: as rows over
// (s, t, q) it is the same divided by q. Row 2 is q.
static void mergeUnit(const HostGfxTransform* t, int unit, float (*out)[4]) {
    const float(*m)[4] = &t->texmtx[unit * 3];
    const float(*f)[4] = &t->texfinal[unit * 2];
    for (int k = 0; k < 2; k++) {
        for (int c = 0; c < 4; c++) {
            const float third = t->divide[unit] ? m[2][c] : (c == 3 ? 1.0f : 0.0f);
            out[k][c] = f[k][0] * m[0][c] + f[k][1] * m[1][c] + f[k][2] * third;
        }
    }
    memcpy(out[2], m[2], sizeof(out[2]));
}

// Rows that change nothing: the shader's texpost always (no draw has a dual transform of its
// own left), and its texfinal for the units outside finalMask.
static const float kSameRows[3][4] = {{1, 0, 0, 0}, {0, 1, 0, 0}, {0, 0, 1, 0}};

// Sends the uniforms of a model draw that differ from the last ones sent. merged: the draw
// uses the merged units' entry point (unitsMergeable).
static void uploadTransform(const HostGfxTransform* t, bool merged) {
    const bool all = !sTransformValid;
    setVec(sLocClip, 4, t->clip, all);
    // Rows past the ones the vertices use are left as they are: a native draw uses 3 to 30.
    const int paletteRows = t->paletteRows != 0 && t->paletteRows < 30 ? t->paletteRows : 30;
    setVec(sLocPalette, paletteRows, t->palette, all);
    // Only the units the draw uses: its shader entry point reads no other (beginDraw). Merged,
    // the units' rows go in texmtx and texpost and texfinal are not read.
    for (int unit = 0; unit < t->unitCount; unit++) {
        const float(*rows)[4] = &t->texmtx[unit * 3];
        const bool final = (t->finalMask >> unit & 1) != 0;
        float one[3][4];
        if (merged && final) {
            mergeUnit(t, unit, one);
            rows = one;
        }
        setVec(sLocTexMtx + unit * 3, 3, rows, all);
        if (!merged) {
            setVec(sLocTexPost + unit * 3, 3, kSameRows, all);
            setVec(sLocTexFinal + unit * 2, 2, final ? &t->texfinal[unit * 2] : kSameRows, all);
        }
    }
    setVec(sLocMaterial, 1, &t->material, all);
    setVec(sLocAmbient, 1, &t->ambient, all);
    setVec(sLocMaskMat, 1, &t->maskmat, all);
    setVec(sLocMaskAmb, 1, &t->maskamb, all);
    setVec(sLocMaskLit, 1, &t->masklit, all);
    setVec(sLocSrtg, 1, &t->srtg, all);
    setVec(sLocLights, t->lightCount * 5, t->lights, all);
    if (all || t->lit != sSent.lit) {
        C3D_BoolUnifSet(GPU_VERTEX_SHADER, sLocLit, t->lit);
    }
    if (all || t->lightCount != sSent.lightCount) {
        C3D_BoolUnifSet(GPU_VERTEX_SHADER, sLocHasLights, t->lightCount != 0);
        if (t->lightCount != 0) {
            C3D_IVUnifSet(GPU_VERTEX_SHADER, sLocLightLoop, t->lightCount - 1, 0, 5, 0);
        }
    }
    for (int i = 0; i < 3; i++) {
        if (all || t->view[i] != sSent.view[i]) {
            C3D_BoolUnifSet(GPU_VERTEX_SHADER, sLocView[i], t->view[i]);
        }
        if (all || t->divide[i] != sSent.divide[i]) {
            C3D_BoolUnifSet(GPU_VERTEX_SHADER, sLocDivide[i], t->divide[i]);
        }
        if (all || t->vtxmtx[i] != sSent.vtxmtx[i]) {
            C3D_BoolUnifSet(GPU_VERTEX_SHADER, sLocVtxMtx[i], t->vtxmtx[i]);
        }
    }
    if (all || t->nrmpalette != sSent.nrmpalette) {
        C3D_BoolUnifSet(GPU_VERTEX_SHADER, sLocNrmPalette, t->nrmpalette);
    }
    sSent.nrmpalette = t->nrmpalette;
    if (all || t->nrmcofactor != sSent.nrmcofactor) {
        C3D_BoolUnifSet(GPU_VERTEX_SHADER, sLocNrmCofactor, t->nrmcofactor);
    }
    sSent.nrmcofactor = t->nrmcofactor;
    sSent.lit = t->lit;
    sSent.lightCount = t->lightCount;
    memcpy(sSent.view, t->view, sizeof(sSent.view));
    memcpy(sSent.divide, t->divide, sizeof(sSent.divide));
    memcpy(sSent.vtxmtx, t->vtxmtx, sizeof(sSent.vtxmtx));
    sTransformValid = true;
}

// ##############################################################################################
// # Setting up a draw                                                                          #
// #                                                                                            #
// # Drops the draw when the frame is dropped or a buffer is full; merges it into the pending   #
// # one when it can; otherwise starts the GPU early if it is time, binds the window, the       #
// # shader mode, the transform and the textures, then the combiners, fog, depth, alpha test,   #
// # culling, stencil, scissor and blending: each only when it changed since the last draw.     #
// ##############################################################################################
// Sets up the GPU for a draw of indexCount indices: returns false to drop it, and sets *pMerge
// when the indices extend the pending triangle list.
// indexOffset: where the draw's indices start in sIndices (its arena draws), for merging.
// ##############################################################################################
// # Draw state time by part                                                                    #
// #                                                                                            #
// # With profile=1 the time of each part of beginDraw, the CPU side of every draw: on an Old   #
// # 3DS each draw cost about 0.1 ms of state and uniforms whatever its size, the largest share #
// # of a festival frame (CIA 0.25.30 log: 502 ms for 4736 draws). Runs: how often the part did #
// # work (a program or transform change, a texture bind).                                      #
// ##############################################################################################
enum {
    DP_PENDING, DP_CHECKS, DP_WINDOW, DP_PROGRAM, DP_TRANSFORM, DP_TEXTURES, DP_STAGES, DP_FOG,
    DP_PIXEL, DP_COUNT
};
static const char* const kDrawPartNames[DP_COUNT] = {
    "merged draw", "checks and kicks", "vertex window", "program", "transform uniforms",
    "textures", "combiners", "fog", "depth, alpha, stencil, scissor, blend"};
static bool sProfileTicks;
static u64 sDrawPartMark;
static u64 sDrawPartTicks[DP_COUNT];
static u32 sDrawPartRuns[DP_COUNT];

static void drawPartLap(int part, bool ran) {
    if (sProfileTicks) {
        const u64 now = svcGetSystemTick();
        sDrawPartTicks[part] += now - sDrawPartMark;
        sDrawPartRuns[part] += ran ? 1 : 0;
        sDrawPartMark = now;
    }
}

void hostGfxLogDrawParts(void) {
    const u64 ms = SYSCLOCK_ARM11 / 1000;
    hostLog("gfx: draw state ms (runs):");
    for (int i = 0; i < DP_COUNT; i++) {
        hostLog(" %s %lu (%lu)%s", kDrawPartNames[i], (unsigned long)(sDrawPartTicks[i] / ms),
                (unsigned long)sDrawPartRuns[i], i + 1 < DP_COUNT ? "," : "\n");
        sDrawPartTicks[i] = 0;
        sDrawPartRuns[i] = 0;
    }
}

// ##############################################################################################
// # A layout draw's state commands kept (Old 3DS)                                              #
// #                                                                                            #
// # Every draw inside a layout sends the whole GPU state (the hold in beginDraw), and on an    #
// # Old 3DS making those commands was a third of the cost of the interface (37 draws,          #
// # tools/3ds/tests/layout). The commands depend only on what StateCommands holds, and most    #
// # draws repeat between pictures, so they are kept and copied: the GPU gets the same words in #
// # the same order. Citro3D's own record of the state is left as it was, so sLastState stays   #
// # invalid after a copy and the next draw sends all of its state, in a layout or out of it.   #
// #                                                                                            #
// # A draw that changes the vertex window or the program is not kept. The 2 functions stay out #
// # of beginDraw (noinline): inside it they pushed the 3D draws' code out of the small cache.  #
// ##############################################################################################
#ifdef __OLD3DS__
void C3Di_UpdateContext(void);  // Citro3D: writes the commands of what changed

#define STATE_COMMAND_SLOTS 64   // a power of 2
#define STATE_COMMAND_PROBES 4   // slots looked at from the state's own
#define STATE_COMMAND_WORDS 224  // a layout draw's take about 190

typedef struct {
    u32 hash;
    u32 count;  // words, 0 when the slot is free
    HostGfxState state;
    C3D_Tex textures[3];  // a texture's address and size change behind the same pointer
    StencilState stencil;
    u32 words[STATE_COMMAND_WORDS];
} StateCommands;

static StateCommands sStateCommands[STATE_COMMAND_SLOTS];
static u32 sStateCommandsNext;  // which of a full set's slots is given away
static u32 sKeepFrom;           // where the commands being kept start

static u32 stateHash(const HostGfxState* pState) {
    const u32* words = (const u32*)pState;
    u32 hash = 0;
    for (u32 i = 0; i < sizeof(*pState) / sizeof(u32); i++) {
        hash = (hash ^ words[i]) * 0x9E3779B1u;
        hash ^= hash >> 15;
    }
    return hash;
}

static bool sameStateCommands(const StateCommands* c, u32 hash, const HostGfxState* pState) {
    if (c->count == 0 || c->hash != hash || memcmp(&c->state, pState, sizeof(*pState)) != 0 ||
        memcmp(&c->stencil, &sStencilAmbient, sizeof(c->stencil)) != 0) {
        return false;
    }
    for (int unit = 0; unit < 3; unit++) {
        const C3D_Tex* tex = (const C3D_Tex*)pState->textures[unit];
        if (tex != NULL && memcmp(&c->textures[unit], tex, sizeof(*tex)) != 0) {
            return false;
        }
    }
    return true;
}

// Writes the kept commands of this state and returns true. Otherwise returns false, and *ppKeep
// is the slot keepStateCommands fills once beginDraw has set the state.
static __attribute__((noinline)) bool sendKeptState(int window, const HostGfxState* pState,
                                                    int mode, StateCommands** ppKeep) {
    if (!OLD3DS_LIGHT_MODE() || mode != MODE_PRETRANSFORMED ||
        window != ARENA_TRANSIENT_WINDOW || sVariant != VARIANT_PRETRANSFORMED) {
        return false;
    }
    C3Di_UpdateContext();  // what is left from before the draw goes first, and is not kept
    const u32 hash = stateHash(pState);
    for (u32 i = 0; i < STATE_COMMAND_PROBES; i++) {
        StateCommands* c = &sStateCommands[(hash + i) % STATE_COMMAND_SLOTS];
        if (sameStateCommands(c, hash, pState)) {
            memcpy(gpuCmdBuf + gpuCmdBufOffset, c->words, c->count * sizeof(u32));
            gpuCmdBufOffset += c->count;
            return true;
        }
        if (*ppKeep == NULL && c->count == 0) {
            *ppKeep = c;
        }
    }
    if (*ppKeep == NULL) {
        const u32 i = sStateCommandsNext++ % STATE_COMMAND_PROBES;
        *ppKeep = &sStateCommands[(hash + i) % STATE_COMMAND_SLOTS];
    }
    (*ppKeep)->count = 0;
    (*ppKeep)->hash = hash;
    sKeepFrom = gpuCmdBufOffset;
    return false;
}

static __attribute__((noinline)) void keepStateCommands(StateCommands* c,
                                                        const HostGfxState* pState) {
    C3Di_UpdateContext();  // now instead of in the draw call: the same place in the commands
    const u32 count = gpuCmdBufOffset - sKeepFrom;
    if (count > STATE_COMMAND_WORDS) {
        return;  // a fog table
    }
    memcpy(c->words, gpuCmdBuf + sKeepFrom, count * sizeof(u32));
    c->state = *pState;
    c->stencil = sStencilAmbient;
    for (int unit = 0; unit < 3; unit++) {
        if (pState->textures[unit] != NULL) {
            c->textures[unit] = *(const C3D_Tex*)pState->textures[unit];
        }
    }
    c->count = count;
}
#endif

static bool beginDraw(u32 indexOffset, int primitive, int window, const HostGfxState* pState, int mode,
                      const HostGfxTransform* pTransform, unsigned long version, bool* pMerge) {
    *pMerge = false;
#if SMG_DIAG_CLEAR_ONLY
    if (sFrameNumber == 0) {
        static bool sReportedClearOnly;
        if (!sReportedClearOnly) {
            hostLog("gfx: diagnostic clear-only first frame; GPU draws suppressed\n");
            sReportedClearOnly = true;
        }
        return false;
    }
#endif
    #if SMG_DIAG_FIRST_DRAW_ONLY
    if (sFrameNumber > 1) {
        return false;
    }
    if (sFrameNumber == 1) {
        static bool sDiagnosticDrawAllowed;
        if (sDiagnosticDrawAllowed) {
            return false;
        }
        sDiagnosticDrawAllowed = true;
        hostLog("gfx: diagnostic allowing one GPU draw on frame 1; other draws suppressed\n");
    }
#endif
    // (A dropped frame records no draws, and the index buffer's room is checked when the draw is
    // recorded, recordArena. sSkipFrame is core 0's: with the frame end on the worker it already
    // tells about the next loop while the worker still draws this frame.)

    // Inside a layout (hostGfxHoldKicks) every draw sends the whole state, as after a kick: the
    // first pause star still vanished in the fades with the same commands as the others (CIA 0.23.0
    // video and log), right after the title's text, as if the GPU kept a stage of an earlier draw.
    // Layout draws are few, so sending all of it costs little.
    if (sKickHolds > 0) {
        flushPendingDraw();
        forgetStateAfterSplit();
    }

    bool sameTransform = mode == sMode && (mode == MODE_PRETRANSFORMED || (sTransformValid && version == sTransformVersion)) &&
                         (mode != MODE_MODEL || pTransform == NULL || pTransform->inputSwap == sBoundSwap);
    if (sPendingDraw && primitive == HOST_GFX_TRIANGLES && hostDebugMerge() && sLastStateValid && sameTransform && window == sBoundWindow &&
        sPendingFirstIndex + sPendingIndexCount == indexOffset && isSameState(pState, &sLastState)) {
        *pMerge = true;
        return true;
    }
    if (sProfileTicks) {
        sDrawPartMark = svcGetSystemTick();
    }
    const bool pending = sPendingDraw;
    flushPendingDraw();
    drawPartLap(DP_PENDING, pending);

    // Past this point a draw could overflow the command buffer (libctru stops the program):
    // drop the rest of the frame. C3D_GetCmdBufUsage() is only updated when a frame is
    // submitted, so the live write position is checked instead.
    if (gpuCmdBufOffset + CMDBUF_RESERVE_WORDS > gpuCmdBufSize) {
        static int sReports;
        if (sReports < 3) {
            sReports++;
            hostLog("gfx: command buffer full, dropping draws (frame %lu)\n", sFrameNumber);
        }
        sDroppedDrawsThisFrame++;
        sDropReasons[DROP_COMMAND_BUFFER]++;
        return false;
    }

    // GPU stall diagnosis: end the command list every DIAG_GROUP draws while the queue has room.
    if (STALL_DRAW_DIAG && !sStallReported && sDrawsSinceSplit >= DIAG_GROUP && __C3D_Context.numEntries + 8 < __C3D_Context.maxEntries) {
        flushWrittenData();
        C3D_FrameSplit(GX_CMDLIST_FLUSH);
        sFrameOps.splits++;
        sDrawsSinceSplit = 0;
        forgetStateAfterSplit();
    }
    if (++sKickCheckCount >= sKickCheckEvery) {
        sKickCheckCount = 0;
        const bool room = sKickHolds == 0 && __C3D_Context.numEntries < GPU_KICK_LIMIT;
        if (hostDebugGpuKick() && room && hostGetTick() - sLastKickTick >= sKickTicks) {
            kickGpu();
        }
    }
    drawPartLap(DP_CHECKS, false);
#ifdef __OLD3DS__
    StateCommands* keep = NULL;
    if (sKickHolds > 0 && sendKeptState(window, pState, mode, &keep)) {
        drawPartLap(DP_PIXEL, false);
        return true;
    }
#endif

    bindWindow(window, mode == MODE_MODEL && pTransform != NULL ? pTransform->inputSwap : 0);
    drawPartLap(DP_WINDOW, false);
    sMode = mode;
    // The entry point for this draw: a change sends the entry point, the outputs and one
    // constant, no code (the variants share one program).
    const bool merged = mode == MODE_MODEL && pTransform != NULL && unitsMergeable(pTransform);
    const int variant = mode != MODE_MODEL || pTransform == NULL ? VARIANT_PRETRANSFORMED
                        : merged                                ? VARIANT_SIMPLE1 + pTransform->unitCount - 1
                                                                : VARIANT_MODEL0 + pTransform->unitCount;
    const bool program = variant != sVariant;
    if (program) {
        C3D_BindProgram(&sShaders[variant]);
        sVariant = variant;
    }
    drawPartLap(DP_PROGRAM, program);
    const bool transform =
        mode == MODE_MODEL && (!sTransformValid || version != sTransformVersion);
    if (transform) {
        uploadTransform(pTransform, merged);
        sTransformVersion = version;
    }
    drawPartLap(DP_TRANSFORM, transform);

    // A projective coordinate on unit 0 (GX's s/q, t/q): the shader sends q as texcoord0w and
    // unit 0, the only one able to, divides per pixel in projection mode. A copy of the texture
    // carries that mode, so the shared one keeps 2D for other draws.
    // Pretransformed draws ask for it in their state (projectUnit0, q0 in texcoord0w).
    const bool projection =
        (mode == MODE_MODEL && pTransform != NULL && pTransform->divide[0]) ||
        (mode == MODE_PRETRANSFORMED && pState->projectUnit0);
    static C3D_Tex sProjectionTexture;
    static bool sBoundProjection;
    for (int unit = 0; unit < 3; unit++) {
        // Unused units get a placeholder: a stale binding may point at a deleted texture.
        bool modeChanged = unit == 0 && (projection || sBoundProjection);
        if (!sLastStateValid || pState->textures[unit] != sLastState.textures[unit] || modeChanged) {
            C3D_Tex* tex = (C3D_Tex*)pState->textures[unit];
            if (tex == NULL) {
                tex = &sBlankTexture;
            }
            if (unit == 0 && projection) {
                sProjectionTexture = *tex;
                sProjectionTexture.param = (tex->param & ~GPU_TEXTURE_MODE(7)) | GPU_TEXTURE_MODE(GPU_TEX_PROJECTION);
                tex = &sProjectionTexture;
            }
            C3D_TexBind(unit, tex);
            sSubmitBinds++;
            sDrawPartRuns[DP_TEXTURES]++;
            if (unit == 0) {
                sBoundProjection = projection;
            }
        }
    }

    drawPartLap(DP_TEXTURES, false);

    applyStages(pState);
    drawPartLap(DP_STAGES, false);

    const HostGfxState* last = sLastStateValid ? &sLastState : NULL;
    const size_t fogBytes = 5 * sizeof(pState->fogParamA);
    const bool fog = !last || memcmp(&pState->fogParamA, &last->fogParamA, fogBytes) != 0;
    if (fog) {
        applyFog(pState);
    }
    drawPartLap(DP_FOG, fog);
    if (!last || pState->depthTest != last->depthTest || pState->depthFunc != last->depthFunc || pState->writeMask != last->writeMask) {
        C3D_DepthTest(pState->depthTest, pState->depthFunc, pState->writeMask);
    }
    if (!last || pState->alphaTestFunc != last->alphaTestFunc || pState->alphaRef != last->alphaRef) {
        C3D_AlphaTest(pState->alphaTestFunc != GPU_ALWAYS, pState->alphaTestFunc, pState->alphaRef);
    }
    if (!last || pState->cull != last->cull) {
        C3D_CullFace(pState->cull);
    }
    StencilState stencil;
    if (pState->stencilEnable) {
        stencil.enable = 1;
        stencil.func = pState->stencilFunc;
        stencil.ref = pState->stencilRef;
        stencil.mask = pState->stencilMask;
        stencil.writeMask = pState->stencilWriteMask;
        stencil.fail = pState->stencilFail;
        stencil.zfail = pState->stencilZFail;
        stencil.zpass = pState->stencilZPass;
    } else {
        stencil = sStencilAmbient;
    }
    if (!stencil.enable) {
        memset(&stencil, 0, sizeof(stencil));
    }
    if (!sStencilAppliedValid || memcmp(&stencil, &sStencilApplied, sizeof(stencil)) != 0) {
        C3D_StencilTest(stencil.enable != 0, (GPU_TESTFUNC)stencil.func, stencil.ref, stencil.mask, stencil.writeMask);
        C3D_StencilOp((GPU_STENCILOP)stencil.fail, (GPU_STENCILOP)stencil.zfail, (GPU_STENCILOP)stencil.zpass);
        sStencilApplied = stencil;
        sStencilAppliedValid = true;
    }
    if (!last || memcmp(pState->scissor, last->scissor, sizeof(pState->scissor)) != 0) {
        // The render target is the 400x240 screen on its side: frame buffer x runs along target
        // y (reversed), frame buffer y along target x (reversed).
        const unsigned short* r = pState->scissor;
        if (r[0] == 0 && r[1] == 0 && r[2] >= 640 && r[3] >= 456) {
            C3D_SetScissor(GPU_SCISSOR_DISABLE, 0, 0, 0, 0);
        } else {
            u32 width = 240;
            u32 height = 400;
            u32 left = width - (r[3] * width + 455) / 456, right = width - (r[1] * width) / 456;
            u32 top = height - (r[2] * height + 639) / 640, bottom = height - (r[0] * height) / 640;
            C3D_SetScissor(GPU_SCISSOR_NORMAL, left, top, right, bottom);
        }
    }
    if (!last || pState->logicOpEnable != last->logicOpEnable ||
        (pState->logicOpEnable ? pState->logicOp != last->logicOp
                               : pState->blendEquation != last->blendEquation || pState->blendSrc != last->blendSrc ||
                                     pState->blendDst != last->blendDst)) {
        if (pState->logicOpEnable) {
            C3D_ColorLogicOp(pState->logicOp);
        } else {
            C3D_AlphaBlend(pState->blendEquation, pState->blendEquation, pState->blendSrc, pState->blendDst,
                           pState->blendSrc, pState->blendDst);
        }
    }
#ifdef __OLD3DS__
    if (keep != NULL) {
        keepStateCommands(keep, pState);
    }
#endif
    sLastState = *pState;
    sLastStateValid = true;
    drawPartLap(DP_PIXEL, false);
    return true;
}

// ##############################################################################################
// # The render worker                                                                          #
// #                                                                                            #
// # On a New 3DS the draws reach the GPU from the third core: core 0 runs the game, works out  #
// # each draw (gx/native.cpp, particles, layouts) and hands it over as a RenderOp, and the     #
// # worker turns it into Citro3D commands (beginDraw: state, combiners, fog, uniforms, then    #
// # the draw call) while core 0 goes on with the next draws. In the Comet Observatory that     #
// # second half took about 9 ms of every drawn frame on core 0 (CIA 0.21.9 log: state and      #
// # uniforms 178 ms and C3D_DrawElements 125 ms in 100 loops). Plan: _workspace/plans/         #
// # velocita_piu_core.md, step R1.                                                             #
// #                                                                                            #
// # Core 0 keeps everything that decides or allocates (frame start and pacing, arena, indices, #
// # textures) and fills vertices and indices before it hands a draw over; the op carries what  #
// # was written (WrittenData) for the worker's cache writeback, a copy of the draw's state and #
// # its transform (a slot of sTransforms, copied when transformVersion changes). Citro3D is    #
// # the worker's while it has ops: whatever else touches it on core 0 (clears) first waits for #
// # it to be idle (renderIdle). The frame's start and end, the copies of the frame buffer, the #
// # kick holds and the ambient stencil are ops too, in order with the draws.                   #
// #                                                                                            #
// # An Old 3DS has its worker on core 1 ("The worker of an Old 3DS" below). Without one        #
// # (debug.txt renderthread=0, or the system refusing the thread) core 0 runs the ops itself:  #
// # the native jobs together ("Native jobs together" below), any other op at once.             #
// ##############################################################################################
#define RENDER_OPS 384  // a picture's draws and what is around them
#define RENDER_TRANSFORMS 128
enum {
    OP_ARENA, OP_CACHED, OP_JOB, OP_COPY, OP_KEEP_DEPTH,  // nothing in a lost frame (sFrameLost)
    OP_HOLD_KICKS, OP_STENCIL, OP_FRAME_BEGIN, OP_FRAME_END, OP_MOVE_TEXTURE
};

// What the frame's start (OP_FRAME_BEGIN) takes from core 0.
typedef struct {
    bool loading, emptied;  // the loading screen has the top screen, the persistent arena goes
    u32 clear, transient, indices;
    unsigned long frame, ends;  // sFrameNumber, sGpuFrameEndCount
    float detail;
} FrameBegin;

// What the frame end (OP_FRAME_END) takes from core 0: the loop drew or not, and for a drawn
// frame its numbers and whether the frame buffer is copied for reads.
typedef struct {
    bool drawn, efbCopy[2], efbDepthKept;  // efbCopy: colour, depth
    unsigned long frame, gpuFrame;  // sFrameNumber, sGpuFrameEndCount before this end
    u32 indices, transient, nativeDraws, droppedDraws;
} FrameEnd;

// A copy of part of the frame buffer (OP_COPY): whole tiles of the target into a texture. In
// pixels of the target, which is the screen on its side, and of the texture.
typedef struct {
    u8* to;
    u32 rowLo, colLo, width, height, potW, potH;
} ScreenCopy;

// A texture to the video memory (OP_MOVE_TEXTURE). `left` holds the new place until the copy is
// queued and the old one after: what the texture leaves goes when `left` is deleted.
typedef struct {
    C3D_Tex *tex, *left;
    u32 bytes;
} TextureMove;

typedef struct {
    u8 kind, primitive, mode, native;
    u32 first;                         // arena index of the vertices (their window)
    u32 offset;                        // OP_ARENA: the draw's first index in sIndices
    const u16* indices;                // OP_CACHED: persistent or transient indices
    u32 count;
    unsigned long frame;               // OP_KEEP_DEPTH
    unsigned long version;             // transformVersion
    const HostGfxTransform* transform;  // a slot of sTransforms (the caller's own without the worker)
    int hold;                          // OP_HOLD_KICKS
    StencilState stencil;              // OP_STENCIL
    void (*job)(void*);                // OP_JOB (hostGfxRunNativeJob)
    void* jobArg;
    FrameBegin begin;                  // OP_FRAME_BEGIN
    FrameEnd end;                      // OP_FRAME_END
    ScreenCopy copy;                   // OP_COPY
    TextureMove move;                  // OP_MOVE_TEXTURE
    WrittenData written;
    HostGfxState state;
} RenderOp;

static RenderOp sOps[RENDER_OPS];
static HostGfxTransform sTransforms[RENDER_TRANSFORMS];
static u32 sTransformLastOp[RENDER_TRANSFORMS];  // the last op that reads the slot (0: none)
static u32 sTransformNext;
static int sTransformSlot = -1;  // the slot of the last transform handed over
static unsigned long sTransformSlotVersion;
// Ops numbered from 1: recorded by core 0, run by the worker.
static volatile u32 sOpsRecorded = 1, sOpsRun = 1;
static LightEvent sOpsReady, sOpsDone;
static bool sWorker;
static bool sOnWorker;               // the op that runs is run by the worker
static void* sWorkerThread;          // hostWorkerCreate
static volatile bool sWorkerQuit;    // hostGfxStopWorker
static bool sHelps;                  // "The worker of an Old 3DS": core 0 runs ops too
static volatile bool sHelping;       // core 0 wants the list
static LightLock sRunLock = 1;       // free. sHelps: held by the side that runs ops
// For the log (every 300 frames): ops, the worker's busy time, core 0's waits for it, the ops
// core 0 ran.
static unsigned long sWorkerOps, sIdleWaits, sHelpedOps;
static unsigned long long sWorkerBusyTicks, sIdleWaitTicks;
static unsigned long long sWorkerGpuTicks;  // busy waiting for the GPU (runFrameBegin)

static void runOp(const RenderOp* op);
static void runFrameBegin(const FrameBegin* b);
static void runFrameEnd(const FrameEnd* e);
static void runTextureMove(const TextureMove* m);
static void runCopy(const ScreenCopy* c);
static void runKeepDepth(u32 size);

// Both sides look at the counters again at least this often, so a signal that is ever lost
// costs a millisecond instead of a frozen game.
#define OP_WAIT_NS 1000000LL

// ##############################################################################################
// # Waking the worker every 8 ops                                                              #
// #                                                                                            #
// # The worker needs about a third of core 0's time for the same draws, so it is mostly asleep #
// # when the next op arrives, and LightEvent_Signal then wakes it through the kernel           #
// # (svcArbitrateAddress). Once per draw that cost core 0 about 2-3 ms of every drawn frame in #
// # Honey Bee (CIA 0.24.4 log: 149 ms of native submit for 9115 draws in 100 loops). Core 0    #
// # now wakes it once every OPS_PER_WAKE ops, and always before it waits for the worker       #
// # (waitForRun: frame end, a full ring, a reused transform slot), so no op is left waiting   #
// # for a wake that does not come. The worker's timed wait stays as the safety net.            #
// ##############################################################################################
#define OPS_PER_WAKE 8
static u32 sOpsUnsignaled;  // ops recorded since the last wake (core 0 only)

static void wakeWorker(void) {
    sOpsUnsignaled = 0;
    // The new count must reach the other core before LightEvent_Signal reads the event's state:
    // the signal is skipped while the event still looks signalled. Without this barrier the ARM11
    // let the read pass the count's store. The worker then cleared the event, still read the old
    // count and went to sleep, no signal followed, and core 0 waited for it forever in
    // renderIdle (random freezes with the render worker, CIA 0.24.2). Same in renderWorker.
    __sync_synchronize();
    LightEvent_Signal(&sOpsReady);
}

static void runNextOp(void) {
    __sync_synchronize();  // the op and what it points at were written before it was counted
    runOp(&sOps[sOpsRun % RENDER_OPS]);
    __sync_synchronize();
    sOpsRun = sOpsRun + 1;
}

static void renderWorker(void* arg) {
    (void)arg;
    sOnWorker = !sHelps;
    for (;;) {
        while (sOpsRun == sOpsRecorded || sHelping) {
            if (sWorkerQuit) {
                return;  // every op has run (hostGfxStopWorker)
            }
            LightEvent_WaitTimeout(&sOpsReady, OP_WAIT_NS);
        }
        const u64 start = svcGetSystemTick();
        if (sHelps) {
            LightLock_Lock(&sRunLock);
            sOnWorker = true;
            while (sOpsRun != sOpsRecorded && !sHelping) {
                runNextOp();
            }
            sOnWorker = false;
            LightLock_Unlock(&sRunLock);
        } else {
            runNextOp();
            __sync_synchronize();  // counted before the signal reads the event (see wakeWorker)
            LightEvent_Signal(&sOpsDone);
        }
        sWorkerBusyTicks += svcGetSystemTick() - start;
    }
}

// ##############################################################################################
// # Native jobs together                                                                       #
// #                                                                                            #
// # The code that prepares a native draw (gx/native.cpp) and the code that sends it to the GPU #
// # (runJob, beginDraw, Citro3D) do not fit together in the 16 KB code cache of an Old 3DS.    #
// # Taking turns at every draw, each half pushed the other out: about 650 lines of code were   #
// # read from memory again for each draw, more than half of its time                           #
// # (tools/3ds/tests/models). Without the worker core 0 now lets the jobs wait and runs them   #
// # one after the other, when any other op comes, when something waits for them (waitForRun,   #
// # renderIdle, the same places that wait for the worker on a New 3DS), or when their places   #
// # are all taken (rvlNativeDrawSubmit). The order of the draws is the same. 256 jobs take     #
// # about 40 ms, so the sound gets its turn between them (rvl/os_thread.cpp).                  #
// ##############################################################################################
void rvlPollAudioInterrupts(void);

// Core 0: runs every op up to (not including) seq.
static void runOpsUntil(u32 seq) {
    while ((s32)(sOpsRun - seq) < 0) {
        runNextOp();
        rvlPollAudioInterrupts();
    }
}

// ##############################################################################################
// # The worker of an Old 3DS                                                                   #
// #                                                                                            #
// # An Old 3DS has no third core. The second is the system's, which lets the application run   #
// # there 0.6 ms in every 2 (thread.c). That is enough to send a picture's draws to the GPU    #
// # while core 0 goes on with the game, but the worker is then 3 times slower than core 0. So  #
// # core 0 never waits for its work there: the worker finishes the op it is at (sHelping), and #
// # core 0 runs what it waits for itself, as without a worker. When it only needs a free place #
// # (a job's, or in the list) it leaves the last OPS_LEFT_TO_WORKER to the worker.             #
// #                                                                                            #
// # The first try (CIA 0.25.29) took about 1 ms a draw there: each cache writeback was a       #
// # request to the GSP service, which runs on the same core and had to wait for its turn. Now  #
// # the kernel does them (writeBack), and the only requests left start the GPU.                #
// ##############################################################################################
#define OPS_LEFT_TO_WORKER 160  // about what it does in 2 loops without a picture

static void helpWorker(u32 seq) {
    const u32 enough = sOpsRecorded - OPS_LEFT_TO_WORKER;
    const u64 start = svcGetSystemTick();
    sHelping = true;
    __sync_synchronize();  // seen by the worker before it looks for its next op
    LightLock_Lock(&sRunLock);
    sIdleWaitTicks += svcGetSystemTick() - start;
    sIdleWaits++;
    const u32 before = sOpsRun;
    runOpsUntil((s32)(enough - seq) > 0 ? enough : seq);
    sHelpedOps += sOpsRun - before;
    LightLock_Unlock(&sRunLock);
    sHelping = false;
    wakeWorker();
}

// Core 0: until every op up to (not including) seq has run.
static void waitForRun(u32 seq) {
    if ((s32)(sOpsRun - seq) >= 0) {
        __sync_synchronize();  // what those ops wrote is seen from here on
        return;
    }
    if (!sWorker) {
        runOpsUntil(sOpsRecorded);
        return;
    }
    if (sHelps) {
        helpWorker(seq);
        return;
    }
    if (sOpsUnsignaled != 0) {
        wakeWorker();  // the ops recorded since the last wake (OPS_PER_WAKE)
    }
    const u64 start = svcGetSystemTick();
    sIdleWaits++;
    while ((s32)(sOpsRun - seq) < 0) {
        LightEvent_WaitTimeout(&sOpsDone, OP_WAIT_NS);
    }
    sIdleWaitTicks += svcGetSystemTick() - start;
    __sync_synchronize();
}

static void renderIdle(void) {
    waitForRun(sOpsRecorded);
    if (sEndPending) {  // only when core 0 ran the frame's end
        endFrameOnTime();
    }
}

static RenderOp* newOp(int kind) {
    if (sOpsRecorded - sOpsRun >= RENDER_OPS) {
        waitForRun(sOpsRecorded - RENDER_OPS + 1);  // the ring is full: its oldest op must have run
    }
    RenderOp* op = &sOps[sOpsRecorded % RENDER_OPS];
    op->kind = (u8)kind;
    op->transform = NULL;
    takeWritten(&op->written);
    return op;
}

static void submitOp(void) {
    if (!sWorker) {
        const bool job = sOps[sOpsRecorded % RENDER_OPS].kind == OP_JOB;
        sOpsRecorded = sOpsRecorded + 1;
        if (!job) {
            runOpsUntil(sOpsRecorded);
        }
        return;
    }
    __sync_synchronize();  // the op and everything it points at are written before it is counted
    sOpsRecorded = sOpsRecorded + 1;
    sWorkerOps++;
    if (++sOpsUnsignaled >= OPS_PER_WAKE) {
        wakeWorker();
    }
}

// The transform an op reads. With the worker, a copy: the caller changes its own right after.
// Draws with the same version have the same transform (host.h), so they share a slot.
static const HostGfxTransform* recordTransform(const HostGfxTransform* pTransform, unsigned long version) {
    if (pTransform == NULL || !sWorker) {
        return pTransform;
    }
    const u32 seq = sOpsRecorded;
    if (sTransformSlot >= 0 && version == sTransformSlotVersion) {
        sTransformLastOp[sTransformSlot] = seq;
        return &sTransforms[sTransformSlot];
    }
    const int slot = (int)sTransformNext;
    sTransformNext = (sTransformNext + 1) % RENDER_TRANSFORMS;
    if (sTransformLastOp[slot] != 0) {
        waitForRun(sTransformLastOp[slot] + 1);  // the last op reading the old copy has run
    }
    sTransforms[slot] = *pTransform;
    sTransformLastOp[slot] = seq;
    sTransformSlot = slot;
    sTransformSlotVersion = version;
    return &sTransforms[slot];
}

// aptMainLoop gives the GPU to the HOME Menu, or sleeps with the lid: the worker must not be
// using it then.
static void beforeSuspend(APT_HookType type, void* unused) {
    if (type == APTHOOK_ONSUSPEND || type == APTHOOK_ONSLEEP) {
        renderIdle();
    }
}

// ##############################################################################################
// # Starting the GPU without waiting for GSP                                                   #
// #                                                                                            #
// # libctru leaves the GPU's commands in memory shared with the GSP service, and asks GSP to   #
// # look there when it had none left (gspSubmitGxCommand). On an Old 3DS GSP takes turns with  #
// # the worker on core 1: the request waited for GSP's turn, its answer for the worker's next  #
// # one, 4.7 ms each time and 2 or 3 times a picture (CIA 0.25.59 log). There a thread of core #
// # 0 above the game's asks instead and sleeps until the answer, so nobody waits. Every        #
// # command goes that way, to reach GSP in order (the linker's --wrap, tools/3ds/configure.py).#
// ##############################################################################################
#define GPU_STARTS 8  // libctru leaves at most 3 commands ahead of the finished ones
static u32 sStarts[GPU_STARTS][8];
static volatile u32 sStartsAsked, sStartsDone;
static LightEvent sStartsReady;
static Thread sStarter;  // NULL: the caller asks GSP itself

Result __real_gspSubmitGxCommand(const u32 command[8]);

static void gpuStarter(void* arg) {
    (void)arg;
    for (;;) {
        LightEvent_Wait(&sStartsReady);
        while (sStartsDone != sStartsAsked) {
            __sync_synchronize();  // the command was written before it was counted
            __real_gspSubmitGxCommand(sStarts[sStartsDone % GPU_STARTS]);
            sStartsDone = sStartsDone + 1;
        }
    }
}

// Called by libctru's queue, 1 caller at a time (its lock).
Result __wrap_gspSubmitGxCommand(const u32 command[8]) {
    if (sStarter == NULL) {
        return __real_gspSubmitGxCommand(command);
    }
    memcpy(sStarts[sStartsAsked % GPU_STARTS], command, sizeof(sStarts[0]));
    __sync_synchronize();
    sStartsAsked = sStartsAsked + 1;
    __sync_synchronize();  // counted before the signal reads the event (see wakeWorker)
    LightEvent_Signal(&sStartsReady);
    return 0;
}

void hostGfxStartWorker(void) {
    LightEvent_Init(&sOpsReady, RESET_ONESHOT);
    LightEvent_Init(&sOpsDone, RESET_ONESHOT);
    sHelps = hostLowMemory();
    if (hostDebugRenderThread() != 0) {
        sWorkerThread = hostWorkerCreate(renderWorker, NULL, 0x8000);
    }
    sWorker = sWorkerThread != NULL;
    if (sWorker && sHelps) {
        LightEvent_Init(&sStartsReady, RESET_ONESHOT);
        sStarter = threadCreate(gpuStarter, NULL, 0x1000, 0x2E, 0, false);
    }
    static aptHookCookie sCookie;
    aptHook(&sCookie, beforeSuspend, NULL);  // called before citro3d's, which C3D_Init set
    hostLog("gfx: draws reach the GPU from %s\n",
            !sWorker ? "core 0" : sHelps ? "core 1" : "core 2");
}

// At quit (stopHostThreads, main.c), before exit frees the heap the worker's stack is on: its
// timed wait woke it up on a freed stack (Luma crash dump after START+SELECT, CIA 0.24.3).
void hostGfxStopWorker(void) {
    if (!sWorker) {
        return;
    }
    sWorkerQuit = true;
    __sync_synchronize();
    LightEvent_Signal(&sOpsReady);
    hostThreadJoin(sWorkerThread);
    sWorkerThread = NULL;
    sWorker = false;
}

static void recordHoldKicks(int hold) {
    RenderOp* op = newOp(OP_HOLD_KICKS);
    op->hold = hold;
    submitOp();
}

static void recordStencilAmbient(const StencilState* s) {
    RenderOp* op = newOp(OP_STENCIL);
    op->stencil = *s;
    submitOp();
}

// ##############################################################################################
// # Drawing arena vertices                                                                     #
// #                                                                                            #
// # The three entry points of model draws (host.h): arena vertices with indices written into   #
// # this frame's buffer, persistent indices drawn in place, and native draws, which have their #
// # own budget per frame so a broken model cannot fill the command buffer. Each is recorded on #
// # core 0 (record*) and run by the render worker (run*).                                      #
// ##############################################################################################
static void runArena(const RenderOp* op);

static void recordArena(unsigned long first, const unsigned short* pIndices, unsigned long count, int primitive, const HostGfxState* pState,
                        int mode, const HostGfxTransform* pTransform, unsigned long version) {
    if (!sInJob) {
        beginFrame();
        if (sSkipFrame) {
            sDroppedDrawsThisFrame++;
            sDropReasons[DROP_SKIPPED_FRAME]++;
            return;
        }
    }
    if (sInJob) {
        // A native job's draw, already on the render worker: its indices in the jobs' part.
        u16* out = hostGfxIndexAllocTransient(count);
        if (out == NULL) {
            sDroppedDrawsThisFrame++;
            sDropReasons[DROP_INDEX_BUFFER]++;
            return;
        }
        const u16 base = (u16)(first % ARENA_WINDOW);
        for (unsigned long i = 0; i < count; i++) {
            out[i] = base + (pIndices != NULL ? pIndices[i] : (u16)i);
        }
        RenderOp op;
        op.kind = OP_ARENA;
        op.first = first;
        op.offset = (u32)(out - sIndices);
        op.count = count;
        op.primitive = (u8)primitive;
        op.mode = (u8)mode;
        op.version = version;
        op.state = *pState;
        op.transform = pTransform;
        runArena(&op);
        return;
    }
    if (sIndexCount + count > jobIndexBase()) {
        static int sReports;
        if (sReports < 3) {
            sReports++;
            hostLog("gfx: index buffer full, dropping draws (frame %lu)\n", sFrameNumber);
        }
        sDroppedDrawsThisFrame++;
        sDropReasons[DROP_INDEX_BUFFER]++;
        return;
    }

    // Indices relative to the window, in this frame's buffer.
    beforeWriting(sIndexCount, count, sLastIndices);
    u16 base = (u16)(first % ARENA_WINDOW);
    u16* out = &sIndices[sIndexCount];
    if (pIndices == NULL) {
        for (unsigned long i = 0; i < count; i++) {
            out[i] = base + i;
        }
    } else {
        for (unsigned long i = 0; i < count; i++) {
            out[i] = base + pIndices[i];
        }
    }
    const u32 offset = sIndexCount;
    sIndexCount += count;

    RenderOp* op = newOp(OP_ARENA);
    op->first = first;
    op->offset = offset;
    op->count = count;
    op->primitive = (u8)primitive;
    op->mode = (u8)mode;
    op->version = version;
    op->state = *pState;
    op->transform = recordTransform(pTransform, version);
    submitOp();
}

static void runArena(const RenderOp* op) {
    bool merge;
    if (!beginDraw(op->offset, op->primitive, (int)(op->first / ARENA_WINDOW), &op->state, op->mode, op->transform, op->version, &merge)) {
        return;
    }
    sDrawCallsThisFrame++;
    if (merge) {
        sPendingIndexCount += op->count;
    } else if (op->primitive == HOST_GFX_TRIANGLES) {
        sPendingDraw = true;
        sPendingFirstIndex = op->offset;
        sPendingIndexCount = op->count;
    } else {
        // Strips and fans go to the GPU as they are (same winding rules as GX).
        drawElements(op->primitive == HOST_GFX_STRIP ? GPU_TRIANGLE_STRIP : GPU_TRIANGLE_FAN, op->count, &sIndices[op->offset]);
    }
}

void hostGfxDrawArena(unsigned long first, const unsigned short* pIndices, unsigned long count, int primitive, const HostGfxState* pState,
                      const HostGfxTransform* pTransform, unsigned long transformVersion) {
    if (hostDebugGxSkip() == 1 || hostDebugGxSkip() == 2) {
        return;
    }
    recordArena(first, pIndices, count, primitive, pState, MODE_MODEL, pTransform, transformVersion);
}

static void runCached(unsigned long first, const unsigned short* pIndices, unsigned long count,
                      const HostGfxState* pState, const HostGfxTransform* pTransform,
                      unsigned long version, int native);

static void recordCached(unsigned long first, const unsigned short* pIndices, unsigned long count, const HostGfxState* pState,
                         const HostGfxTransform* pTransform, unsigned long transformVersion, int native) {
    if (sInJob) {
        // A native job's draw, already on the render worker: drawn at once, nothing to copy.
        runCached(first, pIndices, count, pState, pTransform, transformVersion, native);
        return;
    }
    RenderOp* op = newOp(OP_CACHED);
    op->first = first;
    op->indices = pIndices;
    op->count = count;
    op->native = (u8)native;
    op->version = transformVersion;
    op->state = *pState;
    op->transform = recordTransform(pTransform, transformVersion);
    submitOp();
}

void hostGfxDrawIndexed(unsigned long first, const unsigned short* pIndices, unsigned long count, const HostGfxState* pState,
                        const HostGfxTransform* pTransform, unsigned long transformVersion) {
    if (hostDebugGxSkip() == 1 || hostDebugGxSkip() == 2) {
        return;
    }
    beginFrame();
    if (sSkipFrame) {
        sDroppedDrawsThisFrame++;
        sDropReasons[DROP_SKIPPED_FRAME]++;
        return;
    }
    recordCached(first, pIndices, count, pState, pTransform, transformVersion, 0);
}

void hostGfxSetProfile(int on) {
    sProfileTicks = on != 0;
}

// The next draw sends its whole state again, the shader's entry point and values too, as after a
// kick (native_submit.cpp runJob). On the worker, in a native job.
void hostGfxSendWholeState(void) {
    flushPendingDraw();
    forgetStateAfterSplit();
    sVariant = -1;
}

static void runCached(unsigned long first, const unsigned short* pIndices, unsigned long count,
                      const HostGfxState* pState, const HostGfxTransform* pTransform,
                      unsigned long version, int native) {
    bool merge;
    const u64 start = sProfileTicks ? svcGetSystemTick() : 0;
    if (!beginDraw(0, PRIM_CACHED_INDICES, (int)(first / ARENA_WINDOW), pState, MODE_MODEL,
                   pTransform, version, &merge)) {
        return;
    }
    const u64 drawn = sProfileTicks ? svcGetSystemTick() : 0;
    sDrawCallsThisFrame++;
    drawElements(GPU_TRIANGLES, count, pIndices);
    if (native) {
        sSubmitCalls++;
        if (sProfileTicks) {
            sSubmitStateTicks += drawn - start;
            sSubmitDrawTicks += svcGetSystemTick() - drawn;
        }
    }
}

// Core 0: starts the frame and takes one native draw of the frame's budget; false when the frame
// is dropped or the budget is spent.
static bool takeNativeBudget(void) {
    beginFrame();
    if (sSkipFrame || sNativeDrawsThisFrame >= NATIVE_DRAW_BUDGET) {
        sDroppedDrawsThisFrame++;
        sDropReasons[sSkipFrame ? DROP_SKIPPED_FRAME : DROP_NATIVE_BUDGET]++;
        if (!sNativeBudgetReported && sNativeDrawsThisFrame >= NATIVE_DRAW_BUDGET) {
            hostLog("gfx: native draw budget reached (%lu), dropping remaining native draws (frame %lu)\n",
                    (unsigned long)NATIVE_DRAW_BUDGET, sFrameNumber);
            sNativeBudgetReported = true;
        }
        return false;
    }
    sNativeDrawsThisFrame++;
    return true;
}

// Returns 0 when the draw is dropped (a dropped frame, or the frame's native budget is spent).
// A draw the worker cannot fit in the command buffer is dropped there and counted in the log.
int hostGfxDrawNativeIndexed(unsigned long first, const unsigned short* pIndices, unsigned long count, const HostGfxState* pState,
                             const HostGfxTransform* pTransform, unsigned long transformVersion) {
    if (hostDebugGxSkip() == 1 || hostDebugGxSkip() == 2) {
        return false;
    }
    if (sInJob) {
        // The job was counted in the budget when core 0 handed it over (hostGfxRunNativeJob), in
        // a drawn frame.
        recordCached(first, pIndices, count, pState, pTransform, transformVersion, 1);
        return true;
    }
    if (!takeNativeBudget()) {
        return false;
    }
    recordCached(first, pIndices, count, pState, pTransform, transformVersion, 1);
    return true;
}

// ##############################################################################################
// # Native jobs                                                                                #
// #                                                                                            #
// # gx/native_submit.cpp hands a native draw over whole: the worker works it out (visibility,  #
// # lights, transform) and draws it, so core 0 only copies what the game changes right after   #
// # (plan: _workspace/plans/velocita_piu_core.md, stage A). Core 0 decides here what the       #
// # caller needs at once: a dropped frame or a spent budget refuse the job, which then never   #
// # runs. Without the worker core 0 runs the jobs ("Native jobs together").                    #
// ##############################################################################################
unsigned long hostGfxRunNativeJob(void (*job)(void*), void* arg) {
    if (hostDebugGxSkip() == 1 || hostDebugGxSkip() == 2) {
        return 0;
    }
    if (!takeNativeBudget()) {
        return 0;
    }
    RenderOp* op = newOp(OP_JOB);
    op->job = job;
    op->jobArg = arg;
    const u32 seq = sOpsRecorded;
    submitOp();
    return seq;
}

void hostGfxWaitForJob(unsigned long job) {
    if (job != 0) {
        waitForRun((u32)job + 1);
    }
}

void hostGfxRenderIdle(void) {
    renderIdle();
}

static void runOp(const RenderOp* op) {
    addWritten(&op->written);
    if (sFrameLost && op->kind < OP_HOLD_KICKS) {
        return;
    }
    switch (op->kind) {
    case OP_ARENA:
        runArena(op);
        break;
    case OP_CACHED:
        runCached(op->first, op->indices, op->count, &op->state, op->transform, op->version,
                  op->native);
        break;
    case OP_HOLD_KICKS:
        holdKicks(op->hold);
        break;
    case OP_STENCIL:
        setStencilAmbient(&op->stencil);
        break;
    case OP_JOB:
        sInJob = true;
        op->job(op->jobArg);
        sInJob = false;
        break;
    case OP_FRAME_BEGIN:
        runFrameBegin(&op->begin);
        break;
    case OP_FRAME_END:
        runFrameEnd(&op->end);
        break;
    case OP_COPY:
        runCopy(&op->copy);
        break;
    case OP_KEEP_DEPTH:
        runKeepDepth(op->frame);
        break;
    case OP_MOVE_TEXTURE:
        runTextureMove(&op->move);
        break;
    default:
        break;
    }
}

// ##############################################################################################
// # Drawing clip-space vertices                                                                #
// #                                                                                            #
// # CPU-made vertices are copied into this frame's arena, turned onto the sideways target,     #
// # with w in the normal's x for the shader's pretransformed mode. A draw wholly inside the    #
// # guard band goes as it is. Otherwise it still goes as it is (the PICA clips the near plane  #
// # itself) unless it lies wholly outside one plane, and then it is dropped. With debug.txt    #
// # cpuclip=1, or when a vertex is NaN or infinite, it is clipped triangle by triangle on the  #
// # CPU (clip.c), and the triangles with such vertices are dropped.                            #
// ##############################################################################################
// The direct draws' running totals (hostGfxDirectTotals): calls, ticks in hostGfxDraw, ticks of
// those in recordArena.
static unsigned long sDirectCalls;
static unsigned long long sDirectTicks, sDirectRecordTicks;

void hostGfxDirectTotals(unsigned long* pCalls, unsigned long long* pTicks, unsigned long long* pRecordTicks) {
    *pCalls = sDirectCalls;
    *pTicks = sDirectTicks;
    *pRecordTicks = sDirectRecordTicks;
}

// Clip-space positions: x, y, z in the position, w in the normal's x. The render target is the
// 400x240 screen on its side, so the Wii's clip x runs along target y and its clip y along
// target -x (as the model path's view-to-clip matrix, draw.cpp buildNativeViewToClip).
static inline void putPretransformed(HostGfxModelVertex* o, const HostGfxVertex* v) {
    o->x = v->y;
    o->y = -v->x;
    o->z = v->z;
    o->nx = v->w;
    memcpy(o->rgba, v->rgba, 4);
    o->tex[0][0] = v->s0;
    o->tex[0][1] = v->t0;
    o->tex[0][2] = v->q0;  // texcoord0w: unit 0's q in projection mode (projectUnit0)
    o->tex[1][0] = v->s1;
    o->tex[1][1] = v->t1;
    o->tex[2][0] = v->s2;
    o->tex[2][1] = v->t2;
}

// Whether hostClipOutcode surely gives 0: it is asked for the other vertices alone. On the bits,
// as a float compare makes the ARM11 wait for the VFP's flags.
static inline bool isPlainlyInside(const HostGfxVertex* v) {
    const float limit = HOST_CLIP_GUARD * v->w;
    const float d[6] = {v->z + v->w,  limit - v->x, limit + v->x, limit - v->y, limit + v->y,
                        (v->x + v->y + v->z + v->w) * 0.0f};  // NaN when one is not finite
    u32 bits[6];
    memcpy(bits, d, sizeof(bits));
    return ((bits[0] | bits[1] | bits[2] | bits[3] | bits[4]) >> 31 | bits[5] << 1) == 0;
}

static void recordPretransformed(unsigned long first, const unsigned short* pIndices,
                                 unsigned long indexCount, int primitive, const HostGfxState* pState) {
    const unsigned long long recordStart = hostGetTick();
    recordArena(first, pIndices, indexCount, primitive, pState, MODE_PRETRANSFORMED, NULL, 0);
    sDirectRecordTicks += hostGetTick() - recordStart;
}

// Triangles clipped on the CPU.
static void drawPretransformed(const HostGfxVertex* pVertices, unsigned long count,
                               const HostGfxState* pState) {
    HostGfxModelVertex* out;
    unsigned long first = hostGfxArenaAlloc(count, HOST_GFX_ARENA_FRAME, &out);
    if (first == HOST_GFX_NO_ARENA) {
        sDroppedDrawsThisFrame++;
        sDropReasons[DROP_TRANSIENT_VERTICES]++;
        return;
    }
    for (unsigned long i = 0; i < count; i++) {
        putPretransformed(&out[i], &pVertices[i]);
    }
    recordPretransformed(first, NULL, count, HOST_GFX_TRIANGLES, pState);
}

static void lerpVertex(void* pOut, const void* pA, const void* pB, float t) {
    const HostGfxVertex* a = (const HostGfxVertex*)pA;
    const HostGfxVertex* b = (const HostGfxVertex*)pB;
    HostGfxVertex* o = (HostGfxVertex*)pOut;
    const float* fa = &a->x;
    const float* fb = &b->x;
    float* fo = &o->x;
    for (int i = 0; i < 4; i++) {
        fo[i] = fa[i] + (fb[i] - fa[i]) * t;
    }
    fa = &a->s0;
    fb = &b->s0;
    fo = &o->s0;
    for (int i = 0; i < 6; i++) {
        fo[i] = fa[i] + (fb[i] - fa[i]) * t;
    }
    o->q0 = a->q0 + (b->q0 - a->q0) * t;  // homogeneous, so linear in clip space as s0 and t0
    for (int i = 0; i < 4; i++) {
        o->rgba[i] = (unsigned char)(a->rgba[i] + (b->rgba[i] - a->rgba[i]) * t + 0.5f);
    }
}

// Vertices of the triangles clipped by hostGfxDraw, drawn as one triangle list.
#define CLIP_OUT_VERTICES 1536
static HostGfxVertex sClipOut[CLIP_OUT_VERTICES];
static unsigned long sClippedDraws, sClippedTriangles, sInvalidTriangles, sInvalidReports;

static unsigned long sDrawnAgainFirst = HOST_GFX_NO_ARENA;  // hostGfxDrawAgain

int hostGfxDrawAgain(const unsigned short* pIndices, unsigned long indexCount, int primitive, const HostGfxState* pState) {
    if (sDrawnAgainFirst == HOST_GFX_NO_ARENA) {
        return 0;
    }
    recordArena(sDrawnAgainFirst, pIndices, indexCount, primitive, pState, MODE_PRETRANSFORMED, NULL, 0);
    return 1;
}

void hostGfxDrawFilled(unsigned long first, const unsigned short* pIndices,
                       unsigned long indexCount, int primitive, const HostGfxState* pState) {
    sDrawnAgainFirst = first;
    if (first == HOST_GFX_NO_ARENA) {
        sDroppedDrawsThisFrame++;
        sDropReasons[DROP_TRANSIENT_VERTICES]++;
        return;
    }
    recordPretransformed(first, pIndices, indexCount, primitive, pState);
}

static void drawDirect(const HostGfxVertex* pVertices, unsigned long count, const unsigned short* pIndices, unsigned long indexCount,
                       int primitive, const HostGfxState* pState) {
    sDrawnAgainFirst = HOST_GFX_NO_ARENA;
    HostGfxModelVertex* out;
    const unsigned long first = hostGfxArenaAlloc(count, HOST_GFX_ARENA_FRAME, &out);
    if (first == HOST_GFX_NO_ARENA) {
        sDroppedDrawsThisFrame++;
        sDropReasons[DROP_TRANSIENT_VERTICES]++;
        return;
    }
    // Tested and copied in 1 pass: in 2, the vertices of a sea left the data cache in between.
    unsigned all = ~0u, any = 0;
    for (unsigned long i = 0; i < count; i++) {
        const unsigned code = isPlainlyInside(&pVertices[i]) ? 0 : hostClipOutcode(&pVertices[i].x);
        all &= code;
        any |= code;
        putPretransformed(&out[i], &pVertices[i]);
    }
    // As native draws (CIA 0.12.10): the PICA clips the near plane itself, so a draw reaching
    // past the near plane or the guard band goes as it is, unless it lies wholly outside one.
    const bool clips = (any & HOST_CLIP_INVALID_BIT) != 0 || (any != 0 && hostDebugCpuClip());
    if (!clips && all == 0) {
        sDrawnAgainFirst = first;
        recordPretransformed(first, pIndices, indexCount, primitive, pState);
        return;
    }
    sTransientUsed -= count;  // nobody took any since
    if (!clips) {
        return;
    }

    // Some vertex lies behind the near plane or far outside the screen: the primitive becomes a
    // triangle list, clipped triangle by triangle (strips keep the GPU's alternating winding).
    sClippedDraws++;
    unsigned long triangles = primitive == HOST_GFX_TRIANGLES ? indexCount / 3 : indexCount >= 3 ? indexCount - 2 : 0;
    unsigned long used = 0;
    for (unsigned long k = 0; k < triangles; k++) {
        unsigned long i0, i1, i2;
        if (primitive == HOST_GFX_TRIANGLES) {
            i0 = 3 * k, i1 = 3 * k + 1, i2 = 3 * k + 2;
        } else if (primitive == HOST_GFX_STRIP) {
            i0 = (k & 1) ? k + 1 : k, i1 = (k & 1) ? k : k + 1, i2 = k + 2;
        } else {
            i0 = 0, i1 = k + 1, i2 = k + 2;
        }
        if (pIndices != NULL) {
            i0 = pIndices[i0], i1 = pIndices[i1], i2 = pIndices[i2];
        }
        if (i0 >= count || i1 >= count || i2 >= count) {
            continue;
        }
        HostGfxVertex polygon[HOST_CLIP_MAX_VERTICES], scratch[HOST_CLIP_MAX_VERTICES];
        polygon[0] = pVertices[i0];
        polygon[1] = pVertices[i1];
        polygon[2] = pVertices[i2];
        unsigned c0 = hostClipOutcode(&polygon[0].x), c1 = hostClipOutcode(&polygon[1].x), c2 = hostClipOutcode(&polygon[2].x);
        if ((c0 | c1 | c2) & HOST_CLIP_INVALID_BIT) {
            // A NaN or infinite vertex: the triangle has no shape to draw.
            if (sInvalidReports < 8) {
                sInvalidReports++;
                hostLog("gfx: draw with NaN or infinite vertices (caller %p, frame %lu), its triangles dropped\n",
                        __builtin_return_address(0), (unsigned long)sFrameNumber);
            }
            sInvalidTriangles++;
            continue;
        }
        if (c0 & c1 & c2) {
            continue;  // wholly outside one plane
        }
        int n = 3;
        if (c0 | c1 | c2) {
            n = hostClipPolygon((unsigned char*)polygon, 3, sizeof(HostGfxVertex), lerpVertex, (unsigned char*)scratch);
            sClippedTriangles++;
        }
        if (used + 3 * (unsigned long)(n - 2) > CLIP_OUT_VERTICES) {
            drawPretransformed(sClipOut, used, pState);
            used = 0;
        }
        for (int j = 1; j + 1 < n; j++) {
            sClipOut[used++] = polygon[0];
            sClipOut[used++] = polygon[j];
            sClipOut[used++] = polygon[j + 1];
        }
    }
    if (used != 0) {
        drawPretransformed(sClipOut, used, pState);
    }
}

// ##############################################################################################
// # Timing the direct draws                                                                    #
// #                                                                                            #
// # The time of each draw handed to hostGfxDraw (particles, warp pod paths, shadows, 2D) goes  #
// # to the periodic log's object list as "(host draw)", under the category drawing it, on the  #
// # frames that list is timed (rvlGXObjectProfileOn). In the CIA 0.25.5 log particle batches   #
// # cost about 19 us each and the warp pods' paths about 230 us each, four times what their    #
// # code reads as: the list then shows how much of it is this file's part.                     #
// #                                                                                            #
// # Every draw also adds to running totals (hostGfxDirectTotals) of calls, ticks and ticks of  #
// # recording for the render worker, which particle.cpp takes to split its batches' time.      #
// ##############################################################################################
bool rvlGXObjectProfileOn(void);
unsigned long long rvlGXObjectMark(void);
void rvlGXObjectEnd(const char* pName, unsigned long long start);

void hostGfxDraw(const HostGfxVertex* pVertices, unsigned long count, const unsigned short* pIndices, unsigned long indexCount,
                 int primitive, const HostGfxState* pState) {
    const unsigned long long ticks = hostGetTick();
    sDirectCalls++;
    if (!rvlGXObjectProfileOn()) {
        drawDirect(pVertices, count, pIndices, indexCount, primitive, pState);
    } else {
        const unsigned long long start = rvlGXObjectMark();
        drawDirect(pVertices, count, pIndices, indexCount, primitive, pState);
        rvlGXObjectEnd("(host draw)", start);
    }
    sDirectTicks += hostGetTick() - ticks;
}

// ##############################################################################################
// # The frame start on the render worker                                                       #
// #                                                                                            #
// # Waits for the GPU to finish the last frame, begins the Citro3D frame, clears the target,   #
// # empties the worker's own vertices and indices and forgets the state last sent. A GPU still #
// # busy after GPU_BUSY_TIMEOUT_MS loses the frame: its draws do nothing.                      #
// ##############################################################################################
// Right after the frame's start, before its first draw, the new textures' copies ("Textures in
// the video memory" above). The next ones wait until the GPU has finished these.
static void recordTextureMoves(void) {
    if (sCompletedFrames < sMovingFrame) {
        return;
    }
    sMovingCount = 0;
    while (sToVideoCount != 0 && sMovingCount < TO_VIDEO_AT_ONCE &&
           sPendingDeleteCount < MAX_PENDING_DELETES) {
        C3D_Tex* tex = sToVideo[--sToVideoCount];
        const u32 bytes = C3D_TexCalcTotalSize(tex->size, tex->maxLevel);
        C3D_Tex* left = malloc(sizeof(C3D_Tex));
        void* to = left != NULL && videoRoomFor(bytes) ? vramAlloc(bytes) : NULL;
        if (to == NULL) {
            free(left);
            sNotMoved++;
            continue;
        }
        *left = *tex;
        left->data = to;
        RenderOp* op = newOp(OP_MOVE_TEXTURE);
        op->move = (TextureMove){tex, left, bytes};
        submitOp();
        sPendingDeletes[sPendingDeleteCount++] = left;
        sMoving[sMovingCount++] = tex;
        sMovingFrame = sGpuFrameEndCount + 1;
        sMovedTextures++;
        sMovedBytes += bytes;
    }
}

// The worker's side. In a lost frame the texture stays, and `left` keeps the unused place.
static void runTextureMove(const TextureMove* m) {
    if (sFrameLost) {
        return;
    }
    void* from = m->tex->data;
    GX_TextureCopy(from, 0, m->left->data, 0, m->bytes, 8);
    m->tex->data = m->left->data;
    m->left->data = from;
}

static void recordFrameBegin(void) {
    RenderOp* op = newOp(OP_FRAME_BEGIN);
    op->begin = (FrameBegin){hostLoadingOwnsTop() != 0, sArenaResetPending || sWindowsLeft,
                             sBlackScreen ? 0x000000FF : sClearColor, sTransientFrom,
                             sIndicesFrom, sFrameNumber, sGpuFrameEndCount, sPerfDetail};
    sStartOp = sOpsRecorded;
    sStartPending = true;
    const unsigned long long start = hostGetTick();
    submitOp();
    sGpuWaitTicks += hostGetTick() - start;  // without the worker core 0 has just run it
    recordTextureMoves();
    if (sWorker) {
        wakeWorker();
    }
}

// The worker's side.
static void runFrameBegin(const FrameBegin* b) {
    if (sEndPending) {
        endFrameOnTime();
    }
    // The loading screen (loading.c) writes the top screen itself until the first scene starts:
    // meanwhile the frames drawn here do not go there (linked again once it lets go).
    static bool sTopUnlinked;
    if (b->loading != sTopUnlinked) {
        C3D_RenderTargetSetOutput(b->loading ? NULL : sOutputTarget, GFX_TOP, GFX_LEFT,
                                  DISPLAY_TRANSFER_FLAGS);
        sTopUnlinked = b->loading;
    }
    const unsigned long long start = hostGetTick();
    hostDebugTrace("Citro3D FrameBegin", b->frame, hostVBlankCount(), 0);
    // Wait for the GPU to finish the previous frame (about 38 ms in Good Egg) rather than drop
    // this one: a dropped frame threw away the game's whole update and draw (about 100 ms of
    // CPU, every other frame in CIA 0.10.15). Only a GPU stuck for GPU_BUSY_TIMEOUT_MS drops it.
    while ((sFrameLost = !C3D_FrameBegin(C3D_FRAME_NONBLOCK)) &&
           hostGetTick() - start < hostGetTickFrequency() / 1000 * GPU_BUSY_TIMEOUT_MS) {
        svcSleepThread(250000);
    }
    sWorkerGpuTicks += hostGetTick() - start;
    if (sFrameLost) {
        sGpuBusyFrames++;
        hostDebugTrace("Citro3D queue busy", b->frame, hostVBlankCount(), sGpuBusyFrames);
        // Each of these frames waited GPU_BUSY_TIMEOUT_MS: after 30 (a minute) an Old 3DS tester
        // had already switched off (CIA 0.25.1), so the report comes after 3.
        if (sGpuBusyFrames == 3) {
            reportGpuStall();
        }
        if (sGpuBusyFrames == 1 || sGpuBusyFrames % 60 == 0) {
            hostLog("gfx: skipping frame, Citro3D queue still busy (%lu dropped), "
                    "begin successes %lu, ends %lu\n",
                    sGpuBusyFrames, sGpuFrameBeginCount, b->ends);
            logGpuProgress("frame begin busy");
        }
        return;
    }
    sEfbDoneFrame[0] = sEfbCopyFrame[0];
    sEfbDoneFrame[1] = sEfbCopyFrame[1];
    sBegunVBlank = hostVBlankCount();
    sLastKickTick = hostGetTick();
    hostDebugTrace("Citro3D FrameBegin returned", b->frame,
                   (unsigned long)(sLastKickTick - start), 0);
    sGpuFrameBeginCount++;
    sDrawnFrame = b->ends;
    sDrawnDetail = b->detail;
    memset(&sFrameOps, 0, sizeof(sFrameOps));
    sDrawRecordCount = 0;
    sDrawsSinceSplit = 0;
    sFrameCmdBase = gpuCmdBuf;
    if (sGpuFrameBeginCount <= 4) {
        hostLog("gfx: Citro3D FrameBegin success #%lu frame %lu vblank %lu\n",
                sGpuFrameBeginCount, b->frame, hostVBlankCount());
        logGpuProgress("frame begin success");
    }
    if (sGpuBusyFrames != 0) {
        hostLog("gfx: Citro3D queue resumed after %lu dropped frames\n", sGpuBusyFrames);
        sGpuBusyFrames = 0;
        logGpuProgress("queue resumed");
    }
    if (sShotPending[0] != '\0') {
        saveShot(sShotPending);
        sShotPending[0] = '\0';
    }
    C3D_RenderTargetClear(sTarget, C3D_CLEAR_ALL, b->clear, 0);
    C3D_FrameDrawOn(sTarget);
    C3D_SetViewport(0, 0, 240, 400);
    sTransientFlushed = sTransientPublished = b->transient;
    sIndicesFlushed = sIndicesPublished = b->indices;
    sJobTransientUsed = sJobTransientFlushed = sJobIndexUsed = sJobIndexFlushed = 0;
    // The GPU has finished the frames that read the kept ones. They were made from persistent
    // vertices, so they go when those do.
    const u32 likely = 1024 + 2 * (sJobKeptUsed - sJobKeptBefore);
    const u32 room = likely < ARENA_JOB_FRAME ? likely : ARENA_JOB_FRAME;
    if (b->emptied || sJobKeptFull || sJobKeptUsed + room > ARENA_JOB_TRANSIENT) {
        sJobKeptUsed = sJobKeptFlushed = 0;
        sJobKeptFull = false;
        sJobKeptEpoch++;
    }
    sJobKeptBefore = sJobKeptUsed;
    sDrawCallsThisFrame = 0;
    sDrawnList = NULL;
    forgetStateAfterSplit();
}

// ##############################################################################################
// # Ending a frame                                                                           #
// #                                                                                            #
// # Times the loop for the pacing, sends the pending draw and the rest of the frame, makes the #
// # copy EFB reads use, and ends the frame (citro3d then shows it on the top screen). Every    #
// # 300 frames the memory, arena and dropped-draw counters go to the log.                      #
// ##############################################################################################
// ##############################################################################################
// # The frame end on the render worker                                                         #
// #                                                                                            #
// # Core 0 plans the next loop and hands the end of a drawn frame over (OP_FRAME_END): the     #
// # worker finishes the frame's draws, flushes the vertices and indices, queues the copies for #
// # the reads and ends the Citro3D frame, while core 0 goes on with the next loops. Core 0     #
// # waits for it only where it touches Citro3D itself (renderIdle: clears, copies), or needs   #
// # what the frame's draws read (waitForGpu, "Beginning a frame"). In the                      #
// # Comet Observatory one loop in four is drawn, so the worker's part of a frame overlaps the  #
// # three undrawn loops (plan: _workspace/plans/velocita_piu_core.md, stage B). Every loop     #
// # hands over an end, undrawn ones only to finish a pending draw and clear the ambient        #
// # stencil in order with the draws. The numbers the frame log and texture lifetimes read      #
// # are core 0's (sFrameNumber, sGpuFrameEndCount move on when the end is handed over).        #
// ##############################################################################################
static void recordFrameEnd(const FrameEnd* e) {
    RenderOp* op = newOp(OP_FRAME_END);
    op->end = *e;
    submitOp();
    if (sWorker && e->drawn) {
        wakeWorker();  // at once, not after OPS_PER_WAKE more ops
    }
}

static void endFrameOnTime(void) {
    while (hostVBlankCount() == sBegunVBlank && !hostDebugTurbo()) {
        svcSleepThread(500000);
    }
    sEndPending = false;
    // With the flag citro3d does not write back all of the linear heap: every write there that
    // the GPU reads has had its own writeBack.
    C3D_FrameEnd(GX_CMDLIST_FLUSH);
}

void hostGfxRetrace(void) {
    // Not while the worker runs ops: it does this itself before the next frame's start.
    if (sEndPending && hostVBlankCount() != sBegunVBlank && LightLock_TryLock(&sRunLock) == 0) {
        if (sEndPending) {
            endFrameOnTime();
        }
        LightLock_Unlock(&sRunLock);
    }
}

// The worker's side.
static void runFrameEnd(const FrameEnd* e) {
    flushPendingDraw();
    memset(&sStencilAmbient, 0, sizeof(sStencilAmbient));  // a frame starts without one
    if (!e->drawn || sFrameLost) {
        return;
    }
    if (gHostShowcase && sDrawCallsThisFrame == 0) {
        C3D_RenderTargetClear(sTarget, C3D_CLEAR_ALL, 0x000000FF, 0);
    }
    flushWrittenData();
    bool logFirstGpuFrames = e->gpuFrame < 4;
    if (logFirstGpuFrames || e->gpuFrame % 30 == 29) {
        hostLog("gfx: Citro3D FrameEnd submit #%lu frame %lu target %ux%u fmt %d screen %d side %d transfer 0x%08lx indices %lu transient %lu\n",
                e->gpuFrame + 1, e->frame, sTarget->frameBuf.width, sTarget->frameBuf.height,
                sTarget->frameBuf.colorFmt, sTarget->screen, sTarget->side, (unsigned long)sTarget->transferFlags,
                (unsigned long)e->indices, (unsigned long)e->transient);
        hostLog("gfx: frame draws=%lu native=%lu dropped=%lu\n", (unsigned long)sDrawCallsThisFrame,
                (unsigned long)e->nativeDraws, (unsigned long)e->droppedDraws);
    }
    sFrameOps.frame = e->frame;
    sFrameOps.draws = sDrawCallsThisFrame;
    sFrameOps.indices = e->indices;
    sFrameOps.transient = e->transient;
    sFrameOps.cmdWords = (u32)(gpuCmdBuf + gpuCmdBufOffset - sFrameCmdBase);
    sPeakCmdWords = sFrameOps.cmdWords > sPeakCmdWords ? sFrameOps.cmdWords : sPeakCmdWords;
    sSubmittedOps = sFrameOps;
    if (!sStallReported) {
        memcpy(sSubmittedRecords, sDrawRecords, sDrawRecordCount * sizeof(DrawRecord));
        sSubmittedRecordCount = sDrawRecordCount;
    }
    // The rest of the frame as a flushed list (the queue may be running), then the copy EFB reads use.
    C3D_FrameSplit(GX_CMDLIST_FLUSH);
    copyEfbForReads(e->frame, e->efbCopy, e->efbDepthKept);
    // ##########################################################################################
    // # Ending a frame on time                                                                 #
    // #                                                                                        #
    // # C3D_FrameEnd picks the screen buffer to fill now (gfxGetFramebuffer). The last frame's #
    // # swap (citro3d's onQueueFinish) is shown only from the next vertical blank. A frame     #
    // # that ends before that blank was copied into the buffer still on screen: the new frame  #
    // # showed, then the older one, then the new one again (Mario's run going back and forth). #
    // # The last frame had finished by the time C3D_FrameBegin succeeded, so one vertical      #
    // # blank since then is enough.                                                            #
    // #                                                                                        #
    // # The render worker waits for it here. When this is core 0 (no worker, or helpWorker), a #
    // # wait stopped every game thread for up to 16 ms a picture: a third of the time of the   #
    // # loads, and menus that looked too busy for 30 pictures a second (CIA 0.25.47: endRender #
    // # 500 ms in 100 loops of a black screen). There the retrace ends the frame instead       #
    // # (hostGfxRetrace), or renderIdle when something needs Citro3D before.                   #
    // ##########################################################################################
    if (!sOnWorker && !logFirstGpuFrames && hostVBlankCount() == sBegunVBlank) {
        sEndPending = true;
        return;
    }
    endFrameOnTime();
    if (logFirstGpuFrames) {
        hostLog("gfx: Citro3D FrameEnd returned #%lu frame %lu vblank %lu\n", e->gpuFrame + 1, e->frame, hostVBlankCount());
        logGpuProgress("FrameEnd returned");
    }
}

void hostGfxEndFrame(unsigned long clearColor) {
    hostDebugTrace("hostGfxEndFrame enter", sFrameNumber, hostVBlankCount(), sIndexCount);
    const unsigned long long frameEndTick = svcGetSystemTick();
    if (sLastFrameEndTick != 0) {
        float ms = (float)(frameEndTick - sLastFrameEndTick) * (1000.0f / SYSCLOCK_ARM11);
        sLoopMs = ms < 100.0f ? ms : 100.0f;
        sFrameMs += (sLoopMs - sFrameMs) * 0.125f;
        const float idleMs = (float)hostInterruptTakeIdleTicks() * (1000.0f / SYSCLOCK_ARM11);
        ms -= idleMs;  // planNextFrame wants the loop's work alone
        sWorkMs = ms < 0.0f ? 0.0f : ms < 100.0f ? ms : 100.0f;
    }
    sLastFrameEndTick = frameEndTick;
    beginFrame();
    planNextFrame();
    sClearColor = clearColor;
    FrameEnd end;
    memset(&end, 0, sizeof(end));
    static unsigned long sSkipped;
    if (sSkipFrame) {
        sInFrame = false;
        sSkipped++;
        if (sShotRequested[0] != '\0') {
            hostLog("gfx: %s not saved, the frame was dropped\n", sShotRequested);
            sShotRequested[0] = '\0';
        }
        recordFrameEnd(&end);
        return;
    }

    sLastFrameVBlank = hostVBlankCount();
    end.drawn = true;
    end.frame = sFrameNumber;
    end.gpuFrame = sGpuFrameEndCount;
    end.indices = sIndexCount;
    end.transient = sTransientUsed;
    end.nativeDraws = sNativeDrawsThisFrame;
    end.droppedDraws = sDroppedDrawsThisFrame;
    end.efbCopy[0] = prepareEfbCopy(0);
    end.efbCopy[1] = prepareEfbCopy(1);
    end.efbDepthKept = sDepthKeptFrame == sFrameNumber;
    sInFrame = false;
    hostDebugTrace("Citro3D FrameEnd handed over", sFrameNumber, sIndexCount, sTransientUsed);
    recordFrameEnd(&end);
    sGpuFrameEndCount++;

    sFrameNumber++;
    // Lowest free linear memory since the start, for the memory budget (Old 3DS).
    static unsigned long sLinearMinFree = 0xFFFFFFFFul;
    const unsigned long linearFree = (unsigned long)linearSpaceFree();
    if (linearFree < sLinearMinFree) {
        sLinearMinFree = linearFree;
    }
    if (sFrameNumber % 300 == 0) {
        renderIdle();  // the worker's counters below
        hostLog("gfx: %lu frames shown, %lu dropped, vblank %lu, free %lu KB heap, %lu KB linear (lowest %lu KB), main stack up to %lu of 256 KB\n",
                sFrameNumber, sSkipped, hostVBlankCount(), hostGetFreeMemory() / 1024, linearFree / 1024, sLinearMinFree / 1024,
                hostMainStackUsed() / 1024);
        hostLog("gfx: %lu fog LUTs built, %lu EFB reads, GPU started %lu times during frames\n", sFogLutBuilds, sEfbReads,
                sGpuKicks);
        hostLog("gfx: GPU commands up to %lu KB a frame, of %lu KB\n",
                (unsigned long)(sPeakCmdWords / 256), (unsigned long)(sCmdBufBytes / 1024));
        if (usesVideoMemory()) {
            hostLog("gfx: video memory %lu KB free, %lu textures (%lu KB) moved there, %lu "
                    "stayed for lack of room\n",
                    hostGfxVideoFree() / 1024, sMovedTextures, sMovedBytes / 1024, sNotMoved);
        }
        sFogLutBuilds = 0;
        sEfbReads = 0;
        sGpuKicks = 0;
        u32 pieces = 0, whole = 0, compact = 0, indexBytes = 0;
        for (u32 w = 0; w < sArenaPieces; w++) {
            const ArenaWindow* win = &sWindows[w];
            if (win->bytes != 0) {
                pieces += win->bytes / ARENA_PIECE;
                *(win->stride == HOST_GFX_COMPACT_VERTEX ? &compact : &whole) += win->used;
                indexBytes += win->indexBytes;
            }
        }
        hostLog("gfx: kept models: %lu of %lu pieces of 512 KB, %lu whole and %lu compact "
                "vertices, %lu indices; %lu idle windows freed, emptied whole %lu times\n",
                (unsigned long)pieces, (unsigned long)sArenaPieces, (unsigned long)whole,
                (unsigned long)compact, (unsigned long)(indexBytes / sizeof(u16)),
                sWindowsFreed - sArenaFreedLogged, sArenaEmptied);
        sArenaFreedLogged = sWindowsFreed;
        sArenaEmptied = 0;
        hostLog("gfx: draws dropped: skipped frame %lu, index buffer %lu, command buffer %lu, native budget %lu, transient vertices %lu; "
                "screen copies refused for a full GX queue %lu\n",
                sDropReasons[DROP_SKIPPED_FRAME], sDropReasons[DROP_INDEX_BUFFER], sDropReasons[DROP_COMMAND_BUFFER],
                sDropReasons[DROP_NATIVE_BUDGET], sDropReasons[DROP_TRANSIENT_VERTICES], sCopiesRefused);
        sCopiesRefused = 0;
        const unsigned long long tickMs = SYSCLOCK_ARM11 / 1000;
        hostLog("gfx: render worker %s: %lu ops handed over, %lu ms of its work, %lu of them "
                "waiting for the GPU; core 0 waited for it %lu times, %lu ms, and ran %lu ops\n",
                !sWorker ? "off (core 0)" : sHelps ? "on core 1" : "on core 2", sWorkerOps,
                (unsigned long)(sWorkerBusyTicks / tickMs),
                (unsigned long)(sWorkerGpuTicks / tickMs), sIdleWaits,
                (unsigned long)(sIdleWaitTicks / tickMs), sHelpedOps);
        sWorkerOps = sIdleWaits = sHelpedOps = 0;
        sWorkerBusyTicks = sIdleWaitTicks = sWorkerGpuTicks = 0;
        memset(sDropReasons, 0, sizeof(sDropReasons));
        if (sClippedDraws != 0) {
            hostLog("gfx: %lu clip-space draws clipped before the GPU (%lu triangles, %lu dropped for NaN or infinite vertices)\n",
                    sClippedDraws, sClippedTriangles, sInvalidTriangles);
            sClippedDraws = sClippedTriangles = sInvalidTriangles = 0;
        }
    }
    unsigned long shot = hostDebugShotDue();
    if (sShotRequested[0] != '\0') {
        snprintf(sShotPending, sizeof(sShotPending), "%s", sShotRequested);
        sShotRequested[0] = '\0';
    } else if (hostDebugTevShotDue()) {
        snprintf(sShotPending, sizeof(sShotPending), "sdmc:/smg/shot_tev.bin");
    } else if (shot != 0) {
        snprintf(sShotPending, sizeof(sShotPending), "sdmc:/smg/shot_%lu.bin", shot);
    } else if ((shot = hostDebugShotFrameDue()) != 0) {
        snprintf(sShotPending, sizeof(sShotPending), "sdmc:/smg/shot_f%lu.bin", shot);
    }
}

// ##############################################################################################
// # Depth for the next frame's reads                                                           #
// #                                                                                            #
// # A game object that clears the depth buffer in the middle of the frame (MR::clearZBuffer)   #
// # would leave the frame end's copy without the depth the reads need: the depth is copied     #
// # before the clear.                                                                          #
// ##############################################################################################
void hostGfxKeepDepthForReads(void) {
    beginFrame();
    if (sSkipFrame || !prepareEfbCopy(1)) {
        return;
    }
    RenderOp* op = newOp(OP_KEEP_DEPTH);
    op->frame = sFrameNumber;
    submitOp();
    sDepthKeptFrame = sFrameNumber;
}

// The worker's side. With the queue full the reads see the depth of an earlier frame.
static void runKeepDepth(unsigned long frame) {
    if (__C3D_Context.numEntries + 6 > __C3D_Context.maxEntries) {
        return;
    }
    endListForCopy();
    const u32 size = sEfbCopySize[1], line = GX_BUFFER_DIM(size / 16, 0);
    GX_TextureCopy((u32*)sTarget->frameBuf.depthBuf, line, (u32*)sEfbCopy[1], line, size, 8);
    noteEfbCopy(1, frame);
}

// ##############################################################################################
// # Which picture the depth is of                                                              #
// #                                                                                            #
// # A read takes the depth of the last picture, or of the one before while the GPU still draws #
// # the last. Whoever looks for a point of the world in it needs that picture's own camera     #
// # (LensFlareDirector::setDrawSyncToken).                                                     #
// ##############################################################################################
int hostGfxDepthAge(void) {
    beginFrame();
    if (sSkipFrame) {
        return -1;
    }
    const unsigned long age = sFrameNumber - efbCopyFrame(1);
    return sEfbCopy[1] != NULL && age <= 2 ? (int)age : 1;
}

// ##############################################################################################
// # Reading one frame buffer pixel                                                             #
// #                                                                                            #
// # A Wii frame buffer pixel (640x456) maps to a texel of the sideways target; only its cache  #
// # line is read. The depth buffer runs the other way from the Wii's, so the value is turned   #
// # back.                                                                                      #
// ##############################################################################################
int hostGfxPeekEfb(unsigned short x, unsigned short y, int depth, unsigned long* pValue) {
    if (pValue == NULL || x >= 640 || y >= 456) {
        return 0;
    }

    beginFrame();
    if (sSkipFrame) {
        *pValue = depth ? 0 : ((sClearColor & 0xFF) << 24) | ((sClearColor >> 8) & 0x00FFFFFF);
        return 1;
    }

    // The copy of a finished frame is read (efbReadSource): the draws of this one need not
    // reach the GPU first, so the render worker goes on meanwhile. (A frame split and a
    // C3D_FrameSync here waited up to 16 ms for the next vblank, before CIA 0.12.2.)
    sEfbReads++;

    u32 targetWidth = 240;
    u32 targetHeight = 400;
    u32 column = targetWidth - 1 - (u32)y * targetWidth / 456;
    u32 row = (u32)x * targetHeight / 640;
    u32 stride = sTarget->frameBuf.width;
    u32 offset = ((row / 8) * (stride / 8) + column / 8) * 64 + mortonOffset(column & 7, row & 7);

    const u32* source = efbReadSource(depth);
    // Only the cache line of the texel is read. Through the kernel: the GSP service is a request to
    // another process. A homebrew launcher's title may not have this call.
    // Never asked of GSP for the render target in VRAM, the source of a frame with no copy of
    // the last one: a real Old 3DS, started from the homebrew launcher, stalled GSP's GPU queue
    // in its first 3D title frame, always at its third command list (CIA 0.25.3 to 0.25.12).
    if (envIsHomebrew()) {
        if (source == (const u32*)sEfbCopy[0] || source == (const u32*)sEfbCopy[1]) {
            GSPGPU_InvalidateDataCache((void*)((u32)&source[offset] & ~31u), 32);
        }
    } else {
        svcInvalidateProcessDataCache(CUR_PROCESS_HANDLE, (u32)&source[offset] & ~31u, 32);
    }
    if (depth) {
        u32 depthValue = source[offset] & 0x00FFFFFF;
        *pValue = 0x00FFFFFF - depthValue;
    } else {
        u32 rgba = source[offset];
        *pValue = ((rgba & 0xFF) << 24) | ((rgba >> 8) & 0x00FFFFFF);
    }
    return 1;
}

// ##############################################################################################
// # EFB copies                                                                                 #
// #                                                                                            #
// # The Wii copies part of the frame buffer into a texture (bloom, water, captures); here the  #
// # GPU copies whole tiles of the render target into a texture, queued after the drawing so    #
// # far.                                                                                       #
// ##############################################################################################
// The render target (240x400, the screen on its side) is RGBA8 in 8x8 tiles of 256 bytes,
// stored tile row by tile row along its 400-pixel side: frame buffer x goes along target
// rows (y = x * 400 / 640), frame buffer y along target columns, reversed (x = 240 - y * 240
// / 456). A copy takes whole tiles: the tile rectangle covering the copy goes into the top
// left of a power-of-two texture, with GX_TextureCopy queued after the drawing so far.
// NULL when nothing was copied; `reuse` then stays the caller's, with its last image.
void* hostGfxCaptureToTexture(void* reuse, float x0, float y0, float x1, float y1, float* coeffs) {
    beginFrame();
    if (coeffs == NULL || sSkipFrame) {
        return NULL;
    }

    const u32 targetWidth = 240;
    const u32 targetHeight = 400;
    x0 = x0 < 0.0f ? 0.0f : x0;
    y0 = y0 < 0.0f ? 0.0f : y0;
    x1 = x1 > 640.0f ? 640.0f : x1;
    y1 = y1 > 456.0f ? 456.0f : y1;
    if (x1 <= x0 || y1 <= y0) {
        return NULL;
    }
    const float kx = (float)targetHeight / 640.0f, ky = (float)targetWidth / 456.0f;
    int colLo = (int)(targetWidth - y1 * ky), colHi = (int)(targetWidth - y0 * ky + 0.999f);
    int rowLo = (int)(x0 * kx), rowHi = (int)(x1 * kx + 0.999f);
    colLo = colLo < 0 ? 0 : colLo & ~7;
    rowLo = rowLo < 0 ? 0 : rowLo & ~7;
    colHi = colHi > (int)targetWidth ? (int)targetWidth : (colHi + 7) & ~7;
    rowHi = rowHi > (int)targetHeight ? (int)targetHeight : (rowHi + 7) & ~7;
    if (colHi <= colLo || rowHi <= rowLo) {
        return NULL;
    }
    u32 width = colHi - colLo, height = rowHi - rowLo;
    u32 potW = 8, potH = 8;
    while (potW < width) {
        potW <<= 1;
    }
    while (potH < height) {
        potH <<= 1;
    }

    // The reused texture is released only once its replacement exists: on a failure the caller
    // still holds it, with its last image.
    C3D_Tex* tex = (C3D_Tex*)reuse;
    if (tex == NULL || tex->width != potW || tex->height != potH) {
        C3D_Tex* made = malloc(sizeof(C3D_Tex));
        // Linear memory can be free in total but not in one piece (CIA 0.25.9: 1497 KB free, no
        // 512 KB block, so Dino Piranha's depth of field faded the background to black). As the
        // movie decoder does (movie.c), cached textures the GPU no longer reads are freed one at
        // a time until the copy fits; they are decoded again when drawn.
        // In the video memory first: the copy (512 KB for the whole screen) is written and read
        // back by the GPU in every picture with bloom.
        bool fitted = made != NULL && videoRoomFor(potW * potH * 4) &&
                      C3D_TexInitVRAM(made, potW, potH, GPU_RGBA8);
        fitted = fitted || (made != NULL && C3D_TexInit(made, potW, potH, GPU_RGBA8));
        while (made != NULL && !fitted && rvl3DSFreeOneTexture()) {
            fitted = C3D_TexInit(made, potW, potH, GPU_RGBA8);
        }
        if (!fitted) {
            free(made);
            static int sMemoryReports;
            if (sMemoryReports < 4) {
                sMemoryReports++;
                hostLog("gfx: screen copy refused, no linear memory for a %lux%lu texture (%lu KB free, frame %lu)\n", (unsigned long)potW,
                        (unsigned long)potH, (unsigned long)(linearSpaceFree() / 1024), sFrameNumber);
            }
            return NULL;
        }
        C3D_TexSetFilter(made, GPU_LINEAR, GPU_LINEAR);
        C3D_TexSetWrap(made, GPU_CLAMP_TO_EDGE, GPU_CLAMP_TO_EDGE);
        if (tex != NULL) {
            hostGfxTextureDestroy(tex);
        }
        tex = made;
    }

    RenderOp* op = newOp(OP_COPY);  // after the draws so far
    op->copy = (ScreenCopy){(u8*)tex->data, (u32)rowLo, (u32)colLo, width, height, potW, potH};
    submitOp();

    // Texel (column n, memory row m) is sampled at u = n / potW, v = 1 - m / potH.
    coeffs[0] = (targetWidth - y0 * ky - colLo) / potW;
    coeffs[1] = -(y1 - y0) * ky / potW;
    coeffs[2] = 1.0f - (x0 * kx - rowLo) / potH;
    coeffs[3] = -(x1 - x0) * kx / potH;
    return tex;
}

// The worker's side.
static void runCopy(const ScreenCopy* c) {
    // The copy, the edge copies (up to 2 * log2 of the sides) and its list take queue entries,
    // and the frame end four more: with no room the texture keeps its last image.
    if (__C3D_Context.numEntries + 24 > __C3D_Context.maxEntries) {
        static int sQueueReports;
        sCopiesRefused++;
        if (sQueueReports < 4) {
            sQueueReports++;
            hostLog("gfx: screen copy refused, GX queue %u of %u entries\n",
                    __C3D_Context.numEntries, __C3D_Context.maxEntries);
        }
        return;
    }
    endListForCopy();
    const u32 sourceTileWidth = sTarget->frameBuf.width / 8;
    const u32 width = c->width, height = c->height, potW = c->potW, potH = c->potH;
    u32 tiles = width / 8;
    u32 lineBytes = tiles * 256;
    const u32 firstTile = (c->rowLo / 8) * sourceTileWidth + c->colLo / 8;
    u8* src = (u8*)sTarget->frameBuf.colorBuf + firstTile * 256;
    if (sFrameOps.copies++ == 0) {
        sFrameOps.copyIn = osConvertVirtToPhys(src);
        sFrameOps.copyInDim = GX_BUFFER_DIM(lineBytes / 16, (sourceTileWidth - tiles) * 256 / 16);
        sFrameOps.copyOut = osConvertVirtToPhys(c->to);
        sFrameOps.copyOutDim = GX_BUFFER_DIM(lineBytes / 16, (potW / 8 - tiles) * 256 / 16);
        sFrameOps.copySize = lineBytes * (height / 8);
    }
    GX_TextureCopy((u32*)src, GX_BUFFER_DIM(lineBytes / 16, (sourceTileWidth - tiles) * 256 / 16), (u32*)c->to,
                   GX_BUFFER_DIM(lineBytes / 16, (potW / 8 - tiles) * 256 / 16), lineBytes * (height / 8), 8);
    // The texture is larger than the image (power-of-two sides) and its rest is never written:
    // memory of other textures, different every frame (a capture's texture is new each time).
    // Filtering, the bloom's blur taps and water's projected coordinates read past the image's
    // edge there: stale light flickered along the screen's border (Festival) and a black zig-zag
    // crossed the water (0.14.1). GX clamps at the image's edge, so the edge texels are repeated
    // over the rest: texture columns from width, then memory rows from height (the other two
    // edges are the texture's own and clamp). Each copy doubles the repeated part; the queue runs
    // them after the image's copy, in order.
    const u32 texTiles = potW / 8;
    if (width < potW) {
        GX_TextureCopy((u32*)(src + (tiles - 1) * 256), GX_BUFFER_DIM(256 / 16, (sourceTileWidth - 1) * 256 / 16),
                       (u32*)(c->to + tiles * 256), GX_BUFFER_DIM(256 / 16, (texTiles - 1) * 256 / 16),
                       256 * (height / 8), 8);
        for (u32 done = 1; tiles + done < texTiles;) {
            const u32 n = done < texTiles - tiles - done ? done : texTiles - tiles - done;
            GX_TextureCopy((u32*)(c->to + tiles * 256), GX_BUFFER_DIM(n * 256 / 16, (texTiles - n) * 256 / 16),
                           (u32*)(c->to + (tiles + done) * 256), GX_BUFFER_DIM(n * 256 / 16, (texTiles - n) * 256 / 16),
                           n * 256 * (height / 8), 8);
            done += n;
        }
    }
    if (height < potH) {
        const u32 rows = height / 8, texRows = potH / 8, rowBytes = texTiles * 256;
        u8* image = c->to;
        GX_TextureCopy((u32*)(image + (rows - 1) * rowBytes), GX_BUFFER_DIM(rowBytes / 16, 0), (u32*)(image + rows * rowBytes),
                       GX_BUFFER_DIM(rowBytes / 16, 0), rowBytes, 8);
        for (u32 done = 1; rows + done < texRows;) {
            const u32 n = done < texRows - rows - done ? done : texRows - rows - done;
            GX_TextureCopy((u32*)(image + rows * rowBytes), GX_BUFFER_DIM(n * rowBytes / 16, 0),
                           (u32*)(image + (rows + done) * rowBytes), GX_BUFFER_DIM(n * rowBytes / 16, 0), n * rowBytes, 8);
            done += n;
        }
    }
}

// ##############################################################################################
// # Copies that keep their texture                                                             #
// #                                                                                            #
// # MarioShadow and MarioActorSpecialDraw store the result over their texture                  #
// # (sCorner = hostGfxCopyToTexture(sCorner, ...)): a NULL in a frame the renderer skips lost  #
// # the texture without freeing it, linear memory gone for the rest of the game. Here a copy   #
// # that does not happen gives the texture back, with its last image and mapping; only the     #
// # first copy can give NULL.                                                                  #
// ##############################################################################################
void* hostGfxCopyToTexture(void* reuse, float x0, float y0, float x1, float y1, float* coeffs) {
    void* copy = hostGfxCaptureToTexture(reuse, x0, y0, x1, y1, coeffs);
    return copy != NULL ? copy : reuse;
}

// ##############################################################################################
// # Copies into an RGB565 texture                                                              #
// #                                                                                            #
// # The Wii's GXCopyTex converts the frame buffer to the texture's format (the full screen     #
// # blur's 128x64 copy is RGB565). The texture copy here moves bytes only: the region goes     #
// # into an RGBA8 staging texture, a display transfer converts that to RGB565 into a linear    #
// # buffer, and a second one tiles it into the texture (the transfers that send the screen to  #
// # the display and load textures). The queue runs them in order after the copy. The staging  #
// # texture and the linear buffer serve every such copy: each copy's transfers are done before #
// # the next copy's start.                                                                     #
// ##############################################################################################
void* hostGfxCaptureToTextureRgb565(void* reuse, float x0, float y0, float x1, float y1, float* coeffs) {
    static C3D_Tex* sStaging;
    static void* sLinear;
    static u32 sLinearBytes;
    C3D_Tex* staging = (C3D_Tex*)hostGfxCaptureToTexture(sStaging, x0, y0, x1, y1, coeffs);
    if (staging == NULL) {
        return NULL;
    }
    sStaging = staging;
    renderIdle();  // the copy's own commands first: the 2 transfers below are core 0's
    if (sFrameLost || __C3D_Context.numEntries + 4 > __C3D_Context.maxEntries) {
        return NULL;
    }
    const u32 width = staging->width, height = staging->height, bytes = width * height * 2;
    if (sLinearBytes < bytes) {
        // Grown only (the blur's copies are all 128x64): the old buffer is left, as a queued
        // transfer may still read it.
        void* grown = linearAllocFreeingTextures(bytes);
        if (grown == NULL) {
            return NULL;
        }
        sLinear = grown;
        sLinearBytes = bytes;
    }
    C3D_Tex* tex = (C3D_Tex*)reuse;
    if (tex == NULL || tex->width != width || tex->height != height || tex->fmt != GPU_RGB565) {
        C3D_Tex* made = malloc(sizeof(C3D_Tex));
        bool fitted = made != NULL && C3D_TexInit(made, width, height, GPU_RGB565);
        while (made != NULL && !fitted && rvl3DSFreeOneTexture()) {  // as hostGfxCaptureToTexture
            fitted = C3D_TexInit(made, width, height, GPU_RGB565);
        }
        if (!fitted) {
            free(made);
            return NULL;
        }
        C3D_TexSetFilter(made, GPU_LINEAR, GPU_LINEAR);
        C3D_TexSetWrap(made, GPU_CLAMP_TO_EDGE, GPU_CLAMP_TO_EDGE);
        if (tex != NULL) {
            hostGfxTextureDestroy(tex);
        }
        tex = made;
    }
    GX_DisplayTransfer((u32*)staging->data, GX_BUFFER_DIM(width, height), (u32*)sLinear, GX_BUFFER_DIM(width, height),
                       GX_TRANSFER_FLIP_VERT(0) | GX_TRANSFER_OUT_TILED(0) | GX_TRANSFER_RAW_COPY(0) |
                           GX_TRANSFER_IN_FORMAT(GX_TRANSFER_FMT_RGBA8) | GX_TRANSFER_OUT_FORMAT(GX_TRANSFER_FMT_RGB565) |
                           GX_TRANSFER_SCALING(GX_TRANSFER_SCALE_NO));
    GX_DisplayTransfer((u32*)sLinear, GX_BUFFER_DIM(width, height), (u32*)tex->data, GX_BUFFER_DIM(width, height),
                       GX_TRANSFER_FLIP_VERT(0) | GX_TRANSFER_OUT_TILED(1) | GX_TRANSFER_RAW_COPY(0) |
                           GX_TRANSFER_IN_FORMAT(GX_TRANSFER_FMT_RGB565) | GX_TRANSFER_OUT_FORMAT(GX_TRANSFER_FMT_RGB565) |
                           GX_TRANSFER_SCALING(GX_TRANSFER_SCALE_NO));
    return tex;
}

int hostGfxReadRgb565(unsigned x, unsigned y, unsigned width, unsigned height, unsigned short* pixels) {
    if (pixels == NULL || width == 0 || height == 0 || x + width > 640 || y + height > 456) {
        return 0;
    }

    beginFrame();
    if (sSkipFrame) {
        memset(pixels, 0, width * height * sizeof(*pixels));
        return 1;
    }

    renderIdle();
    flushPendingDraw();
    publishWritten();
    flushWrittenData();
    sEfbReads++;

    const u32 targetWidth = 240;
    const u32 targetHeight = 400;
    const u32 stride = sTarget->frameBuf.width;
    const u32 size = C3D_CalcColorBufSize(sTarget->frameBuf.width, sTarget->frameBuf.height, sTarget->frameBuf.colorFmt);
    // The last finished frame, as hostGfxPeekEfb.
    const u32* source = efbReadSource(0);
    GSPGPU_InvalidateDataCache((void*)source, size);

    for (unsigned row = 0; row < height; row++) {
        for (unsigned column = 0; column < width; column++) {
            const u32 fbX = x + column;
            const u32 fbY = y + row;
            const u32 targetColumn = targetWidth - 1 - fbY * targetWidth / 456;
            const u32 targetRow = fbX * targetHeight / 640;
            const u32 offset = ((targetRow / 8) * (stride / 8) + targetColumn / 8) * 64 +
                               mortonOffset(targetColumn & 7, targetRow & 7);
            const u32 rgba = source[offset];
            const u32 red = rgba & 0xFF;
            const u32 green = (rgba >> 8) & 0xFF;
            const u32 blue = (rgba >> 16) & 0xFF;
            pixels[row * width + column] = (unsigned short)(((red >> 3) << 11) | ((green >> 2) << 5) | (blue >> 3));
        }
    }
    return 1;
}

// Saves a texture as it is in memory: its width and height (16 bits each), then its 8x8 tiles.
// Read before the frame queues a new copy into it, so it holds the last frame's finished image.
void hostGfxDumpTexture(void* texture, const char* path) {
    C3D_Tex* tex = (C3D_Tex*)texture;
    beginFrame();
    renderIdle();
    FILE* file = tex != NULL ? fopen(path, "wb") : NULL;
    if (file == NULL) {
        return;
    }
    GSPGPU_InvalidateDataCache(tex->data, tex->size);
    const u16 size[2] = {tex->width, tex->height};
    fwrite(size, sizeof(size), 1, file);
    fwrite(tex->data, tex->size, 1, file);
    fclose(file);
    hostLog("gfx: %ux%u texture saved to %s (frame %lu)\n", size[0], size[1], path,
            sFrameNumber);
}

void hostGfxRequestShot(const char* path) {
    snprintf(sShotNextFrame, sizeof(sShotNextFrame), "%s", path);
}
