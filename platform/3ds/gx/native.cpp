// ##############################################################################################
// # Native J3D drawing                                                                         #
// #                                                                                            #
// # The PC converter (tools/3ds/native) writes, next to every J3D model of the game, an .n3d   #
// # file: its shapes' vertices already decoded, triangle lists, matrix tables and its          #
// # materials compiled into 3DS texture combiner stages (tools/3ds/native/n3d.py and mat.py    #
// # describe the format). ResourceHolder registers each model's .n3d when it creates the       #
// # model, and DrawBufferShapeDrawer draws the model's packets from it: no display list and no #
// # GX command of the model is read (DETAILS.md, section 5).                                   #
// #                                                                                            #
// # Colours, texture numbers, texture matrices and position matrices come from the J3D objects #
// # at draw time, so the game's animations work as on the Wii. Groups of vertices are uploaded #
// # to the GPU's arena once and drawn from there; deferred per-joint texture matrices and CPU  #
// # skinning are computed on the CPU and uploaded for the frame. Packets the renderer cannot   #
// # draw are counted by reason and reported in the log, never dropped silently.                #
// ##############################################################################################

#include "gx_internal.h"
#include "gx_state.h"
#include "host.h"
#include "JUTTexture3DS.hpp"
#include <Game/Map/LightDataHolder.hpp>
#include <Game/Map/LightPointCtrl.hpp>
#include <Game/Util/CameraUtil.hpp>
#include <Game/Util/ModelUtil.hpp>
#include <JSystem/J3DGraphAnimator/J3DModel.hpp>
#include <JSystem/J3DGraphAnimator/J3DModelData.hpp>
#include <JSystem/J3DGraphBase/J3DMaterial.hpp>
#include <JSystem/J3DGraphBase/J3DPacket.hpp>
#include <JSystem/J3DGraphBase/J3DShape.hpp>
#include <JSystem/J3DGraphBase/J3DShapeMtx.hpp>
#include <JSystem/J3DGraphBase/J3DTransform.hpp>
#include <JSystem/J3DGraphBase/J3DSys.hpp>
#include <JSystem/J3DGraphBase/J3DTexture.hpp>
#include <JSystem/J3DGraphBase/J3DVertex.hpp>
#include <JSystem/JKernel/JKRHeap.hpp>
#include <JSystem/JUtility/JUTNameTab.hpp>
#include <revolution/mtx.h>
#include "NativeFur3DS.hpp"
#include "NativeMaterial3DS.hpp"
#include "GXDelta3DS.hpp"
#include "GXToCitro3D.hpp"
#include "TevCompile3DS.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>

extern "C" int rvlDVDEntryRelPath(s32 entry, char* pDst, u32 size);  // dvd.cpp

namespace {

    // ##############################################################################################
    // # The .n3d file in memory                                                                    #
    // #                                                                                            #
    // # A shape's vertex format and groups as the file stores them, the format's constants (which  #
    // # must match n3d.py and mat.py), and the reasons a packet falls back.                        #
    // ##############################################################################################
    struct N3DShape {
        u8 mode, pad;
        u16 groupCount;
        u32 mask;
        u16 stride, pad2;
        f32 radius, box[6];
        u32 groupTable;
        f32 posScale, uvScale;
    };

    struct N3DGroup {
        u16 matrixCount, pad;
        u16 matrices[10];
        u32 vertexCount, vertexOffset, indexCount, indexOffset;
        u32 pad2;  // groups are 0x2C bytes apart in the file
    };

    const u32 kVersion = 17;  // n3d.py VERSION
    const u32 kMaterialSize = 0x14C;
    const u32 kMaxPasses = 6;  // passes of a material after the first (mat.py MAX_PASSES)
    const u32 kStageSize = 28;
    enum {
        ATTR_NRM = 1,
        ATTR_CLR0 = 2,
        ATTR_CLR1 = 4,
        ATTR_TEX0 = 8,
        ATTR_POS_F32 = 1 << 11,
        ATTR_TEXMTX = 1 << 12,
        ATTR_SOURCE_POS = 1 << 13,
        ATTR_NRM_X2 = 1 << 14,  // normals at half scale: the shape has normals longer than 1 (n3d.py)
    };
    enum { REF_FIXED, REF_TEVREG, REF_KONST };
    enum { PART_RGB, PART_ALPHA, PART_R, PART_G, PART_B };

    // Reasons a packet cannot be submitted natively (GXProfile::nativeFallbacks).
    enum {
        FB_NO_FILE,      // no .n3d for the model (or it does not match)
        FB_USER_DATA,    // deferred matrices whose shape data cannot be represented by N3D v4
        FB_MODEL_FLAGS,  // CPU skinning or LOD
        FB_TEXTURE,      // palette texture, or no texture
        FB_SHAPE,        // billboard or matrixless shape
        FB_UPLOAD,       // no room in the vertex arena
        FB_LIGHTS,       // actor-light configuration cannot be represented
        FB_MATERIAL,     // material exceeds the native stage/unit representation
        FB_SUBMIT,       // host rejected a native draw submission
    };

    // ##############################################################################################
    // # Uploaded groups                                                                            #
    // #                                                                                            #
    // # A group's vertices and indices once in the arena (gfx.c), keyed by what the decoding       #
    // # depended on; a few ways per group, since one group can be drawn with different vertex      #
    // # colour sets or unit sources. It is there while the arena holds first with this epoch       #
    // # (hostGfxArenaUse).                                                                         #
    // ##############################################################################################
    struct Upload {
        u32 epoch;
        u32 key;  // what the vertices depend on besides the file: sources of the units, channel
        u32 first;
        u16* indices;
        u32 bounds;  // its GroupBounds (boundsOf), kNoBounds when there was no room
        // What the vertices were decoded with (decodeVertex), for draws that accept another key's
        // vertices (uploadCompatible): colour set, and each unit's source and coordinate set.
        u8 ras;
        u8 row[3];
        u8 coord[3];
        u8 exact;  // a fixed key (fur, simple draws): only that key matches
    };
    // Uploads kept per group and pass slot: one per key. A model drawn in one frame both plainly
    // and with a TEV delta (another colour channel or texture sources) has two sets of vertices;
    // with one entry each draw replaced the other's and uploaded again, every frame, until the
    // arena filled (about 500000 vertices per 100 frames in Rosalina's talk, CIA 0.14.13). Mario's
    // mode draws (J3DModelX) have more keys than entries; most use neither the vertex colours nor
    // texture coordinates, and take the vertices of any upload that matches in what they use
    // (CIA 0.14.15).
    const u32 kUploadWays = 2;
    // A fur layer's vertices (uploadGroup): by the model and the layer's positions, which clones share.
    struct FurUpload {
        const void* model;
        const void* positions;
        u32 shape, group;
        Upload up;
    };
    FurUpload sFurUploads[256];

    // ##############################################################################################
    // # Bounds and runs for the clipper                                                            #
    // #                                                                                            #
    // # Computed once per upload for native_clip.cpp: a sphere per matrix slot, and for large      #
    // # groups a sphere per run of triangles.                                                      #
    // ##############################################################################################
    // Model-space bounding spheres of an uploaded group's vertices, one per matrix slot, for the
    // clipping test of native_clip.cpp. Persistent uploads keep theirs while the arena holds them;
    // transient ones (skinned, deferred texture matrices) for the frame.
    struct GroupBounds {
        u32 first, epoch;  // the upload's
        u32 slotMask;
        f32 spheres[10][4];
        u8 halves[10][4];  // the box inside each sphere (rvlNativeBoxHalves)
        u32 chunkFirst, chunkCount;  // its runs in sChunks (computeChunks), for large persistent groups
    };
    const u32 kNoBounds = 0xFFFFFFFFu;
    const u32 kTransientBounds = 0x80000000u;
    // In pages: 1 table for all of them had to double in 1 piece, which an Old 3DS's heap (1 MB free,
    // in small pieces) did not have. In the Comet Observatory after Gateway Galaxy 6 draws a picture
    // had no bounds, and testing their triangles took 13 ms (CIA 0.25.61).
    const u32 kBoundsPage = 128;
    const u32 kBoundsPages = 64;
    const u32 kTransientBoundCount = 512;
    GroupBounds* sBoundsPages[kBoundsPages];
    u32 sPersistentBoundCount, sPersistentBoundCapacity, sPersistentBoundEpoch;
    // The search for entries of uploads gone (newBounds): where it goes on, how many entries it
    // has not looked at since the last windows went, and how many had gone then.
    u32 sBoundCursor, sBoundsToSearch, sBoundsFreed;
    GroupBounds sTransientBounds[kTransientBoundCount];
    u32 sTransientBoundCount;

    // Uploads that found no room for their bounds, for the log.
    u32 sUnbounded;

    GroupBounds& persistentBounds(u32 index) {
        return sBoundsPages[index / kBoundsPage][index % kBoundsPage];
    }

    const GroupBounds* boundsOf(u32 index) {
        if (index == kNoBounds) {
            return nullptr;
        }
        if (index & kTransientBounds) {
            index &= ~kTransientBounds;
            return index < sTransientBoundCount ? &sTransientBounds[index] : nullptr;
        }
        return index < sPersistentBoundCount ? &persistentBounds(index) : nullptr;
    }

    // A bounds entry for an upload made now; kNoBounds when there is no room (the draw is then
    // always tested triangle by triangle).
    u32 newBounds(bool persistent, u32 first, GroupBounds*& pOut) {
        if (!persistent) {
            if (sTransientBoundCount == kTransientBoundCount) {
                return kNoBounds;
            }
            pOut = &sTransientBounds[sTransientBoundCount];
            return kTransientBounds | sTransientBoundCount++;
        }
        if (sPersistentBoundEpoch != hostGfxArenaEpoch()) {
            sPersistentBoundEpoch = hostGfxArenaEpoch();
            sPersistentBoundCount = 0;
        }
        if (sPersistentBoundCount == sPersistentBoundCapacity) {
            if (sBoundsFreed != hostGfxArenaFreed()) {
                sBoundsFreed = hostGfxArenaFreed();
                sBoundsToSearch = sPersistentBoundCount;
            }
            for (; sBoundsToSearch != 0; sBoundsToSearch--) {
                sBoundCursor = sBoundCursor + 1 < sPersistentBoundCount ? sBoundCursor + 1 : 0;
                GroupBounds& gone = persistentBounds(sBoundCursor);
                if (!hostGfxArenaHolds(gone.first, gone.epoch)) {
                    gone.first = first;
                    gone.epoch = hostGfxArenaEpochOf(first);
                    pOut = &gone;
                    return sBoundCursor;
                }
            }
            const u32 page = sPersistentBoundCapacity / kBoundsPage;
            void* const made = page < kBoundsPages ? malloc(kBoundsPage * sizeof(GroupBounds))
                                                   : nullptr;
            if (made == nullptr) {
                sUnbounded++;
                return kNoBounds;
            }
            sBoundsPages[page] = static_cast< GroupBounds* >(made);
            sPersistentBoundCapacity += kBoundsPage;
        }
        pOut = &persistentBounds(sPersistentBoundCount);
        pOut->first = first;
        pOut->epoch = hostGfxArenaEpochOf(first);
        return sPersistentBoundCount++;
    }

    // Runs of triangles of large persistent groups with their own spheres (RvlNativeChunk): the
    // ground of a scene is one group that crosses the near plane or the guard band in every frame,
    // and testing its runs instead of all its vertices keeps the CPU clipper to the few triangles
    // near the edges. The runs wholly off screen are also left out of a group's GPU draw
    // (native_clip.cpp rvlNativeRunCullSubmit): the cells of a large model, as the file keeps its
    // triangles in places close together. When there is no room, those of uploads gone from the
    // arena go too (dropOldChunks).
    const u32 kChunkMinTriangles = 512;
    const u32 kMaxChunks = 16384;
    RvlNativeChunk* sChunks;
    u32 sChunkCount, sChunkCapacity, sChunkEpoch, sChunksFreed;

    // The fields before tex[1] of vertex i of an upload, whole or compact (gfx.c).
    inline const HostGfxModelVertex& frontOf(const u8* vertices, u32 stride, u32 i) {
        return *reinterpret_cast< const HostGfxModelVertex* >(vertices + i * stride);
    }

    // Moves together the runs of the uploads still in the arena.
    void dropOldChunks() {
        sChunksFreed = hostGfxArenaFreed();
        const u32 size = sChunkCapacity * sizeof(RvlNativeChunk);
        RvlNativeChunk* kept = static_cast< RvlNativeChunk* >(malloc(size));
        if (kept == nullptr) {
            return;
        }
        u32 count = 0;
        for (u32 i = 0; i < sPersistentBoundCount; i++) {
            GroupBounds& b = persistentBounds(i);
            if (b.chunkCount == 0) {
                continue;
            }
            if (!hostGfxArenaHolds(b.first, b.epoch)) {
                b.chunkCount = 0;
                continue;
            }
            memcpy(kept + count, sChunks + b.chunkFirst, b.chunkCount * sizeof(RvlNativeChunk));
            b.chunkFirst = count;
            count += b.chunkCount;
        }
        free(sChunks);
        sChunks = kept;
        sChunkCount = count;
    }

    // canMove: no draw being set up points to runs (submitOwnUnits). Without it a group that
    // finds no room has none.
    void computeChunks(const u8* vertices, u32 stride, u32 base, const u16* indices, u32 indexCount, bool canMove, GroupBounds& b) {
        const u32 triangles = indexCount / 3;
        if (triangles < kChunkMinTriangles) {
            return;
        }
        if (sChunkEpoch != hostGfxArenaEpoch()) {
            sChunkEpoch = hostGfxArenaEpoch();
            sChunkCount = 0;
        }
        const u32 count = (triangles + RVL_NATIVE_CHUNK_TRIANGLES - 1) / RVL_NATIVE_CHUNK_TRIANGLES;
        if (sChunkCount + count > sChunkCapacity) {
            if (!canMove) {
                return;
            }
            // The render worker may still read the runs of a draw handed over (native_submit.cpp).
            hostGfxRenderIdle();
            if (sChunksFreed != hostGfxArenaFreed()) {
                dropOldChunks();
            }
        }
        if (sChunkCount + count > sChunkCapacity) {
            u32 capacity = sChunkCapacity == 0 ? 1024 : sChunkCapacity;
            while (capacity < sChunkCount + count) {
                capacity *= 2;
            }
            if (capacity > kMaxChunks) {
                return;
            }
            RvlNativeChunk* grown = static_cast< RvlNativeChunk* >(realloc(sChunks, capacity * sizeof(RvlNativeChunk)));
            if (grown == nullptr) {
                return;
            }
            sChunks = grown;
            sChunkCapacity = capacity;
        }
        for (u32 c = 0; c < count; c++) {
            RvlNativeChunk& chunk = sChunks[sChunkCount + c];
            const u32 k0 = c * RVL_NATIVE_CHUNK_TRIANGLES * 3;
            const u32 k1 = k0 + RVL_NATIVE_CHUNK_TRIANGLES * 3 < triangles * 3 ? k0 + RVL_NATIVE_CHUNK_TRIANGLES * 3 : triangles * 3;
            f32 lo[3], hi[3];
            u32 row = frontOf(vertices, stride, indices[k0] - base).matrix;
            bool known = row < 28;
            for (u32 k = k0; k < k1 && known; k++) {
                const HostGfxModelVertex& v = frontOf(vertices, stride, indices[k] - base);
                const f32 p[3] = {v.x, v.y, v.z};
                known = v.matrix == row && std::isfinite(p[0]) && std::isfinite(p[1]) && std::isfinite(p[2]);
                for (u32 i = 0; i < 3 && known; i++) {
                    lo[i] = k == k0 || p[i] < lo[i] ? p[i] : lo[i];
                    hi[i] = k == k0 || p[i] > hi[i] ? p[i] : hi[i];
                }
            }
            chunk.row = known ? row : 0xFF;
            f32 r2 = 0.0f, half[3] = {0.0f, 0.0f, 0.0f};
            for (u32 i = 0; i < 3 && known; i++) {
                chunk.sphere[i] = (lo[i] + hi[i]) * 0.5f;
                half[i] = (hi[i] - lo[i]) * 0.5f;
                r2 += half[i] * half[i];
            }
            chunk.sphere[3] = known ? std::sqrt(r2) : 0.0f;
            rvlNativeBoxHalves(half, chunk.sphere[3], chunk.halves);
        }
        b.chunkFirst = sChunkCount;
        b.chunkCount = count;
        sChunkCount += count;
    }

    void computeBounds(const u8* vertices, u32 stride, u32 count, GroupBounds& b) {
        f32 lo[10][3], hi[10][3];
        b.slotMask = 0;
        b.chunkFirst = b.chunkCount = 0;
        for (u32 i = 0; i < count; i++) {
            const HostGfxModelVertex& v = frontOf(vertices, stride, i);
            u32 slot = v.matrix / 3 < 10 ? v.matrix / 3 : 0;
            const f32 p[3] = {v.x, v.y, v.z};
            if (!std::isfinite(p[0]) || !std::isfinite(p[1]) || !std::isfinite(p[2])) {
                // NaN compares false and would be left out of the sphere: with such a vertex the
                // bounds are unknown, and native_clip.cpp tests (and drops) its triangles.
                b.slotMask = 0;
                return;
            }
            if (!(b.slotMask & (1u << slot))) {
                b.slotMask |= 1u << slot;
                for (u32 k = 0; k < 3; k++) {
                    lo[slot][k] = hi[slot][k] = p[k];
                }
                continue;
            }
            for (u32 k = 0; k < 3; k++) {
                lo[slot][k] = p[k] < lo[slot][k] ? p[k] : lo[slot][k];
                hi[slot][k] = p[k] > hi[slot][k] ? p[k] : hi[slot][k];
            }
        }
        for (u32 slot = 0; slot < 10; slot++) {
            if (!(b.slotMask & (1u << slot))) {
                continue;
            }
            f32 r2 = 0.0f, half[3];
            for (u32 k = 0; k < 3; k++) {
                b.spheres[slot][k] = (lo[slot][k] + hi[slot][k]) * 0.5f;
                half[k] = (hi[slot][k] - lo[slot][k]) * 0.5f;
                r2 += half[k] * half[k];
            }
            b.spheres[slot][3] = std::sqrt(r2);
            rvlNativeBoxHalves(half, b.spheres[slot][3], b.halves[slot]);
        }
    }

    bool sSkinning;
    // Positions (and with sSkinNormals normals) read from the model's vertex buffer, as CPU
    // skinning makes them, without skinning's matrices: fur layers (CShader).
    bool sCpuPositions;
    bool sSkinNormals;
    const J3DVertexBuffer* sSkinVertexBuffer;

    // A registered model. Its tables live in one block of the heap the model was created in
    // (freed with it); the block starts with the model's address, checked on every lookup so
    // that a freed block is never used. Vertices and indices stay in the file until uploaded.

    // ##############################################################################################
    // # Registered models                                                                          #
    // #                                                                                            #
    // # One per J3D model data with an .n3d: the file's tables, its uploads, its far model. Models #
    // # are found by their J3DModelData, materials lent between models by their owner.             #
    // ##############################################################################################
    struct NativeModel {
        J3DModelData* model;
        u8* block;
        const N3DShape* shapes;
        u32 shapeCount;
        const N3DGroup* groups;  // all groups, shape by shape
        u32* firstGroup;         // per shape: index of its first group
        u32 manyDrawn;  // shapes (bit) with 2 packets in 1 drawer once (rvlNativeBatchPacket)
        Upload* uploads;         // per group two: the first pass's vertices, a later pass's (own units)
        const u8* materials;
        u32 materialCount;
        const char* path;
        u32 fileSize;  // the .n3d's, for uploadFile
        // The whole .n3d in memory, for models whose vertices are decoded again every frame
        // (skinned, CPU positions, deferred texture matrices): null until first needed.
        u8* raw;
        u32 rawSize;
        // The .n3d and .far read before their first draw ("Reading models early"), or null.
        u32 groupCount;
        u8* early;
        u8* farEarly;
        u32 farEarlySize;
        bool earlyTried, farEarlyTried;
        bool resident;  // was here before this scene: read after the scene's own models
        // The far model (.far next to the .n3d, tools/3ds/native/far.py): the whole model as one
        // draw, for when an instance is small on screen. None when farVertexCount is 0.
        u16 farDrw, farMaterial;
        u32 farVertexCount, farIndexCount;
        f32 farPosScale;
        f32 farSphere[1][4];
        bool farCullNone;
        u8 farPrepared;  // 0: state not built yet, 1: built, 2: unusable
        u32 farColorCtrl, farAmbColor;
        Upload farUpload;
        HostGfxState farState;
        // A far model that stands for some of the materials only, by distance: simplified
        // scenery of the Comet Observatory (struct Scenery). Null for the others.
        struct Scenery* scenery;
        bool isPlanet;  // of the scenery: a galaxy's planet, seen from farther away
        // A decoration of the Comet Observatory (isObservatoryDecor): not drawn while small on
        // screen (rvlNativeDecorHidden). Its sphere holds every shape, in the space of decorDrw.
        bool decor;
        u16 decorDrw;
        f32 decorSphere[4];
        // A planetarium's miniature galaxy (Mini<name>Galaxy): its first upload may wait for a later
        // frame (uploadGroup); every other model's never does.
        bool miniatureGalaxy;
        u8 lensCuts;  // its picture is bent by a lens (lensCutsOf), 0 for every other model
        // Profile (profile=1): the native work of this model's materials and packets since the
        // last log (rvlNativeBegin, rvlNativePacket; ModelDrawTimer below).
        u64 drawTicks;
        u32 drawPackets;
        // Of that work, the time in the submits and their count with the material's later
        // passes: whether a model costs for its passes or its packets' setup (the festival's
        // garden planet, about 0.9 ms a packet on an Old 3DS, a flower 0.28, CIA 0.25.30).
        u64 submitTicks;
        u32 submitDraws;
    };

    // ##############################################################################################
    // # Reading the files                                                                          #
    // #                                                                                            #
    // # The SD card is slow to seek: a raw copy of a model's file in memory serves its transient   #
    // # uploads, and an upload cache keeps whole small files for a scene's first frames, which     #
    // # upload hundreds of groups. Both have a budget and give their memory back.                  #
    // ##############################################################################################
    // Memory the raw .n3d copies may take (malloc). Past it, transient uploads read the card.
    const u32 kRawBudget = 1536 * 1024;
    u32 sRawBytes;

    void releaseRaw(NativeModel& m) {
        if (m.raw != nullptr) {
            free(m.raw);
            sRawBytes -= m.rawSize;
            m.raw = nullptr;
            m.rawSize = 0;
        }
    }

    void* mallocOverEarly(u32 size);

    // The model's .n3d in memory, read on first use; null when it does not fit the budget.
    const u8* rawFile(NativeModel& m) {
        if (m.raw != nullptr) {
            return m.raw;
        }
        if (m.early != nullptr) {
            return nullptr;  // uploadFile has it in memory already
        }
        void* file = hostFileOpen(m.path);
        if (file == nullptr) {
            return nullptr;
        }
        long size = hostFileSize(file);
        if (size > 0 && sRawBytes + static_cast< u32 >(size) <= kRawBudget) {
            m.raw = static_cast< u8* >(mallocOverEarly(size));
            if (m.raw != nullptr && hostFileRead(file, m.raw, size, 0) == size) {
                m.rawSize = static_cast< u32 >(size);
                sRawBytes += m.rawSize;
            } else {
                free(m.raw);
                m.raw = nullptr;
            }
        }
        hostFileClose(file);
        return m.raw;
    }

    // Whole .n3d files kept for a while after an upload of their groups (uploadGroup). The groups
    // of a model upload one after the other, in each pass that draws them; reading each group's
    // vertices and indices from the pack took about 15 ms a group whatever its size (a seek far
    // into a 450 MB file on the card), and a scene's first frames upload hundreds of groups
    // (CIA 0.14.7: 247 groups in 4 s entering the Comet Observatory). A whole file is one read.
    // Files over kUploadFileMax read their groups from the card as before. The cache empties
    // after kUploadIdleFrames frames without uploads, giving the memory back.
    // The memory is the GPU's while it has plenty. The normal heap has about 1 MB free, in pieces:
    // most files found no room there, and on the way back to the Observatory about 200 groups
    // were read one at a time, 9 ms each (Old 3DS, CIA 0.25.61).
    const u32 kUploadCacheBudget = 1024 * 1024;
    const u32 kUploadFileMax = 512 * 1024;
    // N3DS has the room, in the normal heap: its linear heap is in pieces, and a file that found no
    // place there was read group by group (AstroBaseB, 374 KB: 11 reads, 120 ms in one frame).
    const u32 kUploadCacheBudgetNew = 2 * 1024 * 1024;
    const u32 kUploadFileMaxNew = 1024 * 1024;
    const u32 kUploadIdleFrames = 120;
    // Left free of the GPU's memory: more than the textures want (jut_texture.cpp
    // kLinearReserve), so none of them goes for a file.
    const u32 kUploadLinearLeft = 2 * 1024 * 1024;
    struct UploadFile {
        char path[256];
        u8* data;
        u32 size;
        u32 lastUse;
        bool isLinear;
    };
    UploadFile sUploadFiles[16];
    u32 sUploadCacheBytes, sUploadCacheClock, sUploadIdle;
    u32 sUploadFileReads, sUploadFileHits;

    void freeUploadData(u8* data, bool isLinear) {
        if (isLinear) {
            hostLinearFree(data);
        } else {
            free(data);
        }
    }

    void releaseUploadFile(UploadFile& f) {
        freeUploadData(f.data, f.isLinear);
        sUploadCacheBytes -= f.size;
        f.data = nullptr;
        f.size = 0;
    }

    void releaseUploadFiles() {
        for (UploadFile& f : sUploadFiles) {
            if (f.data != nullptr) {
                releaseUploadFile(f);
            }
        }
    }

    u32 sEarlyUsed;  // group uploads from a file read early, since the last log

    // The model's file from the cache, read whole on a miss; null when it is too large or there is
    // no memory for it.
    const u8* uploadFile(const NativeModel& m, u32& size) {
        if (m.early != nullptr) {
            size = m.fileSize;
            sEarlyUsed++;
            return m.early;
        }
        sUploadIdle = 0;
        sUploadCacheClock++;
        for (UploadFile& f : sUploadFiles) {
            if (f.data != nullptr && strcmp(f.path, m.path) == 0) {
                f.lastUse = sUploadCacheClock;
                size = f.size;
                sUploadFileHits++;
                return f.data;
            }
        }
        if (strlen(m.path) >= sizeof(sUploadFiles[0].path)) {
            return nullptr;
        }
        // Too large to keep: not even opened. Opening it only to read its size cost 330 ms a
        // group for a model outside the pack (over 2 MB): 9.8 s for the festival planet's 29
        // groups, in the scene's first frame (Old 3DS, CIA 0.25.44).
        const bool isLowMemory = hostLowMemory() != 0;
        const u32 fileMax = isLowMemory ? kUploadFileMax : kUploadFileMaxNew;
        const u32 cacheBudget = isLowMemory ? kUploadCacheBudget : kUploadCacheBudgetNew;
        if (m.fileSize > fileMax) {
            return nullptr;
        }
        void* file = hostFileOpen(m.path);
        if (file == nullptr) {
            return nullptr;
        }
        const long fileSize = hostFileSize(file);
        u8* data = nullptr;
        bool isLinear = false;
        UploadFile* slot = nullptr;
        if (fileSize > 0 && static_cast< u32 >(fileSize) <= fileMax) {
            // The least recently used files leave until the new one fits the budget and a slot.
            for (;;) {
                UploadFile* lru = nullptr;
                slot = nullptr;
                for (UploadFile& f : sUploadFiles) {
                    if (f.data == nullptr) {
                        slot = &f;
                    } else if (lru == nullptr || f.lastUse < lru->lastUse) {
                        lru = &f;
                    }
                }
                if (slot != nullptr && sUploadCacheBytes + fileSize <= cacheBudget) {
                    break;
                }
                releaseUploadFile(*lru);
            }
            isLinear = isLowMemory && hostGfxLinearFree() >= kUploadLinearLeft + fileSize;
            data = static_cast< u8* >(isLinear ? hostLinearAlloc(fileSize) : mallocOverEarly(fileSize));
            if (data != nullptr && hostFileRead(file, data, fileSize, 0) != fileSize) {
                freeUploadData(data, isLinear);
                data = nullptr;
            }
        }
        hostFileClose(file);
        if (data == nullptr) {
            return nullptr;
        }
        strcpy(slot->path, m.path);
        slot->data = data;
        slot->size = static_cast< u32 >(fileSize);
        slot->lastUse = sUploadCacheClock;
        slot->isLinear = isLinear;
        sUploadCacheBytes += slot->size;
        sUploadFileReads++;
        size = slot->size;
        return data;
    }

    // ##############################################################################################
    // # First uploads spread over frames                                                           #
    // #                                                                                            #
    // # A model's first draw reads its .n3d from the card (uploadFile, rawFile: about 20 ms a      #
    // # file). In a planetarium, the camera's pull-back over the galaxy models drew 25 new models  #
    // # in one frame: 533 ms of reads and a frame of 1.2 s, the camera stopped and then went on    #
    // # all at once (owner, CIA 0.23.3 log). Once a scene has run kUploadSettleFrames frames, a    #
    // # frame reads from the card until kUploadReadBudgetMs have gone: the other new models are    #
    // # not drawn in that frame and come in the next ones, one or two a frame. A scene's first     #
    // # frames, under its fade-in, read everything at once as before.                              #
    // #                                                                                            #
    // # Those frames count only when models are drawn: while a scene loads, the game ends frames   #
    // # with nothing drawn, and in the Comet Observatory they used up the 60 frames before its     #
    // # first, so its models came one a frame (CIA 0.23.9: 5204 put off). A group uploaded before  #
    // # the arena was emptied is never put off (the scene's models come back together).           #
    // #                                                                                            #
    // # Only the miniature galaxies wait: Honey Hive's opening flight, longer than the 60 frames,  #
    // # met its models one a frame too (CIA 0.23.10: 10540 put off), so everything else uploads   #
    // # when first drawn, as before CIA 0.23.8.                                                    #
    // ##############################################################################################
    const u32 kUploadSettleFrames = 60;
    const u32 kUploadReadBudgetMs = 8;
    u32 sFramesSinceScene;
    bool sFrameDrewModels;  // a native draw began this frame (rvlNativeBegin)
    u64 sFrameReadTicks;    // card reads of this frame's uploads
    u32 sDeferredUploads;   // since the last log

    bool uploadFileCached(const NativeModel& m) {
        for (const UploadFile& f : sUploadFiles) {
            if (f.data != nullptr && strcmp(f.path, m.path) == 0) {
                return true;
            }
        }
        return false;
    }

    // A file name mini...galaxy (the converter writes them in lower case): the planetariums'
    // miniature galaxies (ObjectData/Mini<name>Galaxy.arc).
    bool isMiniatureGalaxyPath(const char* path) {
        const char* name = path != nullptr ? strrchr(path, '/') : nullptr;
        name = name != nullptr ? name + 1 : path;
        const char* dot = name != nullptr ? strrchr(name, '.') : nullptr;
        if (dot == nullptr) {
            return false;
        }
        const u32 length = static_cast< u32 >(dot - name);
        return length > 10 && strncmp(name, "mini", 4) == 0 && strncmp(dot - 6, "galaxy", 6) == 0;
    }

    // The 2 models whose picture moves by up to half of it with a second texture's values
    // (native_clip.cpp, "Pictures bent by a lens"), and the pieces a side of their triangles is
    // cut in: with these the picture is 1 or 2 of 255 away from the Wii's, on average.
    u8 lensCutsOf(const char* path) {
        return strstr(path, "/BlackHole.arc/") != nullptr     ? 8
               : strstr(path, "/DimensionAir.arc/") != nullptr ? 4
                                                                : 0;
    }

    bool uploadReadBudgetSpent() {
        return sFramesSinceScene >= kUploadSettleFrames && sFrameReadTicks >= hostGetTickFrequency() * kUploadReadBudgetMs / 1000;
    }

    // Adds the time of an upload that read from the card to the frame's reads.
    struct UploadReadTimer {
        explicit UploadReadTimer(bool on) : mOn(on), mStart(on ? hostGetTick() : 0) {}
        ~UploadReadTimer() {
            if (mOn) {
                sFrameReadTicks += hostGetTick() - mStart;
            }
        }
        bool mOn;
        u64 mStart;
    };

    NativeModel* sModels;
    u32 sModelCount, sModelCapacity;
    u32 sLoaded, sMissing;

    // ##############################################################################################
    // # Reading models early (N3DS)                                                                #
    // #                                                                                            #
    // # A model's first draw waits for the card: 50 to 136 ms in one frame, a small stutter every  #
    // # time something new came into view (0.26.0 log on a N3DSXL, the Observatory and Good Egg).  #
    // # Putting the draw off instead makes models pop in one by one ("First uploads spread over    #
    // # frames"). A New 3DS has about 14 MB of normal heap free and a scene's models are about 7,  #
    // # so the ones that have not been drawn yet are read in the background, starting              #
    // # while the scene loads (fs.c, "Reading early"), and the first draw finds them in memory.    #
    // # Nothing else changes: a model that is not there yet is read when drawn, as before.         #
    // ##############################################################################################
    // Good Egg's own models are 10.7 MB with the far ones, and the ones that are always loaded
    // (powerups, the Observatory) are about 5 more, so those go last.
    const u32 kEarlyBudget = 11 * 1024 * 1024;
    const u32 kEarlyLeftFree = 3 * 1024 * 1024;  // of the normal heap, for everything else
    const u32 kEarlyFirstFrame = 4;    // drawn frames of a scene before the resident ones start
    const u32 kEarlyRetryFrames = 30;  // when there is no room, until it looks again
    // And one free piece of this size: the reads at a draw want a file whole (kUploadFileMaxNew).
    // With 3 MB free in small pieces, one of 603 KB found no place (Good Egg, N3DSXL).
    const u32 kEarlyLeftWhole = 1280 * 1024;
    const u32 kEarlyGiveBack = 2 * 1024 * 1024;  // with less than this free, early files go
    const u32 kEarlyCheckFrames = 8;
    const u32 kEarlyGaveBackFrames = 600;  // until it reads again after that
    u32 sEarlyPause;
    u32 sEarlyTooLarge;  // this look: a file of this size found no room, smaller ones may
    u32 sEarlyBytes, sEarlyFiles, sEarlyWaits, sEarlyNoRoom;
    struct {
        char path[384];
        u8* data;  // null: nothing on its way
        u32 size;
        bool isFar;
    } sEarlyJob;

    void releaseEarly(NativeModel& m) {
        if (m.early != nullptr) {
            free(m.early);
            sEarlyBytes -= m.fileSize;
            m.early = nullptr;
        }
        if (m.farEarly != nullptr) {
            free(m.farEarly);
            sEarlyBytes -= m.farEarlySize;
            m.farEarly = nullptr;
        }
    }

    bool isUploadedWhole(const NativeModel& m) {
        for (u32 g = 0; g < m.groupCount; g++) {
            const Upload* ways = &m.uploads[g * 2 * kUploadWays];
            bool found = false;
            for (u32 w = 0; w < kUploadWays; w++) {
                found = found || ways[w].indices != nullptr;
            }
            if (!found) {
                return false;
            }
        }
        return true;
    }

    // ##############################################################################################
    // # Small helpers                                                                              #
    // #                                                                                            #
    // # Reading the file's little-endian fields, finding models and materials, vertex strides.     #
    // ##############################################################################################
    inline u16 rd16(const u8* p) {
        u16 v;
        memcpy(&v, p, 2);
        return v;
    }

    inline u32 rd32(const u8* p) {
        u32 v;
        memcpy(&v, p, 4);
        return v;
    }

    bool isLive(const NativeModel& n) {
        return n.block != nullptr && rd32(n.block) == reinterpret_cast< u32 >(n.model);
    }

    // Model numbers (plus one) by model data, checked against the model: findModel scanned every
    // native model (163 in the Comet Observatory) for each material drawn and each material
    // snapshot (rvlNativeSnapshot, every object's calcAnim). A stale slot falls back to the scan.
    u16 sModelIndex[256];

    NativeModel* findModel(const J3DModelData* model) {
        // A drawer asks 3 times for the same one, and so do the materials of a model.
        static u32 sLast;
        if (sLast < sModelCount && sModels[sLast].model == model && isLive(sModels[sLast])) {
            return &sModels[sLast];
        }
        const u32 h = reinterpret_cast< u32 >(model) * 0x9E3779B1u >> 24;
        const u32 known = sModelIndex[h];
        if (known != 0 && known - 1 < sModelCount && sModels[known - 1].model == model && isLive(sModels[known - 1])) {
            sLast = known - 1;
            return &sModels[sLast];
        }
        for (u32 i = 0; i < sModelCount; i++) {
            if (sModels[i].model == model && isLive(sModels[i])) {
                sModelIndex[h] = static_cast< u16 >(i + 1);
                sLast = i;
                return &sModels[i];
            }
        }
        return nullptr;
    }

    // The model whose material table holds pMat. A model may draw a material another one lends:
    // MarioActor::copyMaterial gives the face model (MarioFace) Mario's "Face" material, and the
    // face model's own materials name a placeholder texture ("Dummy").
    NativeModel* findMaterialOwner(const J3DMaterial* pMat) {
        for (u32 i = 0; i < sModelCount; i++) {
            const J3DModelData* data = sModels[i].model;
            if (isLive(sModels[i]) && pMat->getIndex() < data->getMaterialNum() &&
                data->getMaterialNodePointer(pMat->getIndex()) == pMat) {
                return &sModels[i];
            }
        }
        return nullptr;
    }

    bool readAt(void* file, void* dst, u32 size, u32 offset) {
        return hostFileRead(file, dst, size, offset) == static_cast< long >(size);
    }

    // ##############################################################################################
    // # A group of a large model                                                                   #
    // #                                                                                            #
    // # A model over kUploadFileMax is not kept in memory (uploadFile). Its groups' vertices and   #
    // # indices, one after the other in the file, were read 16 KB at a time, and each request to   #
    // # the card has a cost of its own: the festival's planet, 2.7 MB in 29 groups, stopped its    #
    // # first frame for 2.5 s (Old 3DS, CIA 0.25.54). Now they come in pieces of up to 256 KB, in  #
    // # memory freed with the reader. Without that memory they are read as before.                 #
    // ##############################################################################################
    struct GroupReader {
        void* file;
        u32 last;        // where the group ends in the file
        u32 room;        // of the piece
        u8* piece;       // the file from start to end
        u32 start, end;

        GroupReader(void* pFile, u32 first, u32 groupEnd)
            : file(pFile), last(groupEnd), room(groupEnd - first), piece(nullptr), start(0),
              end(0) {
            if (room > 256 * 1024) {
                room = 256 * 1024;
            }
            if (file != nullptr && room > 16 * 1024) {
                piece = static_cast< u8* >(mallocOverEarly(room));
            }
        }
        ~GroupReader() { free(piece); }

        bool read(void* dst, u32 size, u32 offset) {
            if (piece == nullptr) {
                return readAt(file, dst, size, offset);
            }
            if (offset < start || offset + size > end) {
                const u32 want = last - offset < room ? last - offset : room;
                start = end = 0;
                if (size > want || !readAt(file, piece, want, offset)) {
                    return false;
                }
                start = offset;
                end = offset + want;
            }
            memcpy(dst, piece + (offset - start), size);
            return true;
        }
    };

    u32 alignUp(u32 v) {
        return (v + 3) & ~3u;
    }

    u16 nativeStride(u32 mask) {
        u32 size = (mask & ATTR_POS_F32) ? 16 : 8;  // position and matrix slot
        if (mask & ATTR_SOURCE_POS) size += 4;      // source VTX1 index (models with animations)
        if (mask & ATTR_NRM) size += 4;
        if (mask & ATTR_CLR0) size += 4;
        if (mask & ATTR_CLR1) size += 4;
        for (u32 t = 0; t < 8; t++) {
            if (mask & (ATTR_TEX0 << t)) size += 4;
        }
        if (mask & ATTR_TEXMTX) size += 8;
        return size <= 0xFFFF ? static_cast<u16>(size) : 0;
    }

    bool supportedComponentType(GXCompType type) {
        return type == GX_F32 || type == GX_U8 || type == GX_S8 || type == GX_U16 || type == GX_S16;
    }

    // ##############################################################################################
    // # Far model files                                                                            #
    // #                                                                                            #
    // # The converter's far.py writes for each model a single-draw stand-in for when it is far     #
    // # away (see Far models below): its header and vertex layout.                                 #
    // ##############################################################################################
    // Far models (far.py): the header, a vertex.
    struct FarHeader {
        char magic[4];
        u32 version;
        u16 drw, material;
        u32 vertexCount, indexCount;
        f32 posScale;
        f32 sphere[4];
        u8 cullNone, scenery, pad[2];
        u32 sourceTriangles;
    };
    struct FarVertex {
        s16 pos[3];
        s8 nrm[3];
        u8 pad;
        u8 rgba[4];
        u8 pad2[2];
    };
    // far.py VERSION. 2: no far model where a triangle covers a texture pattern (Loopdeeloop's race
    // signs lost their checks and arrows far away). Files of version 1 are not used: those models
    // draw whole until the converter writes them again. 3: none for the models the code reshapes
    // (far.py _CODE_MOVED: Hurry-Scurry's vanishing tiles stayed grey and whole far away).
    const u32 kFarVersion = 3;
    static_assert(sizeof(FarHeader) == 0x30 && sizeof(FarVertex) == 16, "far.py HEADER and VERTEX");

    // The model's .far path: its .n3d's with the other extension.
    bool farPath(const NativeModel& n, char (&out)[384]) {
        const size_t length = strlen(n.path);
        if (length < 4 || length >= sizeof(out) || strcmp(n.path + length - 4, ".n3d") != 0) {
            return false;
        }
        memcpy(out, n.path, length - 4);
        strcpy(out + length - 4, ".far");
        return true;
    }

    // Simplified scenery (scenery.py): after the header, which materials are in the far model,
    // its box, and the colour registers whose values tell if it is asleep or awake. A vertex has
    // the awake colour in rgba, the asleep one in pad and pad2.
    struct SceneryRegister {
        u8 material, reg;  // 0 to 2: a combiner register, 4 to 7: a constant colour
        s16 ends[2][3];    // asleep, awake
    };
    struct Scenery {
        u64 materials;
        f32 low[3], high[3];
        u32 registerCount;
        s32 end;  // in the file 0. Then the uploaded colours: 0 asleep, 1 awake, -1 none
    };
    static_assert(sizeof(SceneryRegister) == 14 && sizeof(Scenery) == 0x28, "scenery.py BLOCK");

    // Bytes of the .far before its vertices.
    u32 farHeaderSize(const Scenery* scenery) {
        return sizeof(FarHeader) +
               (scenery == nullptr ? 0
                                   : sizeof(Scenery) +
                                         scenery->registerCount * sizeof(SceneryRegister));
    }

    // The block of an open .far, in the heap of the model's tables. Null when it is not right.
    Scenery* readScenery(void* file, const J3DModelData* pModel) {
        Scenery head;
        if (!readAt(file, &head, sizeof(head), sizeof(FarHeader)) || head.registerCount > 512) {
            return nullptr;
        }
        const u32 size = head.registerCount * sizeof(SceneryRegister);
        Scenery* scenery =
            static_cast< Scenery* >(JKRHeap::alloc(sizeof(Scenery) + size, 8, nullptr));
        if (scenery == nullptr) {
            return nullptr;
        }
        *scenery = head;
        scenery->end = -1;
        SceneryRegister* registers = reinterpret_cast< SceneryRegister* >(scenery + 1);
        bool ok = size == 0 ||
                  readAt(file, registers, size, sizeof(FarHeader) + sizeof(Scenery));
        for (u32 i = 0; ok && i < head.registerCount; i++) {
            ok = registers[i].material < pModel->getMaterialNum() && registers[i].reg < 8 &&
                 registers[i].reg != 3;
        }
        if (!ok) {
            JKRHeap::free(scenery, nullptr);
            return nullptr;
        }
        return scenery;
    }

    // Reads the far model's header, checked against the model; no far model when it does not match.
    void loadFarHeader(NativeModel& n, J3DModelData* pModel) {
        n.scenery = nullptr;
        n.farVertexCount = n.farIndexCount = 0;
        n.farPrepared = 0;
        memset(&n.farUpload, 0, sizeof(n.farUpload));
        char path[384];
        if (!farPath(n, path)) {
            return;
        }
        void* file = hostFileOpen(path);
        if (file == nullptr) {
            return;
        }
        FarHeader h;
        const long size = hostFileSize(file);
        bool ok = size >= static_cast< long >(sizeof(h)) && readAt(file, &h, sizeof(h), 0);
        Scenery* scenery = ok && h.scenery != 0 ? readScenery(file, pModel) : nullptr;
        ok = ok && h.scenery <= 2 && (h.scenery != 0) == (scenery != nullptr);
        hostFileClose(file);
        if (!ok || memcmp(h.magic, "N3DF", 4) != 0 || h.version != kFarVersion || h.vertexCount == 0 || h.vertexCount > 65536 ||
            h.indexCount == 0 || h.indexCount % 3 != 0 || h.indexCount > 0x100000 || h.drw >= pModel->getDrawMtxNum() ||
            pModel->getDrawMtxFlag(h.drw) != 0 || h.material >= pModel->getMaterialNum() ||
            static_cast< u32 >(size) != farHeaderSize(scenery) + h.indexCount * 2 +
                                            h.vertexCount * sizeof(FarVertex)) {
            if (scenery != nullptr) {
                JKRHeap::free(scenery, nullptr);
            }
            return;
        }
        n.scenery = scenery;
        n.isPlanet = h.scenery == 2;
        n.farDrw = h.drw;
        n.farMaterial = h.material;
        n.farVertexCount = h.vertexCount;
        n.farIndexCount = h.indexCount;
        n.farPosScale = h.posScale;
        memcpy(n.farSphere[0], h.sphere, sizeof(h.sphere));
        n.farCullNone = h.cullNone != 0;
    }

    // ##########################################################################################
    // # Decorations of the Comet Observatory                                                   #
    // #                                                                                        #
    // # The Observatory has most of its pieces on screen at once (about 330 draws and 140,000  #
    // # triangles a drawn frame, CIA 0.22.1, after the first Grand Star). Its small            #
    // # decorations are not drawn while they are small on screen (rvlNativeDecorHidden): the  #
    // # domes' star plates and entrances, the gears and ornaments, the countdown plate. They  #
    // # appear as the player comes near (the owner's choice, 23 Nov 2026).                     #
    // ##########################################################################################
    const char* const kObservatoryDecor[] = {"/AstroStarPlate", "/AstroDomeEntrance", "/AstroDecorateParts",
                                             "/AstroCountDownPlate"};

    bool isObservatoryDecor(const char* pPath) {
        if (pPath == nullptr) {
            return false;
        }
        for (const char* name : kObservatoryDecor) {
            if (strstr(pPath, name) != nullptr) {
                return true;
            }
        }
        return false;
    }

    // The sphere around every shape's box (model space, the shapes' own joint: these models have
    // one), and the draw matrix of the first shape's first group, which places it.
    void setDecor(NativeModel& n) {
        n.decor = false;
        if (!isObservatoryDecor(n.path) || n.shapeCount == 0) {
            return;
        }
        f32 low[3] = {1.0e30f, 1.0e30f, 1.0e30f}, high[3] = {-1.0e30f, -1.0e30f, -1.0e30f};
        for (u32 i = 0; i < n.shapeCount; i++) {
            const f32* box = n.shapes[i].box;
            for (u32 k = 0; k < 3; k++) {
                low[k] = box[k] < low[k] ? box[k] : low[k];
                high[k] = box[3 + k] > high[k] ? box[3 + k] : high[k];
            }
        }
        f32 radius = 0.0f;
        for (u32 k = 0; k < 3; k++) {
            n.decorSphere[k] = (low[k] + high[k]) * 0.5f;
            radius += (high[k] - low[k]) * (high[k] - low[k]) * 0.25f;
        }
        n.decorSphere[3] = std::sqrt(radius);
        const N3DGroup& first = n.groups[n.firstGroup[0]];
        n.decorDrw = first.matrixCount != 0 && first.matrices[0] != 0xFFFF ? first.matrices[0] : 0;
        n.decor = std::isfinite(n.decorSphere[3]) && n.decorSphere[3] > 0.0f;
    }

}  // namespace

// ##############################################################################################
// # Registration                                                                               #
// #                                                                                            #
// # ResourceHolder calls rvlNativeRegister for every model it creates: the model's .n3d is     #
// # found next to its archive (rvlNativeSetArchive), read and checked against the model, and   #
// # its far model's header is loaded.                                                          #
// ##############################################################################################
namespace {
    const char* sArchivePath;  // set by ResourceHolderManager::createResourceHolder
}

void rvlNativeSetArchive(const char* pPath) {
    sArchivePath = pPath;
}

void rvlNativeRegister(J3DModelData* pModel, s32 entry, const char* pName) {
    if (pModel == nullptr || pName == nullptr) {
        return;
    }
    char rel[256];
    if (sArchivePath != nullptr) {
        snprintf(rel, sizeof(rel), "%s%s", sArchivePath[0] == '/' ? "" : "/", sArchivePath);
    } else if (entry < 0 || rvlDVDEntryRelPath(entry, rel, sizeof(rel)) < 0) {
        if (sMissing++ < 5) {
            hostLog("native: no archive path for %s\n", pName);
        }
        return;
    }
    const char* dot = strrchr(pName, '.');
    int baseLen = dot != nullptr ? static_cast< int >(dot - pName) : static_cast< int >(strlen(pName));
    char path[384];
    snprintf(path, sizeof(path), "sdmc:/smg/native%s/%.*s.n3d", rel, baseLen, pName);

    void* file = hostFileOpen(path);
    if (file == nullptr) {
        if (sMissing++ < 5) {
            hostLog("native: no %s\n", path);
        }
        return;
    }
    const long fileSizeValue = hostFileSize(file);
    if (fileSizeValue < 0 || static_cast< unsigned long >(fileSizeValue) > 0xFFFFFFFFul) {
        hostFileClose(file);
        return;
    }
    const u32 fileSize = static_cast< u32 >(fileSizeValue);
    const auto inFile = [fileSize](u32 offset, u32 size) {
        return offset <= fileSize && size <= fileSize - offset;
    };
    u8 header[0x1C];
    bool ok = readAt(file, header, sizeof(header), 0);
    u32 shapeCount = ok ? rd32(header + 8) : 0, materialCount = ok ? rd32(header + 16) : 0;
    // Records: the materials, then the records of their later passes.
    u32 recordCount = ok ? rd32(header + 24) : 0;
    if (!ok || memcmp(header, "N3D1", 4) != 0 || rd32(header + 4) != kVersion || shapeCount != pModel->getShapeNum() ||
        materialCount != pModel->getMaterialNum()) {
        hostLog("native: %s does not match its model (file: version %lu, %lu shapes, %lu materials; expected: version %lu, %u shapes, %u "
                "materials)\n",
                path, ok ? rd32(header + 4) : 0, shapeCount, materialCount, kVersion, pModel->getShapeNum(), pModel->getMaterialNum());
        hostFileClose(file);
        return;
    }
    const u32 shapeOffset = rd32(header + 12);
    const u32 materialOffset = rd32(header + 20);
    if (shapeOffset < sizeof(header) || materialOffset < shapeOffset || (shapeOffset & 3) != 0 || (materialOffset & 3) != 0 ||
        shapeCount > (0xFFFFFFFFu / sizeof(N3DShape)) || recordCount < materialCount || recordCount > (0xFFFFFFFFu / kMaterialSize) ||
        !inFile(shapeOffset, shapeCount * sizeof(N3DShape)) || !inFile(materialOffset, recordCount * kMaterialSize)) {
        hostLog("native: %s has invalid table offsets\n", path);
        hostFileClose(file);
        return;
    }

    // Shape table first, to size the block. 3 of the game's models have more than 64 shapes
    // (a room of Battlerock Galaxy has 92): theirs is read to the heap, not to the stack.
    struct ShapeTable {
        N3DShape few[64];
        N3DShape* many;
        ~ShapeTable() { free(many); }
    } table;
    const bool isLong = shapeCount > 64;
    const u32 longSize = isLong ? shapeCount * sizeof(N3DShape) : 0;
    table.many = isLong ? static_cast< N3DShape* >(malloc(longSize)) : nullptr;
    N3DShape* const shapes = isLong ? table.many : table.few;
    if (shapes == nullptr || !readAt(file, shapes, shapeCount * sizeof(N3DShape), shapeOffset)) {
        hostLog("native: %s: the table of %lu shapes could not be read\n", path, shapeCount);
        hostFileClose(file);
        return;
    }
    u32 groupCount = 0;
    for (u32 s = 0; s < shapeCount; s++) {
        const u32 knownMask = ATTR_NRM | ATTR_CLR0 | ATTR_CLR1 | ATTR_POS_F32 | ATTR_TEXMTX | ATTR_SOURCE_POS | ATTR_NRM_X2 |
                              ((ATTR_TEX0 << 8) - ATTR_TEX0);
        if (shapes[s].mode > 3 || shapes[s].mask & ~knownMask || shapes[s].stride != nativeStride(shapes[s].mask) ||
            shapes[s].groupTable < shapeOffset ||
            shapes[s].groupCount > (0xFFFFFFFFu - groupCount) / sizeof(N3DGroup) ||
            !inFile(shapes[s].groupTable, shapes[s].groupCount * sizeof(N3DGroup))) {
            hostLog("native: %s has an invalid shape table\n", path);
            hostFileClose(file);
            return;
        }
        groupCount += shapes[s].groupCount;
    }
    if (groupCount > 0xFFFFFFFFu / (2 * sizeof(Upload)) ||
        shapeCount > (0xFFFFFFFFu - 4 - groupCount * sizeof(N3DGroup)) / 4 ||
        recordCount > (0xFFFFFFFFu - (4 + shapeCount * sizeof(N3DShape) + groupCount * sizeof(N3DGroup) +
                                      (shapeCount + 1) * 4 + groupCount * 2 * kUploadWays * sizeof(Upload))) /
                           kMaterialSize) {
        hostLog("native: %s is too large for native registration\n", path);
        hostFileClose(file);
        return;
    }
    u32 pathSize = alignUp(strlen(path) + 1);
    u32 size = 4 + shapeCount * sizeof(N3DShape) + groupCount * sizeof(N3DGroup) + (shapeCount + 1) * 4 + groupCount * 2 * kUploadWays * sizeof(Upload) +
               recordCount * kMaterialSize + pathSize;
    u8* block = static_cast< u8* >(JKRHeap::alloc(size, 4, nullptr));
    if (block == nullptr) {
        hostLog("native: no memory for %s (%lu bytes)\n", path, size);
        hostFileClose(file);
        return;
    }
    memcpy(block, &pModel, 4);
    u8* p = block + 4;
    N3DShape* outShapes = reinterpret_cast< N3DShape* >(p);
    memcpy(outShapes, shapes, shapeCount * sizeof(N3DShape));
    p += shapeCount * sizeof(N3DShape);
    N3DGroup* groups = reinterpret_cast< N3DGroup* >(p);
    p += groupCount * sizeof(N3DGroup);
    u32* firstGroup = reinterpret_cast< u32* >(p);
    p += (shapeCount + 1) * 4;
    Upload* uploads = reinterpret_cast< Upload* >(p);
    memset(uploads, 0, groupCount * 2 * kUploadWays * sizeof(Upload));
    p += groupCount * 2 * kUploadWays * sizeof(Upload);
    u8* materials = p;
    p += recordCount * kMaterialSize;
    char* storedPath = reinterpret_cast< char* >(p);
    strcpy(storedPath, path);

    u32 g = 0;
    for (u32 s = 0; s < shapeCount && ok; s++) {
        firstGroup[s] = g;
        ok = readAt(file, groups + g, shapes[s].groupCount * sizeof(N3DGroup), shapes[s].groupTable);
        g += shapes[s].groupCount;
    }
    firstGroup[shapeCount] = g;
    ok = ok && readAt(file, materials, recordCount * kMaterialSize, materialOffset);
    hostFileClose(file);
    J3DTexture* modelTextures = pModel->getTexture();
    for (u32 s = 0; ok && s < shapeCount; s++) {
        const N3DShape& shape = outShapes[s];
        for (u32 i = 0; i < shape.groupCount; i++) {
            const N3DGroup& group = groups[firstGroup[s] + i];
            if (group.matrixCount > 10 || group.vertexCount > 65536 || group.indexCount > 0x7FFFFFFFu ||
                (group.indexOffset & 1) != 0 || (group.indexCount != 0 && group.indexCount % 3 != 0) ||
                group.vertexCount > 0xFFFFFFFFu / shape.stride ||
                !inFile(group.vertexOffset, group.vertexCount * static_cast< u32 >(shape.stride)) ||
                !inFile(group.indexOffset, group.indexCount * sizeof(u16))) {
                ok = false;
                break;
            }
            for (u32 m = 0; m < group.matrixCount; m++) {
                if (m == 0 && group.matrices[m] == 0xFFFF) {
                    ok = false;
                    break;
                }
                if (group.matrices[m] != 0xFFFF && group.matrices[m] >= pModel->getDrawMtxNum()) {
                    ok = false;
                    break;
                }
            }
        }
    }
    for (u32 i = 0; ok && i < recordCount; i++) {
        const u8* material = materials + i * kMaterialSize;
        ok = material[0] <= HOST_GFX_STAGES && material[1] <= 3;
        if (ok && material[0x0F] != 0) {
            // A material's later passes: records after the materials (passes have none).
            const u32 first = rd16(material + 0xC6);
            ok = i < materialCount && material[0x0F] <= kMaxPasses && first >= materialCount && first + material[0x0F] <= recordCount;
        }
        for (u32 u = 0; ok && u < 3; u++) {
            const u8* unit = material + 0x10 + u * 4;
            if (u < material[1]) {
                ok = unit[2] < 8 && unit[3] < 8 && rd16(unit) != 0xFFFF &&
                     modelTextures != nullptr && rd16(unit) < modelTextures->getNum();
            } else {
                ok = rd16(unit) == 0xFFFF && unit[2] == 0xFF && unit[3] == 0xFF;
            }
        }
    }
    if (!ok) {
        hostLog("native: %s could not be read\n", path);
        memset(block, 0, 4);
        JKRHeap::free(block, nullptr);
        return;
    }

    // Models whose block was freed (their scene ended) give back their in-memory .n3d.
    for (u32 i = 0; i < sModelCount; i++) {
        if (sModels[i].model == pModel || !isLive(sModels[i])) {
            releaseRaw(sModels[i]);
            releaseEarly(sModels[i]);
        }
    }
    NativeModel* n = nullptr;
    for (u32 i = 0; i < sModelCount && n == nullptr; i++) {
        if (sModels[i].model == pModel || !isLive(sModels[i])) {
            n = &sModels[i];  // the same model again, or a slot whose block was freed
        }
    }
    if (n == nullptr) {
        if (sModelCount == sModelCapacity) {
            u32 capacity = sModelCapacity ? sModelCapacity * 2 : 256;
            NativeModel* grown = static_cast< NativeModel* >(realloc(sModels, capacity * sizeof(NativeModel)));
            if (grown == nullptr) {
                JKRHeap::free(block, nullptr);
                return;
            }
            sModels = grown;
            sModelCapacity = capacity;
        }
        n = &sModels[sModelCount++];
        n->raw = nullptr;
        n->rawSize = 0;
        n->early = nullptr;
        n->farEarly = nullptr;
    }
    n->model = pModel;
    n->drawTicks = 0;
    n->drawPackets = 0;
    n->submitTicks = 0;
    n->submitDraws = 0;
    for (FurUpload& entry : sFurUploads) {
        if (entry.model == n) {
            entry.model = nullptr;  // of the model that had this memory
        }
    }
    n->block = block;
    n->shapes = outShapes;
    n->shapeCount = shapeCount;
    n->groups = groups;
    n->firstGroup = firstGroup;
    n->manyDrawn = 0;
    n->uploads = uploads;
    n->materials = materials;
    n->materialCount = materialCount;
    n->path = storedPath;
    n->fileSize = fileSize;
    n->groupCount = groupCount;
    n->earlyTried = false;
    n->farEarlyTried = false;
    n->resident = false;
    n->miniatureGalaxy = isMiniatureGalaxyPath(storedPath);
    n->lensCuts = lensCutsOf(storedPath);
    loadFarHeader(*n, pModel);
    setDecor(*n);
    sLoaded++;
}

// ##############################################################################################
// # Material values and snapshots                                                              #
// #                                                                                            #
// # The values a material draws with that the game changes at run time (colours, constant      #
// # colours, texture numbers, texture matrices), read from the J3D material at draw time.      #
// # Instances that share model data but animate differently take a snapshot of their values    #
// # (rvlNativeSnapshot) when the game calculates them, since on the Wii each instance records  #
// # its own display list.                                                                      #
// ##############################################################################################
// The tables of functions of the classes the game's materials have (fillValues).
extern "C" const u32 _ZTV13J3DTevBlock16[], _ZTV21J3DColorBlockLightOff[],
    _ZTV20J3DColorBlockLightOn[], _ZTV19J3DTexGenBlockBasic[], _ZTV15J3DTexGenBlock4[];

namespace {

    // The values of a material that change from one model instance to another (colour, texture
    // pattern and texture matrix animations). J3D applies each instance's animations to the
    // shared J3DMaterial just before writing that instance's display list (DisplayListMaker::diff):
    // rvlNativeSnapshot keeps a copy then, and the packets of that instance draw with it.
    struct MatValues {
        u16 texNo[8];
        u16 tevValid, konstValid, colorValid, texMtxValid;
        u16 _18;            // so that the colours lie as in the material's block (fillValues)
        s16 tev[4][4];      // TEV registers C0-C2 (RGBA, signed); the 4th is not used
        u8 konst[4][4];     // konst colours
        u32 matColor[2], ambColor[2];
        f32 texMtx[8][3][4];  // J3D's eight material texture matrices (TEXMTX0-7)
    };

    // J3D exposes eight texture-matrix slots.  The native material format already
    // carries all eight; keeping the snapshot in sync lets animated slots 4-7 use
    // the same Citro3D path instead of silently reverting to identity.
    static const u32 kNativeTexMtxSlots = 8;

    // ##########################################################################################
    // # Reading a material                                                                     #
    // #                                                                                        #
    // # J3D gives each colour, texture number and matrix through a virtual call, 34 of them    #
    // # for a material. Every model of the game has the same classes of blocks (its loader     #
    // # asks for the largest), and those hold the values at fixed places: they are copied from  #
    // # there.                                                                                 #
    // # A block of another class is read through the calls (fillValuesByCalls).                #
    // ##########################################################################################
    // Whether a block is of the class with that table of functions.
    inline bool isOfClass(const void* block, const u32* table) {
        return *static_cast< const u32* const* >(block) == table + 2;
    }

    typedef u32 __attribute__((may_alias)) AnyWord;
    template < u32 kWords >
    struct __attribute__((may_alias)) Words {
        u32 words[kWords];
    };
    // Copies whole words. Both addresses are multiples of 4.
    template < u32 kWords >
    inline void copyWords(void* to, const void* from) {
        *static_cast< Words< kWords >* >(to) = *static_cast< const Words< kWords >* >(from);
    }

    __attribute__((noinline, cold)) void fillValuesByCalls(J3DMaterial* mat, MatValues& v) {
        v.tevValid = v.konstValid = v.colorValid = v.texMtxValid = 0;
        J3DTevBlock* tev = mat->getTevBlock();
        if (tev == nullptr) {
            return;
        }
        for (u32 i = 0; i < 3; i++) {
            const J3DGXColorS10* c = tev->getTevColor(i);
            if (c != nullptr) {
                v.tev[i][0] = c->r, v.tev[i][1] = c->g, v.tev[i][2] = c->b, v.tev[i][3] = c->a;
                v.tevValid |= 1 << i;
            }
        }
        for (u32 i = 0; i < 4; i++) {  // the game's material has 4, and so does konst
            const J3DGXColor* c = tev->getTevKColor(i);
            if (c != nullptr) {
                v.konst[i][0] = c->r, v.konst[i][1] = c->g, v.konst[i][2] = c->b, v.konst[i][3] = c->a;
                v.konstValid |= 1 << i;
            }
        }
        J3DColorBlock* colors = mat->getColorBlock();
        if (colors == nullptr) {
            return;
        }
        for (u32 c = 0; c < 2; c++) {
            const J3DGXColor* mc = colors->getMatColor(c);
            const J3DGXColor* ac = colors->getAmbColor(c);
            if (mc != nullptr) {
                v.matColor[c] = (static_cast< u32 >(mc->r) << 24) | (mc->g << 16) | (mc->b << 8) | mc->a;
                v.colorValid |= 1 << c;
            }
            if (ac != nullptr) {
                v.ambColor[c] = (static_cast< u32 >(ac->r) << 24) | (ac->g << 16) | (ac->b << 8) | ac->a;
                v.colorValid |= 4 << c;
            }
        }
        for (u32 i = 0; i < 8; i++) {
            v.texNo[i] = mat->getTexNo(i);
        }
        for (u32 i = 0; i < kNativeTexMtxSlots; i++) {
            J3DTexMtx* tm = mat->getTexMtx(i);
            if (tm != nullptr) {
                memcpy(v.texMtx[i], tm->getMtx(), sizeof(v.texMtx[i]));
                v.texMtxValid |= 1 << i;
            }
        }
    }

    // What the copies rely on: whole words, and the konst colours after the TEV colours.
    static_assert(offsetof(MatValues, tev) % 4 == 2 &&
                      offsetof(J3DTevBlock16, mTevColor) % 4 == 2 &&
                      offsetof(MatValues, konst) == offsetof(MatValues, tev) + 32 &&
                      offsetof(J3DTevBlock16, mTevKColor) ==
                          offsetof(J3DTevBlock16, mTevColor) + 32 &&
                      offsetof(J3DTevBlock16, mTexNo) % 4 == 0 &&
                      offsetof(J3DColorBlockLightOff, mMatColor) % 4 == 0 &&
                      offsetof(J3DColorBlockLightOn, mMatColor) % 4 == 0 &&
                      offsetof(J3DColorBlockLightOn, mAmbColor) % 4 == 0,
                  "fillValues");

    void fillValues(J3DMaterial* mat, MatValues& v) {
        const J3DTevBlock16* tev = static_cast< const J3DTevBlock16* >(mat->mTevBlock);
        const J3DColorBlock* colors = mat->mColorBlock;
        const J3DTexGenBlockPatched* gens =
            static_cast< const J3DTexGenBlockPatched* >(mat->mTexGenBlock);
        if (tev == nullptr || colors == nullptr || !isOfClass(tev, _ZTV13J3DTevBlock16) ||
            (!isOfClass(gens, _ZTV19J3DTexGenBlockBasic) &&
             !isOfClass(gens, _ZTV15J3DTexGenBlock4))) {
            fillValuesByCalls(mat, v);
            return;
        }
        const J3DGXColor *color, *ambient;
        if (isOfClass(colors, _ZTV21J3DColorBlockLightOff)) {
            color = static_cast< const J3DColorBlockLightOff* >(colors)->mMatColor;
            ambient = nullptr;
        } else if (isOfClass(colors, _ZTV20J3DColorBlockLightOn)) {
            color = static_cast< const J3DColorBlockLightOn* >(colors)->mMatColor;
            ambient = static_cast< const J3DColorBlockLightOn* >(colors)->mAmbColor;
        } else {
            fillValuesByCalls(mat, v);
            return;
        }
        copyWords< 4 >(v.texNo, tev->mTexNo);
        // The 4 TEV colours and the 4 konst colours, one after the other, 2 bytes past a word in
        // the block as in MatValues.
        const u16* from = reinterpret_cast< const u16* >(tev->mTevColor);
        u16* to = reinterpret_cast< u16* >(v.tev);
        to[0] = from[0];
        copyWords< 11 >(to + 1, from + 1);
        to[23] = from[23];
        v.matColor[0] = __builtin_bswap32(reinterpret_cast< const AnyWord* >(color)[0]);
        v.matColor[1] = __builtin_bswap32(reinterpret_cast< const AnyWord* >(color)[1]);
        v.colorValid = 3;
        if (ambient != nullptr) {
            v.ambColor[0] = __builtin_bswap32(reinterpret_cast< const AnyWord* >(ambient)[0]);
            v.ambColor[1] = __builtin_bswap32(reinterpret_cast< const AnyWord* >(ambient)[1]);
            v.colorValid = 15;
        }
        v.tevValid = 7;
        v.konstValid = 15;
        u32 valid = 0;
        for (u32 i = 0; i < kNativeTexMtxSlots; i++) {
            J3DTexMtx* matrix = gens->mTexMtx[i];
            if (matrix != nullptr) {
                copyWords< 12 >(v.texMtx[i], matrix->getMtx());
                valid |= 1 << i;
            }
        }
        v.texMtxValid = valid;
    }

    // Snapshots by (model instance, material), open addressing; an instance draws with its last
    // one until the scene ends (findSnapshot).
    struct Snapshot {
        const J3DModel* model;
        u16 material;
        u32 frame;
        MatValues values;
    };
    // Instances x animated materials of a scene: the Observatory's Lumas, Toads and the rest passed 256,
    // and an instance whose snapshot found no room drew with the shared material's values, another
    // instance's colours (Lumas and the Star Festival's Toads changing colour, CIA 0.19.12).
    const u32 kSnapshots = 1024;  // power of two
    const u32 kSnapshotProbes = 16;
    Snapshot* sSnapshots;
    u32 sFrame;
    u32 sSnapshotMisses;

    u32 snapshotSlot(const J3DModel* model, u16 material) {
        u32 h = reinterpret_cast< u32 >(model) * 2654435761u ^ material * 40503u;
        return (h >> 8) & (kSnapshots - 1);
    }

    const MatValues* findSnapshot(const J3DModel* model, u16 material) {
        if (sSnapshots == nullptr) {
            return nullptr;
        }
        u32 slot = snapshotSlot(model, material);
        for (u32 k = 0; k < kSnapshotProbes; k++) {
            const Snapshot& e = sSnapshots[(slot + k) & (kSnapshots - 1)];
            if (e.model == model && e.material == material) {
                // Kept however old: an instance not calculated in a frame (the game paused, a loop
                // skipped while behind) keeps its last colours, as its display list does on the Wii.
                // With an age limit it took the shared material's values, the last instance's
                // (Toad's starship changing colour in the pause menu, Mario and a penguin turning
                // pale, AppleBerries 10-12 Nov).
                return &e.values;
            }
            if (e.model == nullptr) {
                return nullptr;
            }
        }
        return nullptr;
    }

}  // namespace

namespace {
    // ##############################################################################################
    // # Lower detail models                                                                        #
    // #                                                                                            #
    // # A lower detail model (Middle, Low) draws on the Wii with the display lists of the model it #
    // # follows; here it takes that model's material values.                                       #
    // ##############################################################################################
    // MR::syncMaterialAnimation: a lower detail model draws with the display lists of the model it
    // follows, here with its snapshots. Their own values are the file's (RosettaMiddle's A1 is 0).
    struct SnapshotSource {
        const J3DModel* model;
        const J3DModel* source;
    };
    // Searched to the first free place. With 8 tries the ninth model of a cluster took another's
    // place: at the Star Festival a far Toad drew with another one's texture and colours, which
    // one depending on where the models were in memory (world test, "littlevideo").
    const u32 kFollowed = 512;  // power of two, more than the models of a scene
    SnapshotSource sSnapshotSources[kFollowed];

    u32 followedSlot(const J3DModel* model, u32 k) {
        return ((reinterpret_cast< u32 >(model) * 2654435761u >> 23) + k) & (kFollowed - 1);
    }

    const J3DModel* snapshotOwner(const J3DModel* model) {
        for (u32 k = 0; k < kFollowed; k++) {
            const SnapshotSource& e = sSnapshotSources[followedSlot(model, k)];
            if (e.model == model) {
                return e.source;
            }
            if (e.model == nullptr) {
                break;
            }
        }
        return model;
    }
}  // namespace

namespace {
    // The last colours of each material of a model that lower detail models follow, kept while
    // the snapshots expire: such a model takes a snapshot only while an animation changes it, and
    // is not drawn (nor snapshot) while its lower detail model is. On the Wii that model keeps
    // the instance's own display list, with the colours it was last given: each Luma's colour, a
    // colour animation stopped at its own frame (MR::startBrkAndSetFrame), came back with the
    // shared material's after two frames and changed as Mario moved (CIA 0.19.10).
    struct OwnerColors {
        const J3DModel* model;
        u16 material;
        u16 tevValid, konstValid, colorValid;
        s16 tev[3][4];
        u8 konst[4][4];
        u32 matColor[2], ambColor[2];
    };
    const u32 kOwnerColors = 1024;  // power of two
    OwnerColors* sOwnerColors;
    const J3DModel* sOwnerModels[kFollowed];  // the models lower detail models follow

    u32 ownerSlot(const J3DModel* model, u16 material) {
        return ((reinterpret_cast< u32 >(model) * 2654435761u ^ material * 40503u) >> 6) & (kOwnerColors - 1);
    }

    bool isOwnerModel(const J3DModel* model) {
        for (u32 k = 0; k < kFollowed; k++) {
            const J3DModel* e = sOwnerModels[followedSlot(model, k)];
            if (e == model) {
                return true;
            }
            if (e == nullptr) {
                return false;
            }
        }
        return false;
    }

    void keepOwnerColors(const J3DModel* model, u16 material, const MatValues& v) {
        if (sOwnerColors == nullptr) {
            sOwnerColors = static_cast< OwnerColors* >(calloc(kOwnerColors, sizeof(OwnerColors)));
            if (sOwnerColors == nullptr) {
                return;
            }
        }
        const u32 slot = ownerSlot(model, material);
        OwnerColors* target = &sOwnerColors[(slot + 7) & (kOwnerColors - 1)];
        for (u32 k = 0; k < 8; k++) {
            OwnerColors& e = sOwnerColors[(slot + k) & (kOwnerColors - 1)];
            if ((e.model == model && e.material == material) || e.model == nullptr) {
                target = &e;
                break;
            }
        }
        target->model = model;
        target->material = material;
        target->tevValid = v.tevValid;
        target->konstValid = v.konstValid;
        target->colorValid = v.colorValid;
        memcpy(target->tev, v.tev, sizeof(target->tev));
        memcpy(target->konst, v.konst, sizeof(target->konst));
        memcpy(target->matColor, v.matColor, sizeof(target->matColor));
        memcpy(target->ambColor, v.ambColor, sizeof(target->ambColor));
    }

    const OwnerColors* findOwnerColors(const J3DModel* model, u16 material) {
        if (sOwnerColors == nullptr) {
            return nullptr;
        }
        const u32 slot = ownerSlot(model, material);
        for (u32 k = 0; k < 8; k++) {
            const OwnerColors& e = sOwnerColors[(slot + k) & (kOwnerColors - 1)];
            if (e.model == model && e.material == material) {
                return &e;
            }
            if (e.model == nullptr) {
                return nullptr;
            }
        }
        return nullptr;
    }
}  // namespace

void rvlNativeSyncMaterials(const J3DModel* pModel, const J3DModel* pSource) {
    for (u32 k = 0; k < kFollowed; k++) {
        SnapshotSource& e = sSnapshotSources[followedSlot(pModel, k)];
        if (e.model == nullptr || e.model == pModel) {
            e.model = pModel;
            e.source = pSource;
            break;
        }
    }
    for (u32 k = 0; k < kFollowed; k++) {
        const J3DModel*& e = sOwnerModels[followedSlot(pSource, k)];
        if (e == nullptr || e == pSource) {
            e = pSource;
            break;
        }
    }
}

// ##############################################################################################
// # A new scene (Scene::Scene)                                                                 #
// #                                                                                            #
// # The tables above know models by their address, and a scene's models are never drawn after  #
// # it ends: the next scene's take their memory. A model of the next scene at the address of   #
// # an old lower detail model found that model's entry and read the model it followed, gone:   #
// # in Battlerock with the Daredevil comet its model data was a float, 608.0, and the console   #
// # stopped (public issue #2, Luma dump: data abort in rvlNativePacket, CIA 0.21.4).            #
// ##############################################################################################
extern "C" void rvl3DSForgetMiiIcons();  // rvl/rfl.cpp

void rvlNativeSceneStart() {
    rvl3DSForgetMiiIcons();
    sFramesSinceScene = 0;
    for (u32 i = 0; i < sModelCount; i++) {
        releaseEarly(sModels[i]);  // one on its way is dropped when it arrives (finishEarly)
        sModels[i].earlyTried = false;
        sModels[i].farEarlyTried = false;
        sModels[i].resident = true;
    }
    sEarlyPause = 0;
    // The last scene's models are gone: their vertices leave the arena before this scene's come.
    // HeapMemoryWatcher::destroySceneHeap empties it too, but destroyGameHeap (a scene change that
    // also frees the file cache, as from the Comet Observatory into a planetarium) did not: the
    // planetarium began with about 140000 of the Observatory's vertices, filled the arena and
    // emptied it in its zoom, a frame of 981 ms (CIA 0.23.10).
    hostGfxArenaReset();
    memset(sSnapshotSources, 0, sizeof(sSnapshotSources));
    memset(sOwnerModels, 0, sizeof(sOwnerModels));
    if (sOwnerColors != nullptr) {
        memset(sOwnerColors, 0, kOwnerColors * sizeof(OwnerColors));
    }
    // Snapshots never expire (findSnapshot): a model of the next scene at an old address would
    // take the old model's colours until its own first snapshot.
    if (sSnapshots != nullptr) {
        memset(sSnapshots, 0, kSnapshots * sizeof(Snapshot));
    }
}

void rvlNativeSnapshot(J3DModel* pModel, u16 material) {
    if (pModel == nullptr || pModel->getModelData() == nullptr) {
        return;
    }
    NativeModel* native = findModel(pModel->getModelData());
    if (native == nullptr || material >= native->materialCount) {
        return;
    }
    if (sSnapshots == nullptr) {
        sSnapshots = static_cast< Snapshot* >(calloc(kSnapshots, sizeof(Snapshot)));
        if (sSnapshots == nullptr) {
            return;
        }
    }
    u32 slot = snapshotSlot(pModel, material);
    Snapshot* target = nullptr;
    // This instance's place or a free one; otherwise the oldest place not used in the last two
    // frames (snapshots never expire, rvlNativeSceneStart frees them all).
    Snapshot* oldest = nullptr;
    for (u32 k = 0; k < kSnapshotProbes && target == nullptr; k++) {
        Snapshot& e = sSnapshots[(slot + k) & (kSnapshots - 1)];
        if ((e.model == pModel && e.material == material) || e.model == nullptr) {
            target = &e;
        } else if (sFrame - e.frame > 1 && (oldest == nullptr || e.frame < oldest->frame)) {
            oldest = &e;
        }
    }
    if (target == nullptr) {
        target = oldest;
    }
    if (target == nullptr) {
        sSnapshotMisses++;
        // The colours lower detail models take are kept even so (keepOwnerColors).
        J3DMaterial* materialNode = pModel->getModelData()->getMaterialNodePointer(material);
        if (materialNode != nullptr && isOwnerModel(pModel)) {
            static MatValues sMissed;
            fillValues(materialNode, sMissed);
            keepOwnerColors(pModel, material, sMissed);
        }
        return;
    }
    target->model = pModel;
    target->material = material;
    target->frame = sFrame;
    J3DMaterial* materialNode = pModel->getModelData()->getMaterialNodePointer(material);
    if (materialNode == nullptr) {
        target->model = nullptr;
        target->material = 0;
        target->frame = 0;
        return;
    }
    fillValues(materialNode, target->values);
    if (isOwnerModel(pModel)) {
        keepOwnerColors(pModel, material, target->values);
    }
}

// True when rvlNativeSnapshot has nothing to do for a material whose values are still those of its
// last call (DisplayListMaker::findStillMaterials). Marks the snapshot as used in this frame, as
// rvlNativeSnapshot does, so no other instance takes its place.
bool rvlNativeSnapshotKept(const J3DModel* pModel, u16 material) {
    if (sSnapshots == nullptr) {
        return false;
    }
    const u32 slot = snapshotSlot(pModel, material);
    for (u32 k = 0; k < kSnapshotProbes; k++) {
        Snapshot& e = sSnapshots[(slot + k) & (kSnapshots - 1)];
        if (e.model == pModel && e.material == material) {
            if (isOwnerModel(pModel) && findOwnerColors(pModel, material) == nullptr) {
                return false;
            }
            e.frame = sFrame;
            return true;
        }
        if (e.model == nullptr) {
            return false;
        }
    }
    return false;
}

// A shape of a model drawn with one view matrix for all its matrix slots: the Wii's
// GXLoadPosMtxImm before calling the shape's display list (Plant's leaves).
namespace {
    const f32 (*sOverrideMatrix)[4];
    const f32 (*sTexMtxOverride)[4];
}

void rvlNativeSetTexMtxOverride(const f32 (*pTexMtx)[4]) {
    sTexMtxOverride = pTexMtx;
}


bool rvlNativeBegin(J3DMaterial* pMat, J3DShapePacket* pFirst, bool userData);
bool rvlNativePacket(J3DShapePacket* pPacket, const ActorLightInfo* pActorLight, bool materialAmbient);
bool rvlNativePacket(J3DShapePacket* pPacket, const ActorLightInfo* pActorLight) {
    return rvlNativePacket(pPacket, pActorLight, false);
}
const ActorLightInfo* rvlNativeLoadedLight();

bool rvlNativeDrawShape(J3DModel* pModel, u32 shapeIndex, const f32 (*pViewMtx)[4]) {
    if (pModel == nullptr || shapeIndex >= pModel->getModelData()->getShapeNum()) {
        return false;
    }
    J3DShapePacket* packet = pModel->getShapePacket(static_cast< u16 >(shapeIndex));
    if (packet == nullptr || packet->mpShape == nullptr || packet->mpShape->getMaterial() == nullptr) {
        return false;
    }
    Mtx* base = packet->getBaseMtxPtr();
    packet->setBaseMtxPtr(const_cast< Mtx* >(reinterpret_cast< const Mtx* >(pViewMtx)));
    sOverrideMatrix = pViewMtx;
    bool submitted = rvlNativeBegin(packet->mpShape->getMaterial(), packet, false) &&
                     rvlNativePacket(packet, rvlNativeLoadedLight());  // the light loaded last, as GX
    sOverrideMatrix = nullptr;
    packet->setBaseMtxPtr(base);
    return submitted;
}

namespace {

    // Gives the file that has arrived to its model, if it's still there. False: still reading.
    bool finishEarly() {
        if (sEarlyJob.data == nullptr) {
            return true;
        }
        const int state = hostEarlyReadState();
        if (state == 2) {
            return false;
        }
        u8* data = sEarlyJob.data;
        sEarlyJob.data = nullptr;
        for (u32 i = 0; state == 1 && i < sModelCount; i++) {
            NativeModel& m = sModels[i];
            char farName[384];
            if (!isLive(m) || (sEarlyJob.isFar ? m.farEarly : m.early) != nullptr ||
                (sEarlyJob.isFar ? !farPath(m, farName) || strcmp(farName, sEarlyJob.path) != 0
                                 : m.fileSize != sEarlyJob.size || strcmp(m.path, sEarlyJob.path) != 0)) {
                continue;
            }
            if (sEarlyJob.isFar) {
                m.farEarly = data;
                m.farEarlySize = sEarlyJob.size;
            } else {
                m.early = data;
            }
            sEarlyBytes += sEarlyJob.size;
            sEarlyFiles++;
            return true;
        }
        free(data);
        return true;
    }

    // About to draw a model for the first time: when its file is on its way, the rest of that
    // read is shorter than starting over.
    void waitForEarly(const char* path) {
        if (sEarlyJob.data == nullptr || strcmp(path, sEarlyJob.path) != 0) {
            return;
        }
        sEarlyWaits++;
        const u64 start = hostGetTick();
        while (!finishEarly() && hostGetTick() - start < hostGetTickFrequency()) {
            hostSleepMicroseconds(200);
        }
    }

    // The early files of a model that is on the GPU already. False when it had none.
    bool releaseUploadedEarly(NativeModel& m) {
        bool freed = false;
        if (m.early != nullptr && isUploadedWhole(m)) {
            free(m.early);
            sEarlyBytes -= m.fileSize;
            m.early = nullptr;
            freed = true;
        }
        if (m.farEarly != nullptr && m.farUpload.indices != nullptr) {
            free(m.farEarly);
            sEarlyBytes -= m.farEarlySize;
            m.farEarly = nullptr;
            freed = true;
        }
        return freed;
    }

    bool hasEarlyRoom(u32 size) {
        return sEarlyBytes + size <= kEarlyBudget && hostGetFreeMemory() >= size + kEarlyLeftFree;
    }

    u8* takeEarlyMemory(u32 size) {
        if (!hasEarlyRoom(size)) {
            return nullptr;
        }
        void* data = malloc(size);
        void* whole = data != nullptr ? malloc(kEarlyLeftWhole) : nullptr;
        if (whole == nullptr) {
            free(data);
            return nullptr;
        }
        free(whole);
        return static_cast< u8* >(data);
    }

    enum { EARLY_STARTED, EARLY_NO_ROOM, EARLY_SKIPPED };

    u32 startEarly(const char* path, u32 size, bool isFar, bool resident) {
        const size_t length = strnlen(path, sizeof(sEarlyJob.path));
        if (size == 0 || length == sizeof(sEarlyJob.path)) {
            return EARLY_SKIPPED;
        }
        u8* data = takeEarlyMemory(size);
        // Models already on the GPU don't need their copies any more.
        for (u32 i = 0; i < sModelCount && data == nullptr; i++) {
            if (releaseUploadedEarly(sModels[i])) {
                data = takeEarlyMemory(size);
            }
        }
        // And what was here before the scene makes room for the scene's own.
        for (u32 i = 0; i < sModelCount && !resident && data == nullptr; i++) {
            NativeModel& m = sModels[i];
            if (m.resident && (m.early != nullptr || m.farEarly != nullptr)) {
                releaseEarly(m);
                data = takeEarlyMemory(size);
            }
        }
        if (data == nullptr) {
            sEarlyNoRoom++;
            return EARLY_NO_ROOM;
        }
        if (!hostEarlyReadStart(path, data, size)) {
            free(data);
            return EARLY_SKIPPED;
        }
        memcpy(sEarlyJob.path, path, length + 1);
        sEarlyJob.data = data;
        sEarlyJob.size = size;
        sEarlyJob.isFar = isFar;
        return EARLY_STARTED;
    }

    // The game needs the memory more: early files leave until leftFree bytes are free. First what
    // was here before the scene, then the scene's far models, then its own. A model without its
    // early file is read at its first draw, as it always was.
    void giveBackEarly(u32 leftFree) {
        for (u32 pass = 0; pass < 3; pass++) {
            for (u32 i = 0; i < sModelCount && sEarlyBytes != 0; i++) {
                NativeModel& m = sModels[i];
                if ((m.early == nullptr && m.farEarly == nullptr) || (pass == 0 && !m.resident)) {
                    continue;
                }
                if (hostGetFreeMemory() >= leftFree) {
                    return;
                }
                if (pass != 1) {
                    releaseEarly(m);
                } else if (m.farEarly != nullptr) {
                    free(m.farEarly);
                    sEarlyBytes -= m.farEarlySize;
                    m.farEarly = nullptr;
                }
            }
        }
    }

    // malloc for a read at a draw: when it finds no place, early files go one by one until it does,
    // the ones already on the GPU first. Only where no early file is in use.
    void* mallocOverEarly(u32 size) {
        void* data = malloc(size);
        if (data != nullptr || sEarlyBytes == 0) {
            return data;
        }
        const u32 before = sEarlyBytes;
        for (u32 pass = 0; pass < 3; pass++) {
            for (u32 i = 0; i < sModelCount && data == nullptr; i++) {
                NativeModel& m = sModels[i];
                if (m.early == nullptr && m.farEarly == nullptr) {
                    continue;
                }
                if (pass == 0) {
                    if (!releaseUploadedEarly(m)) {
                        continue;
                    }
                } else if (pass == 2 || m.resident) {
                    m.earlyTried = m.earlyTried && m.early == nullptr;  // again when there is room
                    m.farEarlyTried = m.farEarlyTried && m.farEarly == nullptr;
                    releaseEarly(m);
                } else {
                    continue;
                }
                data = malloc(size);
            }
        }
        sEarlyPause = kEarlyRetryFrames;
        hostLog("early: no place for %lu KB, %lu of %lu KB of early files freed\n", size / 1024, (before - sEarlyBytes) / 1024, before / 1024);
        return data;
    }

    void watchEarlyMemory() {
        static u32 sFrames;
        if (sEarlyBytes == 0 || ++sFrames < kEarlyCheckFrames) {
            return;
        }
        sFrames = 0;
        const u32 before = hostGetFreeMemory();
        if (before < kEarlyGiveBack) {
            giveBackEarly(kEarlyLeftFree);
            sEarlyPause = kEarlyGaveBackFrames;
            hostLog("early: gave memory back, %lu KB free before, %lu KB now, %lu KB still held\n", before / 1024, hostGetFreeMemory() / 1024, sEarlyBytes / 1024);
        }
    }

    // Starts the next file of this kind nobody has asked for yet. False: go on with the next kind.
    bool startNextEarly(bool resident, bool isFar) {
        for (u32 i = 0; i < sModelCount; i++) {
            NativeModel& m = sModels[i];
            bool& tried = isFar ? m.farEarlyTried : m.earlyTried;
            if (tried || m.resident != resident || !isLive(m)) {
                continue;
            }
            char farName[384];
            const bool wanted = isFar ? m.farEarly == nullptr && m.farVertexCount != 0 && m.farUpload.indices == nullptr && farPath(m, farName)
                                      : m.early == nullptr && m.raw == nullptr && !isUploadedWhole(m);
            u32 result = EARLY_SKIPPED;
            if (wanted) {
                const u32 size = isFar ? farHeaderSize(m.scenery) + m.farVertexCount * sizeof(FarVertex) + m.farIndexCount * 2 : m.fileSize;
                result = size >= sEarlyTooLarge ? EARLY_NO_ROOM : startEarly(isFar ? farName : m.path, size, isFar, resident);
                if (result == EARLY_NO_ROOM) {
                    sEarlyTooLarge = size < sEarlyTooLarge ? size : sEarlyTooLarge;
                    continue;  // not marked: it gets another go once there is room
                }
            }
            tried = true;
            if (result == EARLY_STARTED) {
                return true;
            }
        }
        return false;
    }

    // Once a frame: the scene's own far models (a level's opening shows most of its planets from
    // far away), its models, then everything that was already here. The scene's own start while it
    // is still loading, so its first frames find them; the rest waits for its first frames.
    void readEarly() {
        if (hostLowMemory()) {
            return;
        }
        watchEarlyMemory();
        if (!finishEarly()) {
            return;
        }
        if (sEarlyPause != 0) {
            sEarlyPause--;
            return;
        }
        sEarlyTooLarge = 0xFFFFFFFF;
        if (startNextEarly(false, true) || startNextEarly(false, false)) {
            return;
        }
        // The rest only when nothing of this scene is still waiting for room.
        if (sEarlyTooLarge == 0xFFFFFFFF && sFramesSinceScene >= kEarlyFirstFrame && (startNextEarly(true, false) || startNextEarly(true, true))) {
            return;
        }
        if (sEarlyTooLarge != 0xFFFFFFFF) {
            sEarlyPause = kEarlyRetryFrames;
        }
    }

}  // namespace

// ##############################################################################################
// # Crystals in front of Mario                                                                 #
// #                                                                                            #
// # The small pieces beside a crystal have no collision, so the rays of MarioActor::           #
// # drawSilhouette miss them. The facets' draws (sLens) leave their sphere here in camera      #
// # space, and Mario asks whether 1 of the present or last picture covers a point of his.      #
// ##############################################################################################
namespace {
    struct CrystalSphere {
        f32 centre[3], radius;
        u32 frame;
    };
    CrystalSphere sCrystals[8];
    u32 sCrystalNext;

    void noteCrystal(const RvlNativeDraw& d) {
        if (d.spheres == nullptr || (d.slotMask & 1) == 0) {
            return;
        }
        const f32* s = d.spheres[0];
        const f32(*m)[4] = d.matrices[0];
        CrystalSphere& c = sCrystals[sCrystalNext++ % 8];
        for (u32 r = 0; r < 3; r++) {
            c.centre[r] = m[r][0] * s[0] + m[r][1] * s[1] + m[r][2] * s[2] + m[r][3];
        }
        c.radius = s[3] * sqrtf(m[0][0] * m[0][0] + m[1][0] * m[1][0] + m[2][0] * m[2][0]);
        c.frame = sFrame;
    }
}  // namespace

bool rvlNativeCrystalCovers(const Mtx view, const Vec& rPoint, f32 radius) {
    Vec p;
    PSMTXMultVec(view, &rPoint, &p);
    const f32 length = p.x * p.x + p.y * p.y + p.z * p.z;
    for (const CrystalSphere& c : sCrystals) {
        if (c.radius == 0.0f || sFrame - c.frame > 1 || length == 0.0f) {
            continue;
        }
        // Where the line from the camera to the point passes nearest to the crystal's centre.
        // Past the point by more than half a radius, the crystal is behind Mario.
        const f32 along = (c.centre[0] * p.x + c.centre[1] * p.y + c.centre[2] * p.z) / length;
        const f32 x = c.centre[0] - p.x * along;
        const f32 y = c.centre[1] - p.y * along;
        const f32 z = c.centre[2] - p.z * along;
        const f32 reach = c.radius + radius;
        const bool behind = (along - 1.0f) * sqrtf(length) > c.radius * 0.5f;
        if (along > 0.0f && !behind && x * x + y * y + z * z < reach * reach) {
            return true;
        }
    }
    return false;
}

// ##############################################################################################
// # Frame end                                                                                  #
// #                                                                                            #
// # Called once per frame (native_submit.cpp, rvl3DSEndFrame): resets the frame's viewport and #
// # ages the caches.                                                                           #
// ##############################################################################################
void rvlNativeEndFrame() {
    readEarly();
    static u32 sEarlyLogFrames;
    if (++sEarlyLogFrames >= 300) {
        sEarlyLogFrames = 0;
        hostLog("early: %lu files read, %lu KB held, %lu uploads from them, %lu waited for, %lu with no room, %lu KB heap free\n",
                sEarlyFiles, sEarlyBytes / 1024, sEarlyUsed, sEarlyWaits, sEarlyNoRoom, hostGetFreeMemory() / 1024);
        sEarlyFiles = sEarlyUsed = sEarlyWaits = sEarlyNoRoom = 0;
    }
    rvlNativeSetViewport(nullptr, nullptr, nullptr);  // MR::drawInitFor2DModel's lasts for the frame
    sFrame++;
    sTransientBoundCount = 0;
    sFrameReadTicks = 0;
    if (sFrameDrewModels && sFramesSinceScene < kUploadSettleFrames) {
        sFramesSinceScene++;
    }
    sFrameDrewModels = false;
    if (sUploadCacheBytes != 0 && ++sUploadIdle >= kUploadIdleFrames) {
        releaseUploadFiles();
    }
}

namespace {

    // ##############################################################################################
    // # Fog, colours and vertex decoding                                                           #
    // #                                                                                            #
    // # The material's fog as GX registers (gfx.c builds the table from them), constant colours    #
    // # and registers from the material record's references, and the decoding of one stored vertex #
    // # into the GPU's vertex.                                                                     #
    // ##############################################################################################
    // GXSetFog's register values (RVL_SDK GXPixel.c): the form HostGfxState carries fog in
    // (gfx.c applyFog decodes it). The range adjustment table is not represented.
    void encodeFog(const J3DFogInfo& f, HostGfxState& st) {
        const u32 type = f.mType;
        if ((type & 7) == 0) {
            return;  // GX_FOG_NONE
        }
        const u32 fsel = type & 7, proj = (type >> 3) & 1;
        f32 a, c;
        u32 bMantissa = 0, bShift = 0;
        if (proj) {
            if (f.mFarZ == f.mNearZ || f.mEndZ == f.mStartZ) {
                a = c = 0.0f;
            } else {
                const f32 range = 1.0f / (f.mEndZ - f.mStartZ);
                a = (f.mFarZ - f.mNearZ) * range;
                c = (f.mStartZ - f.mNearZ) * range;
            }
        } else {
            f32 A, B, C;
            if (f.mFarZ == f.mNearZ || f.mEndZ == f.mStartZ) {
                A = 0.0f;
                B = 0.5f;
                C = 0.0f;
            } else {
                A = (f.mFarZ * f.mNearZ) / ((f.mFarZ - f.mNearZ) * (f.mEndZ - f.mStartZ));
                B = f.mFarZ / (f.mFarZ - f.mNearZ);
                C = f.mStartZ / (f.mEndZ - f.mStartZ);
            }
            f32 mantissa = B;
            s32 exponent = 0;
            while (mantissa > 1.0f) {
                mantissa /= 2;
                exponent++;
            }
            while (mantissa > 0 && mantissa < 0.5f) {
                mantissa *= 2;
                exponent--;
            }
            a = A / static_cast< f32 >(1 << (exponent + 1));
            bMantissa = static_cast< u32 >(mantissa * 8388638);
            bShift = static_cast< u32 >(exponent + 1);
            c = C;
        }
        u32 aBits, cBits;
        memcpy(&aBits, &a, sizeof(aBits));
        memcpy(&cBits, &c, sizeof(cBits));
        st.fogParamA = ((aBits >> 12) & 0x7FF) | (((aBits >> 23) & 0xFF) << 11) | ((aBits >> 31) << 19);
        st.fogParamB = bMantissa & 0xFFFFFF;
        st.fogParamShift = bShift & 0x1F;
        st.fogParamC = ((cBits >> 12) & 0x7FF) | (((cBits >> 23) & 0xFF) << 11) | ((cBits >> 31) << 19) | (proj << 20) | (fsel << 21);
        st.fogColor = (static_cast< u32 >(f.mColor.r) << 16) | (static_cast< u32 >(f.mColor.g) << 8) | f.mColor.b;
    }

    // The material being drawn (rvlNativeBegin), shared by its packets.
    NativeModel* sModel;
    const u8* sMat;
    bool sCullAll;
    HostGfxState sState;
    // Its later passes (mat.py compile_material): their records and states.
    u32 sPassCount;
    const u8* sPassRecords[kMaxPasses];
    u8 sPassChannels[kMaxPasses];  // rasterized channel of each pass
    // A pass with units of its own (mat.py own_unit: a fourth texture in one of them): 1, or 2 when
    // its texture is missing (the pass is left out); 0 the first pass's units.
    u8 sPassOwnUnits[kMaxPasses];
    u8 sPassCaptureMask[kMaxPasses];        // captureMask and captureMap of a pass with units of its own
    f32 sPassCaptureMap[kMaxPasses][3][4];
    HostGfxState sPassStates[kMaxPasses];
    bool sPassIdle[kMaxPasses];  // changes no pixel with the constants it has now (isIdlePass)
    // GXSetZCompLoc(GX_TRUE) of the material (record byte 0x0D): with an alpha test and depth
    // writes, the Wii writes the depth of the pixels the test then discards. Such a draw goes as a
    // depth-only draw without the test, then the material on the depths it left (depthFirst).
    bool sZCompBefore;
    HostGfxState sDepthOnlyState, sDepthEqualState;
    // mat.FLAG_ALPHA_SPLIT: GX's two alpha comparisons pass both ends of the range ("A <= a or
    // A >= b"); the group is drawn again with the record's second test (0x14A, 0x14B). The two
    // tests pass different values, so each pixel is drawn once.
    bool sAlphaSplit;
    u8 sAlphaSplitFunc, sAlphaSplitRef;
    HostGfxState sAlphaSplitState;
    RvlNativeDraw sDraw;
    u32 sUploadKey;
    bool sUploadKeyExact;  // the key is a fixed one (fur, simple draws), not from setupUnits
    bool sHasUserData;
    u8 sUnitRow[3];  // generation source of each unit (0 position, 1 normal, 5 + n texture set n)
    u8 sUnitCoord[3];  // source texture-coordinate set used by each unit
    u8 sUnitMap[3];    // texture map (material texture slot) each unit samples
    // GX changes over the material (rvlNativeSetDelta): the draw's combiners replaced by the
    // delta's stage, and a constant final alpha (-1: none).
    const RvlGXDelta* sDelta;
    bool sDeltaStages;
    s32 sDeltaAlpha = -1;
    u8 sUnitStq[3], sUnitAbc1[3];
    bool sDeferredTexMtx, sDeferredTexInvalid;
    u32 sDeferredMatrixCount, sDeferredTexGenCount;
    Mtx sDeferredTexMatrices[10][8];
    // Optional profiling for the direct J3D path; reset and reported every GX profile window.
    u64 sNativeSetupTicks, sNativeSubmitTicks;
    u32 sNativeSubmitCalls;
    // Group uploads (uploadGroup) since the last log: persistent and transient ones, their
    // vertices, and the time spent in them (cache hits included).
    u32 sPersistentUploads, sTransientUploads, sUploadedVertices;
    // Persistent uploads for a second key beside a current one, and those that replaced a current one.
    u32 sSecondKeyUploads, sReplacedKeyUploads;
    // Draws that used another key's vertices (uploadCompatible).
    u32 sCompatibleUploads;
    u64 sUploadTicks;
    u64 sUploadFileTicks;  // reading whole .n3d files, part of the uploads
    u32 sSubmittedTriangles;
    const f32 kIdentity[3][4] = {{1, 0, 0, 0}, {0, 1, 0, 0}, {0, 0, 1, 0}};

    u32 packColor(const GXColor& c) {
        return (static_cast< u32 >(c.r) << 24) | (c.g << 16) | (c.b << 8) | c.a;
    }

    s32 clampByte(s32 v) {
        return v < 0 ? 0 : v > 255 ? 255 : v;
    }

    s32 refComponent(s32 value, u8 negate) {
        switch (negate) {
        case 1:
            return clampByte(-value);
        case 2:
            return value & 0xFF;
        case 3:
            return clampByte(value + 128);
        case 4:
            return clampByte(value - 255);
        case 5:
            return clampByte((value - 255) >> 1);
        case 6:
            return clampByte(-value >> 1);
        default:
            return clampByte(value);
        }
    }

    // A combiner constant half from its reference (mat.py): the material's current colours.
    bool refValue(const MatValues& v, const u8* ref, s32* rgba) {
        u8 kind = ref[0], index = ref[1], part = ref[2], negate = ref[3];
        s32 c[4];
        if (kind == REF_TEVREG && index >= 1 && index <= 3 && (v.tevValid & (1 << (index - 1)))) {
            const s16* color = v.tev[index - 1];
            c[0] = color[0], c[1] = color[1], c[2] = color[2], c[3] = color[3];
        } else if (kind == REF_KONST && index <= 3 && (v.konstValid & (1 << index))) {
            const u8* color = v.konst[index];
            c[0] = color[0], c[1] = color[1], c[2] = color[2], c[3] = color[3];
        } else {
            return false;
        }
        // negate 2: a TEV register read as input a, b or c, whose low 8 bits the TEV uses;
        // negate 3: the value plus 128, added with GPU_ADD_SIGNED; negate 4: its part over 255,
        // negate 5: half of it, added after the clamped value; negate 6: half the value negated
        // (mat.py).
        if (part == PART_RGB) {
            for (u32 i = 0; i < 3; i++) {
                rgba[i] = refComponent(c[i], negate);
            }
        } else {
            rgba[0] = rgba[1] = rgba[2] = refComponent(c[part == PART_ALPHA ? 3 : part - PART_R], negate);
        }
        return true;
    }

    // XF channel control word (GXSetChanCtrl) from a J3DColorChanInfo.
    u32 channelControl(const u8* info) {
        u32 enable = info[0] & 1, matSrc = info[1] & 1, mask = info[2], diffuse = info[3] & 3, attn = info[4], ambSrc = info[5] & 1;
        if (attn == 0) {  // GX_AF_SPEC
            diffuse = 0;
        }
        u32 attnEnable = attn != 2 ? 1 : 0, attnSelect = attn != 0 ? 1 : 0;
        return matSrc | (enable << 1) | ((mask & 0xF) << 2) | (ambSrc << 6) | (diffuse << 7) | (attnEnable << 9) | (attnSelect << 10) |
               (((mask >> 4) & 0xF) << 11);
    }

    // Decodes one stored vertex (see n3d.py) into the GPU path's vertex.
    void decodeVertex(const N3DShape& s, const u8* v, u32 ras, HostGfxModelVertex& o) {
        u32 mask = s.mask;
        u32 off;
        u8 slot;
        if (mask & ATTR_POS_F32) {
            memcpy(&o.x, v, 12);
            slot = v[12];
            off = 16;
        } else {
            s16 p[3];
            memcpy(p, v, 6);
            o.x = p[0] * s.posScale;
            o.y = p[1] * s.posScale;
            o.z = p[2] * s.posScale;
            slot = v[6];
            off = 8;
        }
        u32 sourcePos = 0;
        if (mask & ATTR_SOURCE_POS) {
            memcpy(&sourcePos, v + off, sizeof(sourcePos));
            off += sizeof(sourcePos);
        }
        f32 nrm[3] = {0.0f, 0.0f, 1.0f};
        if (mask & ATTR_NRM) {
            const s8* q = reinterpret_cast< const s8* >(v + off);
            const f32 step = (mask & ATTR_NRM_X2) ? 2.0f / 127.0f : 1.0f / 127.0f;
            nrm[0] = q[0] * step;
            nrm[1] = q[1] * step;
            nrm[2] = q[2] * step;
            off += 4;
        }
        o.nx = nrm[0];
        o.ny = nrm[1];
        o.nz = nrm[2];
        if (sSkinning || sCpuPositions) {
            if (sSkinVertexBuffer == nullptr) {
                sDeferredTexInvalid = true;
                return;
            }
            const J3DVertexData* vd = sSkinVertexBuffer->getVertexData();
            const void* positions = sSkinVertexBuffer->getCurrentVtxPos();
            if (vd == nullptr || positions == nullptr || sourcePos >= vd->getVtxNum()) {
                sDeferredTexInvalid = true;
                return;
            }
            if (sSkinNormals) {
                const void* normals = sSkinVertexBuffer->getCurrentVtxNrm();
                if (normals == nullptr) {
                    sDeferredTexInvalid = true;
                    return;
                }
                const f32* n = static_cast<const f32*>(normals) + sourcePos * 3;
                o.nx = n[0];
                o.ny = n[1];
                o.nz = n[2];
            }
            if (sCpuPositions) {
                // CShader writes the layers big-endian, as the model's arrays (FurShader.cpp). They
                // are s16 or f32 (FurCtrl::setupFur).
                const u8* b = static_cast<const u8*>(positions);
                f32 p[3];
                if (vd->getVtxPosType() == GX_F32) {
                    b += sourcePos * 12;
                    for (u32 i = 0; i < 3; i++, b += 4) {
                        const u32 bits = (static_cast<u32>(b[0]) << 24) | (static_cast<u32>(b[1]) << 16) | (static_cast<u32>(b[2]) << 8) | b[3];
                        memcpy(&p[i], &bits, sizeof(bits));
                    }
                } else {
                    const f32 scale = 1.0f / static_cast<f32>(1 << vd->getVtxPosFrac());
                    b += sourcePos * 6;
                    for (u32 i = 0; i < 3; i++, b += 2) {
                        p[i] = static_cast<s16>((b[0] << 8) | b[1]) * scale;
                    }
                }
                o.x = p[0];
                o.y = p[1];
                o.z = p[2];
            } else if (vd->getVtxPosType() == GX_F32) {
                const f32* p = static_cast<const f32*>(positions) + sourcePos * 3;
                o.x = p[0];
                o.y = p[1];
                o.z = p[2];
            } else {
                const f32 scale = 1.0f / static_cast<f32>(1 << vd->getVtxPosFrac());
                switch (vd->getVtxPosType()) {
                case GX_U8: {
                    const u8* p = static_cast<const u8*>(positions) + sourcePos * 3;
                    o.x = p[0] * scale;
                    o.y = p[1] * scale;
                    o.z = p[2] * scale;
                    break;
                }
                case GX_S8: {
                    const s8* p = static_cast<const s8*>(positions) + sourcePos * 3;
                    o.x = p[0] * scale;
                    o.y = p[1] * scale;
                    o.z = p[2] * scale;
                    break;
                }
                case GX_U16: {
                    const u16* p = static_cast<const u16*>(positions) + sourcePos * 3;
                    o.x = p[0] * scale;
                    o.y = p[1] * scale;
                    o.z = p[2] * scale;
                    break;
                }
                default: {
                    const s16* p = static_cast<const s16*>(positions) + sourcePos * 3;
                    o.x = p[0] * scale;
                    o.y = p[1] * scale;
                    o.z = p[2] * scale;
                    break;
                }
                }
            }
            if (sSkinNormals && vd->getVtxNrmType() != GX_F32) {
                const f32 scale = 1.0f / static_cast<f32>(1 << vd->getVtxNrmFrac());
                const void* normalData = sSkinVertexBuffer->getCurrentVtxNrm();
                switch (vd->getVtxNrmType()) {
                case GX_U8: {
                    const u8* n = static_cast<const u8*>(normalData) + sourcePos * 3;
                    o.nx = n[0] * scale;
                    o.ny = n[1] * scale;
                    o.nz = n[2] * scale;
                    break;
                }
                case GX_S8: {
                    const s8* n = static_cast<const s8*>(normalData) + sourcePos * 3;
                    o.nx = n[0] * scale;
                    o.ny = n[1] * scale;
                    o.nz = n[2] * scale;
                    break;
                }
                case GX_U16: {
                    const u16* n = static_cast<const u16*>(normalData) + sourcePos * 3;
                    o.nx = n[0] * scale;
                    o.ny = n[1] * scale;
                    o.nz = n[2] * scale;
                    break;
                }
                default: {
                    const s16* n = static_cast<const s16*>(normalData) + sourcePos * 3;
                    o.nx = n[0] * scale;
                    o.ny = n[1] * scale;
                    o.nz = n[2] * scale;
                    break;
                }
                }
                const f32 length = std::sqrt(o.nx * o.nx + o.ny * o.ny + o.nz * o.nz);
                if (length > 0.000001f) {
                    o.nx /= length;
                    o.ny /= length;
                    o.nz /= length;
                }
            }
            // Skinned positions take one matrix; a fur layer's stay on their joints.
            if (sSkinning) {
                slot = 0;
            }
        }
        static const u8 kWhite[4] = {255, 255, 255, 255};
        const u8* clr0 = kWhite;
        const u8* clr1 = kWhite;
        if (mask & ATTR_CLR0) {
            clr0 = v + off;
            off += 4;
        }
        if (mask & ATTR_CLR1) {
            clr1 = v + off;
            off += 4;
        }
        memcpy(o.rgba, ras == 1 ? clr1 : clr0, 4);
        f32 tex[8][2] = {};
        for (u32 t = 0; t < 8; t++) {
            if (mask & (ATTR_TEX0 << t)) {
                s16 q[2];
                memcpy(q, v + off, 4);
                tex[t][0] = q[0] * s.uvScale;
                tex[t][1] = q[1] * s.uvScale;
                off += 4;
            }
        }
        u8 texMtx[8] = {};
        if (mask & ATTR_TEXMTX) {
            memcpy(texMtx, v + off, sizeof(texMtx));
        }
        o.matrix = static_cast< u8 >(slot * 3);
        o.texRow[0] = o.texRow[1] = o.texRow[2] = 0;
        for (u32 u = 0; u < 3; u++) {
            o.texRow[u] = (mask & ATTR_TEXMTX) ? texMtx[sUnitCoord[u]] : 0;
            u8 row = sUnitRow[u];
            if (row == 0) {
                o.tex[u][0] = o.x, o.tex[u][1] = o.y, o.tex[u][2] = o.z;
            } else if (row == 1) {
                o.tex[u][0] = o.nx, o.tex[u][1] = o.ny, o.tex[u][2] = o.nz;  // skinned, if they are
            } else if (row >= 5 && row < 13) {
                o.tex[u][0] = tex[row - 5][0], o.tex[u][1] = tex[row - 5][1], o.tex[u][2] = 1.0f;
            } else {
                o.tex[u][0] = o.tex[u][1] = 0.0f, o.tex[u][2] = 1.0f;
            }
            if (sDeferredTexMtx && u < sDraw.unitCount) {
                u8 matrixIndex = texMtx[sUnitCoord[u]];
                if (matrixIndex < 30 || matrixIndex >= 60 || (matrixIndex - 30) % 3 != 0 || sUnitCoord[u] >= sDeferredTexGenCount) {
                    sDeferredTexInvalid = true;
                    o.tex[u][0] = o.tex[u][1] = 0.0f;
                    o.tex[u][2] = 1.0f;
                    continue;
                }
                u32 matrixSlot = (matrixIndex - 30) / 3;
                if (matrixSlot >= sDeferredMatrixCount) {
                    sDeferredTexInvalid = true;
                    o.tex[u][0] = o.tex[u][1] = 0.0f;
                    o.tex[u][2] = 1.0f;
                    continue;
                }
                f32 input[4] = {o.tex[u][0], o.tex[u][1], o.tex[u][2], 1.0f};
                if (!sUnitAbc1[u]) {
                    input[2] = 1.0f;
                }
                const Mtx& m = sDeferredTexMatrices[matrixSlot][sUnitCoord[u]];
                f32 ss = m[0][0] * input[0] + m[0][1] * input[1] + m[0][2] * input[2] + m[0][3];
                f32 tt = m[1][0] * input[0] + m[1][1] * input[1] + m[1][2] * input[2] + m[1][3];
                if (sUnitStq[u]) {
                    f32 q = m[2][0] * input[0] + m[2][1] * input[1] + m[2][2] * input[2] + m[2][3];
                    if (q != 0.0f) {
                        ss /= q;
                        tt /= q;
                    } else {
                        ss = tt = 0.0f;
                    }
                }
                o.tex[u][0] = ss;
                o.tex[u][1] = tt;
                o.tex[u][2] = 1.0f;
            }
        }
    }

    // ##############################################################################################
    // # Uploading a group                                                                          #
    // #                                                                                            #
    // # A group's vertices decoded into the arena: persistent for static groups, for the frame     #
    // # when they depend on per-frame data (skinning, deferred texture matrices). When every part  #
    // # of the arena is in use the upload fails, the arena is emptied at the next frame, and the   #
    // # group uploads again then.                                                                  #
    // ##############################################################################################
    // Whether an upload's vertices serve the current draw although its key differs: they differ
    // only in the colour set and the units' sources (decodeVertex), so the draw must not read
    // the vertex colours of another set, and each of its units must have the same source.
    bool uploadCompatible(const Upload& up, const N3DShape& s) {
        if (sUploadKeyExact || up.exact) {
            return false;
        }
        const RvlNativeDraw& d = sDraw;
        if (d.rasChannel <= 1 && up.ras != d.rasChannel) {
            // Colour from the vertex as material, or as ambient of a lit channel.
            const u32 c = d.colorCtrl[d.rasChannel], a = d.alphaCtrl[d.rasChannel];
            const bool colour = (c & 1) || ((c & 2) && (c & 0x40)) || (a & 1) || ((a & 2) && (a & 0x40));
            if (colour) {
                return false;
            }
        }
        for (u32 u = 0; u < d.unitCount && u < 3; u++) {
            if (up.row[u] != sUnitRow[u] || ((s.mask & ATTR_TEXMTX) && up.coord[u] != sUnitCoord[u])) {
                return false;
            }
        }
        return true;
    }

    // Static J3D groups stay in the persistent arena. Deferred texture matrices vary by packet
    // and frame, so those vertices and indices use the current frame's transient buffers.
    // Slot 1 holds the vertices of a later pass whose units generate coordinates from other vertex
    // data than the first pass's (sPassOwnUnits).
    bool uploadGroup(NativeModel& n, u32 shapeIndex, u32 g, Upload*& pOut, u32 slot = 0) {
        Upload* ways = &n.uploads[((n.firstGroup[shapeIndex] + g) * 2 + slot) * kUploadWays];
        auto current = [](const Upload& w) {
            return w.indices != nullptr && hostGfxArenaHolds(w.first, w.epoch) != 0;
        };
        // A fur layer's positions are made once (FurCtrl::calcLayerForm): it stays with the static
        // groups, under its own entry, as a model's groups have room for one set of vertices. Ten
        // layers a frame in the transient vertices (11130 on Dino Piranha's planet) left the HUD,
        // drawn last, without any (CIA 0.17.1).
        FurUpload* fur = nullptr;
        if (sCpuPositions && !sSkinning && !sDeferredTexMtx) {
            const void* positions = sSkinVertexBuffer != nullptr ? sSkinVertexBuffer->getCurrentVtxPos() : nullptr;
            FurUpload* stale = nullptr;
            for (FurUpload& entry : sFurUploads) {
                if (entry.model == &n && entry.positions == positions && entry.shape == shapeIndex && entry.group == g && current(entry.up)) {
                    hostGfxArenaUse(entry.up.first, entry.up.epoch);
                    pOut = &entry.up;
                    return true;
                }
                if (stale == nullptr && !current(entry.up)) {
                    stale = &entry;
                }
            }
            fur = stale;
            if (fur != nullptr) {
                fur->model = &n;
                fur->positions = positions;
                fur->shape = shapeIndex;
                fur->group = g;
            }
        }
        const bool cpuVertices = (sSkinning || sCpuPositions) && fur == nullptr;
        const bool persistent = !sDeferredTexMtx && !cpuVertices && fur == nullptr;
        if (persistent) {
            for (u32 w = 0; w < kUploadWays; w++) {
                if (ways[w].key == sUploadKey && ways[w].indices != nullptr &&
                    hostGfxArenaUse(ways[w].first, ways[w].epoch)) {
                    pOut = &ways[w];
                    return true;
                }
            }
            for (u32 w = 0; w < kUploadWays; w++) {
                if (current(ways[w]) && uploadCompatible(ways[w], n.shapes[shapeIndex])) {
                    hostGfxArenaUse(ways[w].first, ways[w].epoch);
                    pOut = &ways[w];
                    sCompatibleUploads++;
                    return true;
                }
            }
        }
        // The entry to fill: a free or stale one, else the last (the first keys stay).
        u32 way = kUploadWays - 1;
        if (persistent) {
            for (u32 w = 0; w < kUploadWays; w++) {
                if (!current(ways[w])) {
                    way = w;
                    break;
                }
            }
            u32 others = 0;
            for (u32 w = 0; w < kUploadWays; w++) {
                others += w != way && current(ways[w]) ? 1 : 0;
            }
            if (current(ways[way])) {
                sReplacedKeyUploads++;
            } else if (others != 0) {
                sSecondKeyUploads++;
            }
        }
        Upload& up = fur != nullptr ? fur->up : ways[way];
        // Uploaded before and gone from the arena: read below whatever the budget.
        const bool uploadedBefore = persistent && up.indices != nullptr;
        pOut = &up;
        up.epoch = 0;
        up.key = 0;
        up.first = 0;
        up.indices = nullptr;
        up.bounds = kNoBounds;
        const N3DShape& s = n.shapes[shapeIndex];
        const N3DGroup& grp = n.groups[n.firstGroup[shapeIndex] + g];
        static u8 sChunk[16384];
        if (s.stride == 0 || s.stride > sizeof(sChunk)) {
            return false;
        }
        // Transient uploads come back every frame: they read the .n3d from memory (rawFile), not
        // the card (an open and reads per draw and frame before CIA 0.11.5).
        // A model's groups upload one after the other: its file stays open between them.
        // Past this frame's card reads, a model not in memory waits for a later frame (above).
        waitForEarly(n.path);
        const bool inMemory = n.early != nullptr || (sDeferredTexMtx || cpuVertices ? n.raw != nullptr : uploadFileCached(n));
        if (!inMemory && !uploadedBefore && n.miniatureGalaxy && uploadReadBudgetSpent()) {
            sDeferredUploads++;
            return false;
        }
        UploadReadTimer readTimer(!inMemory);
        const u8* raw = sDeferredTexMtx || cpuVertices ? rawFile(n) : nullptr;
        u32 rawSize = raw != nullptr ? n.rawSize : 0;
        if (raw == nullptr) {
            const u64 fileStart = hostGetTick();
            raw = uploadFile(n, rawSize);
            sUploadFileTicks += hostGetTick() - fileStart;
        }
        static void* sOpenFile;
        static char sOpenPath[256];  // a copy: a freed model's path memory may hold another's
        if (raw == nullptr && (sOpenFile == nullptr || strcmp(sOpenPath, n.path) != 0)) {
            if (sOpenFile != nullptr) {
                hostFileClose(sOpenFile);
            }
            sOpenFile = hostFileOpen(n.path);
            strncpy(sOpenPath, n.path, sizeof(sOpenPath) - 1);
        }
        void* file = raw == nullptr ? sOpenFile : nullptr;
        if (raw == nullptr && file == nullptr) {
            return false;
        }
        const u32 verticesEnd = grp.vertexOffset + grp.vertexCount * s.stride;
        const u32 indicesEnd = grp.indexOffset + grp.indexCount * 2;
        const u32 groupEnd = indicesEnd > verticesEnd ? indicesEnd : verticesEnd;
        GroupReader reader(file, grp.vertexOffset, groupEnd);
        auto read = [&](void* dst, u32 size, u32 offset) {
            if (raw == nullptr) {
                return reader.read(dst, size, offset);
            }
            if (offset > rawSize || size > rawSize - offset) {
                return false;
            }
            memcpy(dst, raw + offset, size);
            return true;
        };
        // Persistent vertices whose units 1 and 2 take no input (decodeVertex writes 0, 0, 1 there)
        // go compact (gfx.c): 44 bytes instead of 68, most of the game's.
        const bool compact = persistent && sUnitRow[1] == 0xFF && sUnitRow[2] == 0xFF;
        const bool kept = !sDeferredTexMtx && !cpuVertices;
        u8* outBytes = nullptr;
        u16* indices = nullptr;
        u32 first;
        if (kept) {
            first = hostGfxArenaAllocKept(grp.vertexCount, grp.indexCount, compact, &outBytes,
                                          &indices);
        } else {
            HostGfxModelVertex* frames = nullptr;
            first = hostGfxArenaAlloc(grp.vertexCount, HOST_GFX_ARENA_MODEL_FRAME, &frames);
            outBytes = reinterpret_cast< u8* >(frames);
            indices = first != HOST_GFX_NO_ARENA ? hostGfxIndexAllocTransient(grp.indexCount)
                                                 : nullptr;
        }
        HostGfxModelVertex* const out = reinterpret_cast< HostGfxModelVertex* >(outBytes);
        if (first == HOST_GFX_NO_ARENA) {
            return false;
        }
        const u32 outStride = compact ? HOST_GFX_COMPACT_VERTEX : sizeof(HostGfxModelVertex);
        if (indices == nullptr) {
            return false;
        }
        u32 perChunk = sizeof(sChunk) / s.stride;
        bool ok = true;
        for (u32 i = 0; i < grp.vertexCount && ok; i += perChunk) {
            u32 count = grp.vertexCount - i < perChunk ? grp.vertexCount - i : perChunk;
            ok = read(sChunk, count * s.stride, grp.vertexOffset + i * s.stride);
            for (u32 k = 0; k < count && ok; k++) {
                if (compact) {
                    HostGfxModelVertex whole;
                    decodeVertex(s, sChunk + k * s.stride, sDraw.rasChannel, whole);
                    memcpy(outBytes + (i + k) * HOST_GFX_COMPACT_VERTEX, &whole, HOST_GFX_COMPACT_VERTEX);
                } else {
                    decodeVertex(s, sChunk + k * s.stride, sDraw.rasChannel, out[i + k]);
                }
            }
        }
        // Indices are relative to the start of the arena window the vertices are in (the draw binds
        // that window); an allocation never straddles two windows.
        u32 base = first % 65536;
        if (grp.vertexCount > 65536 - base) {
            return false;
        }
        u32 perIndexChunk = sizeof(sChunk) / 2;
        for (u32 i = 0; i < grp.indexCount && ok; i += perIndexChunk) {
            u32 count = grp.indexCount - i < perIndexChunk ? grp.indexCount - i : perIndexChunk;
            ok = read(sChunk, count * 2, grp.indexOffset + i * 2);
            const u16* src = reinterpret_cast< const u16* >(sChunk);
            for (u32 k = 0; k < count; k++) {
                if (src[k] >= grp.vertexCount) {
                    ok = false;
                    break;
                }
                indices[i + k] = static_cast< u16 >(base + src[k]);
            }
        }
        if (!ok || sDeferredTexInvalid) {
            return false;
        }
        GroupBounds* bounds = nullptr;
        up.bounds = newBounds(kept, first, bounds);
        if (bounds != nullptr) {
            computeBounds(outBytes, outStride, grp.vertexCount, *bounds);
            // Only the New 3DS's draws read the runs (runJob in native_submit.cpp).
            if (kept && !OLD3DS_LIGHT_MODE()) {
                computeChunks(outBytes, outStride, base, indices, grp.indexCount, slot == 0,
                              *bounds);
            }
        }
        up.epoch = hostGfxArenaEpochOf(first);
        up.key = sUploadKey;
        up.ras = static_cast< u8 >(sDraw.rasChannel);
        memcpy(up.row, sUnitRow, 3);
        memcpy(up.coord, sUnitCoord, 3);
        up.exact = sUploadKeyExact ? 1 : 0;
        up.first = first;
        up.indices = indices;
        (sDeferredTexMtx || cpuVertices ? sTransientUploads : sPersistentUploads)++;
        sUploadedVertices += grp.vertexCount;
        return true;
    }

    enum {
        SHAPE_BAD_INDEX,
        SHAPE_NO_MATRIX,
        SHAPE_MISSING_MATRIX_TABLE,
    };

    // ##############################################################################################
    // # Fallbacks                                                                                  #
    // #                                                                                            #
    // # Counting why a packet or a shape was not drawn, for the log.                               #
    // ##############################################################################################
    bool fallback(u32 reason) {
        gGXProfile.nativeFallbacks[reason]++;
        return false;
    }

    bool fallbackShape(u32 reason) {
        gGXProfile.nativeShapeFallbacks[reason]++;
        return fallback(FB_SHAPE);
    }

}  // namespace

namespace {

    MatValues sLive;               // the shared material's values (liveValues)
    bool sIsLiveRead;
    const J3DMaterial* sBegunMaterial;  // that material
    const MatValues* sApplied;     // the values the state holds now
    J3DTexture* sTextures;
    s8 sGenTexMtx[3];              // per unit: texture matrix 0-3, -1 identity

    // ##############################################################################################
    // # Material records into pixel state                                                          #
    // #                                                                                            #
    // # mat.py compiled each material into combiner stages, constants, blending and tests; here a  #
    // # record becomes the draw's HostGfxState, with the run-time values of the material laid over #
    // # it (applyValues). A material with more stages than the PICA has draws in several passes.   #
    // ##############################################################################################
    // The shared material's values, read when the first draw asks for them. Most packets have
    // values of their own (findSnapshot): reading and applying these before each material was
    // half of the work on values (the Comet Observatory, 1/20 of a picture's time).
    const MatValues& liveValues() {
        if (!sIsLiveRead) {
            fillValues(sBegunMaterial, sLive);
            sIsLiveRead = true;
        }
        return sLive;
    }

    // The combiner stages of a material record (mat.py), without their constants.
    void loadStages(const u8* m, HostGfxState& st) {
        st.stageCount = m[0] > HOST_GFX_STAGES ? HOST_GFX_STAGES : m[0];
        for (u32 i = 0; i < st.stageCount; i++) {
            const u8* s = m + 0x1C + i * kStageSize;
            HostGfxStage& h = st.stages[i];
            for (u32 k = 0; k < 3; k++) {
                h.colorSrc[k] = s[k];
                h.colorOp[k] = s[3 + k];
                h.alphaSrc[k] = s[6 + k];
                h.alphaOp[k] = s[9 + k];
            }
            h.colorFunc = s[12];
            h.alphaFunc = s[13];
            h.colorScale = s[14];
            h.alphaScale = s[15];
        }
        st.bufferUpdateRgb = m[0x148] & 0xF;
        st.bufferUpdateAlpha = m[0x149] & 0xF;
    }

    // The stage constants of a material record from a set of values.
    void loadConstants(const MatValues& v, const u8* m, HostGfxState& st) {
        for (u32 i = 0; i < st.stageCount; i++) {
            const u8* s = m + 0x1C + i * kStageSize;
            s32 rgba[4] = {s[24], s[25], s[26], s[27]};
            // Most of the constants come from the file: no reference, or one refValue refuses.
            if (s[16] == REF_TEVREG || s[16] == REF_KONST) {
                refValue(v, s + 16, rgba);
            }
            s32 alpha[4];
            if ((s[20] == REF_TEVREG || s[20] == REF_KONST) && refValue(v, s + 20, alpha)) {
                rgba[3] = alpha[0];
            }
            st.stages[i].constant = static_cast< u32 >(rgba[0]) | (rgba[1] << 8) | (rgba[2] << 16) | (static_cast< u32 >(rgba[3]) << 24);
        }
    }

    // ##########################################################################################
    // # Passes that change nothing                                                             #
    // #                                                                                        #
    // # A material that fades to a texture ends in 2 passes: the picture times a constant k,   #
    // # then plus the texture times 1 - k. Rosalina's k is 255 but while she dissolves, and    #
    // # her idle passes were 1/3 of her draws (0.25.61 log: 38 a picture, 16% of the time next #
    // # to her). A later pass writes colours only: with an output of 255 in the first form, or #
    // # 0 in an added or subtracted one, it leaves every pixel as it was.                      #
    // ##########################################################################################
    // Whether input k of a combiner stage is this value in red, green and blue: a constant's.
    bool isInput(const HostGfxStage& h, u32 k, u32 value) {
        const u32 kConstant = 0x0E;  // GPU_CONSTANT
        if (h.colorSrc[k] != kConstant || h.colorOp[k] > 3) {
            return false;
        }
        const u32 alpha = h.constant >> 24;
        const u32 rgb = h.colorOp[k] & 2 ? alpha * 0x010101u : h.constant & 0xFFFFFF;
        return (h.colorOp[k] & 1 ? rgb ^ 0xFFFFFF : rgb) == value * 0x010101u;
    }

    bool isIdlePass(const HostGfxState& st) {
        const u32 kReplace = 0, kModulate = 1;                 // GPU_COMBINEFUNC
        const u32 kAdd = 0, kReverseSubtract = 2;              // GPU_BLENDEQUATION
        const u32 kZero = 0, kOne = 1, kSourceColor = 2;       // GPU_BLENDFACTOR
        const HostGfxStage& h = st.stages[0];
        if (st.stageCount != 1 || (st.writeMask & ~7u) != 0 ||
            (h.colorFunc != kReplace && h.colorFunc != kModulate)) {
            return false;
        }
        const bool isProduct = h.colorFunc == kModulate;
        if (st.blendEquation == kAdd && st.blendSrc == kZero && st.blendDst == kSourceColor) {
            return isInput(h, 0, 255) && (!isProduct || isInput(h, 1, 255));
        }
        return (st.blendEquation == kAdd || st.blendEquation == kReverseSubtract) &&
               st.blendSrc == kOne && st.blendDst == kOne &&
               (isInput(h, 0, 0) || (isProduct && isInput(h, 1, 0)));
    }

    Mtx sViewTexMtx[3];  // of the units with a view (viewTexGen)

    // The texture matrices of the units setupUnits set up, from a set of values.
    void unitMatrices(const MatValues& v) {
        RvlNativeDraw& d = sDraw;
        for (u32 u = 0; u < d.unitCount; u++) {
            s8 t = sGenTexMtx[u];
            if (d.gen[u].view != RvlNativeTexGen::VIEW_NONE) {
                d.gen[u].matrix = &sViewTexMtx[u][0][0];
                continue;
            }
            d.gen[u].matrix = t >= 0 && (v.texMtxValid & (1 << t)) ? &v.texMtx[t][0][0] : &kIdentity[0][0];
            if (sTexMtxOverride != nullptr) {
                d.gen[u].matrix = &sTexMtxOverride[0][0];
            }
        }
    }

    // The Wii's captures are RGB565, their alpha 1; ours keep the render target's, mostly 0. A stage
    // that multiplies by it takes the other factor alone (the visor of Ghostly's racing Boo).
    void opaqueCapture(HostGfxState& st, u32 unit) {
        for (u32 s = 0; s < st.stageCount; s++) {
            HostGfxStage& stage = st.stages[s];
            for (u32 k = 0; k < 2 && stage.alphaFunc == 1; k++) {  // GPU_MODULATE
                if (stage.alphaSrc[k] == 3 + unit && stage.alphaOp[k] == 0) {  // GPU_TEXTURE0, its alpha
                    stage.alphaSrc[0] = stage.alphaSrc[1 - k];
                    stage.alphaOp[0] = stage.alphaOp[1 - k];
                    stage.alphaFunc = 0;  // GPU_REPLACE
                }
            }
        }
    }

    // ##############################################################################################
    // # Crystals that see themselves                                                               #
    // #                                                                                            #
    // # A crystal shows the last picture of the screen, and so itself, plus a faint highlight. The #
    // # Wii's copy is RGB565: it drops what a picture adds when that is under 8 of 255, and the    #
    // # crystal stays turquoise. Our copy is RGBA8 and kept every bit: red grew picture after      #
    // # picture, and the festival's crystals turned pink. A last stage takes off as much red as    #
    // # the Wii's copy can drop. Only red: these materials (CrystalCage*) mix a constant without   #
    // # red with the copy, and keep all of its red but 1/9 of its green and blue.                  #
    // ##############################################################################################
    u32 sCopyLossStage;  // of the begun material, 0 for none

    void addCopyLoss(HostGfxState& st) {
        if (st.stageCount >= HOST_GFX_STAGES || st.stages[0].colorFunc != 4) {  // GPU_INTERPOLATE
            return;
        }
        sCopyLossStage = st.stageCount;
        HostGfxStage& stage = st.stages[st.stageCount++];
        std::memset(&stage, 0, sizeof(stage));  // operands: the colour, the alpha
        for (u32 k = 0; k < 3; k++) {
            stage.colorSrc[k] = stage.alphaSrc[k] = 0x0F;  // GPU_PREVIOUS
        }
        stage.colorSrc[1] = 0x0E;  // GPU_CONSTANT: applyValues
        stage.colorFunc = 5;       // GPU_SUBTRACT
    }

    // Textures, combiner constants, channel colours and texture matrices from a set of values.
    bool applyValues(const MatValues& v) {
        const u8* m = sMat;
        HostGfxState& st = sState;
        RvlNativeDraw& d = sDraw;
        for (u32 u = 0; u < d.unitCount; u++) {
            u16 texNo = v.texNo[sUnitMap[u]];
            if (sTextures == nullptr || texNo == 0xFFFF || texNo >= sTextures->getNum()) {
                return false;
            }
            ResTIMG* timg = sTextures->getResTIMG(texNo);
            // rvl3DSGetNativeTIMGTexture expands GX palette formats to an RGBA8
            // Citro3D texture, so indexed J3D textures do not need a GX fallback.
            if (sDelta != nullptr && (sDelta->mask & RvlGXDelta::TEXTURE) && sDelta->texture != nullptr &&
                sDelta->textureMap == sUnitMap[u]) {
                timg = const_cast< ResTIMG* >(sDelta->texture);  // the Wii's GXSetTexImgPtr of the map
            }
            d.captureMask &= ~(1u << u);
            st.textures[u] = rvl3DSGetNativeTIMGCapture(timg, d.captureMap[u]);
            if (st.textures[u] != nullptr) {
                d.captureMask |= 1u << u;  // a screen capture the image was replaced with
                opaqueCapture(st, u);
            } else {
                st.textures[u] = rvl3DSGetNativeTIMGTexture(timg);
            }
            if (st.textures[u] == nullptr) {
                return false;
            }
        }
        // The delta's TEV registers take the material's place in the combiner constants.
        const MatValues* constants = &v;
        static MatValues sOverridden;
        if (sDelta != nullptr && (sDelta->mask & RvlGXDelta::TEV_REGISTER)) {
            sOverridden = v;
            for (u32 r = 1; r < 4; r++) {
                if (sDelta->registerMask & (1 << r)) {
                    std::memcpy(sOverridden.tev[r - 1], sDelta->registers[r], sizeof(sOverridden.tev[r - 1]));
                    sOverridden.tevValid |= 1 << (r - 1);
                }
            }
            constants = &sOverridden;
        }
        if (hostDebugNative() < 2 && !sDeltaStages) {
            loadConstants(*constants, m, st);
        }
        if (sCopyLossStage != 0) {
            st.stages[sCopyLossStage].constant = (d.captureMask & 1) != 0 ? 7u : 0;  // red
        }
        if (sDeltaAlpha >= 0 && st.stageCount != 0) {
            HostGfxStage& h = st.stages[st.stageCount - 1];
            h.alphaSrc[0] = h.alphaSrc[1] = h.alphaSrc[2] = 0x0E;  // GPU_CONSTANT
            h.alphaOp[0] = h.alphaOp[1] = h.alphaOp[2] = 0;
            h.alphaFunc = 0;  // GPU_REPLACE
            h.alphaScale = 0;
            h.constant = (h.constant & 0x00FFFFFFu) | (static_cast< u32 >(sDeltaAlpha) << 24);
        }
        for (u32 p = 0; p < sPassCount; p++) {
            const u8* r = sPassRecords[p];
            loadConstants(*constants, r, sPassStates[p]);
            sPassIdle[p] = isIdlePass(sPassStates[p]);
            if (sPassIdle[p]) {
                continue;
            }
            sPassCaptureMask[p] = 0;
            for (u32 u = 0; u < 3; u++) {
                sPassStates[p].textures[u] = st.textures[u];
                if (sPassOwnUnits[p] == 0 || u >= r[1]) {
                    continue;
                }
                if (memcmp(r + 0x10 + u * 4, m + 0x10 + u * 4, 4) == 0) {
                    if (d.captureMask & (1u << u)) {
                        sPassCaptureMask[p] |= 1u << u;
                        memcpy(sPassCaptureMap[p][u], d.captureMap[u], sizeof(d.captureMap[u]));
                    }
                    continue;
                }
                const u16 texNo = v.texNo[r[0x12 + u * 4] & 7];
                ResTIMG* timg = sTextures != nullptr && texNo < sTextures->getNum() ? sTextures->getResTIMG(texNo) : nullptr;
                // RosettaHairMat's fourth texture is the screen capture her dissolve fades to.
                void* own = timg != nullptr ? rvl3DSGetNativeTIMGCapture(timg, sPassCaptureMap[p][u]) : nullptr;
                if (own != nullptr) {
                    sPassCaptureMask[p] |= 1u << u;
                } else if (timg != nullptr) {
                    own = rvl3DSGetNativeTIMGTexture(timg);
                }
                sPassStates[p].textures[u] = own;
                if (own == nullptr) {
                    sPassOwnUnits[p] = 2;
                }
            }
        }
        for (u32 c = 0; c < 2; c++) {
            d.matColor[c] = (v.colorValid & (1 << c)) ? v.matColor[c] : rd32(m + 0xE8 + c * 4);
            d.ambColor[c] = (v.colorValid & (4 << c)) ? v.ambColor[c] : rd32(m + 0xF0 + c * 4);
        }
        if (sDelta != nullptr && (sDelta->mask & (RvlGXDelta::MAT_COLOR | RvlGXDelta::AMB_COLOR))) {
            // GXSetChanMatColor / GXSetChanAmbColor of COLOR0A0 (0xRRGGBBAA here).
            for (u32 i = 0; i < 4; i++) {
                const u32 shift = 24 - i * 8, part = i < 3 ? 1 : 2;
                if ((sDelta->mask & RvlGXDelta::MAT_COLOR) && (sDelta->matMask & part)) {
                    d.matColor[0] = (d.matColor[0] & ~(0xFFu << shift)) | (static_cast< u32 >(sDelta->matColor[i]) << shift);
                }
                if ((sDelta->mask & RvlGXDelta::AMB_COLOR) && (sDelta->ambMask & part)) {
                    d.ambColor[0] = (d.ambColor[0] & ~(0xFFu << shift)) | (static_cast< u32 >(sDelta->ambColor[i]) << shift);
                }
            }
        }
        unitMatrices(v);
        sApplied = &v;
        return true;
    }

    bool setupUnits(const u8* m, u32 count, const u8* coords);

    // Later pass p of group g with units of its own (sPassOwnUnits): their coordinates, and the
    // group's vertices again in upload slot 1 when the units generate them from other vertex data
    // than the first pass's (RosettaHairMat's fourth texture, from the position). A pass that cannot
    // be set up is left out; the first pass's units are back after.
    bool submitOwnUnits(NativeModel& n, u32 shapeIndex, u32 g, u32 p, const N3DShape& s) {
        if (sPassOwnUnits[p] != 1) {
            return true;
        }
        RvlNativeDraw& d = sDraw;
        const RvlNativeDraw saved = d;
        u8 row[3], coord[3], stq[3], abc1[3];
        s8 texMtx[3];
        memcpy(row, sUnitRow, 3);
        memcpy(coord, sUnitCoord, 3);
        memcpy(stq, sUnitStq, 3);
        memcpy(abc1, sUnitAbc1, 3);
        memcpy(texMtx, sGenTexMtx, 3);
        const u32 key = sUploadKey;
        const u8* r = sPassRecords[p];
        u8 coords[3];
        for (u32 u = 0; u < 3; u++) {
            coords[u] = r[0x13 + u * 4] & 7;
        }
        d.unitCount = r[1];
        d.captureMask = sPassCaptureMask[p];
        memcpy(d.captureMap, sPassCaptureMap[p], sizeof(d.captureMap));
        bool ok = d.unitCount <= 3 && setupUnits(r, d.unitCount, coords);
        if (ok) {
            unitMatrices(*sApplied);
            for (u32 u = 0; u < d.unitCount; u++) {
                d.gen[u].direct = sDeferredTexMtx;
                ok &= !sDeferredTexMtx || (d.gen[u].generated && sUnitCoord[u] < sDeferredTexGenCount);
            }
        }
        // The first pass's vertices hold each unit's source data, and its texture matrix row or
        // deferred coordinate of the coordinate set: the same when those match.
        const bool same = memcmp(row, sUnitRow, 3) == 0 &&
                          (memcmp(coord, sUnitCoord, 3) == 0 || (!sDeferredTexMtx && !(s.mask & ATTR_TEXMTX)));
        if (ok && !same) {
            Upload* up;
            ok = uploadGroup(n, shapeIndex, g, up, 1);
            if (ok) {
                d.first = up->first;
                d.indices = up->indices;
                const GroupBounds* bounds = boundsOf(up->bounds);
                d.spheres = bounds != nullptr ? bounds->spheres : nullptr;
                d.slotMask = bounds != nullptr ? bounds->slotMask : 0;
                d.chunks = bounds != nullptr && bounds->chunkCount != 0 ? &sChunks[bounds->chunkFirst] : nullptr;
                d.chunkCount = bounds != nullptr ? bounds->chunkCount : 0;
            }
        }
        const bool submitted = !ok || rvlNativeDrawSubmit(d);
        d = saved;
        memcpy(sUnitRow, row, 3);
        memcpy(sUnitCoord, coord, 3);
        memcpy(sUnitStq, stq, 3);
        memcpy(sUnitAbc1, abc1, 3);
        memcpy(sGenTexMtx, texMtx, 3);
        sUploadKey = key;
        sDeferredTexInvalid = false;
        return submitted;
    }

}  // namespace


void rvlNativeSetDelta(const RvlGXDelta* pDelta) {
    sDelta = pDelta != nullptr && pDelta->mask != 0 ? pDelta : nullptr;
}

// ##############################################################################################
// # Texture units and GX changes                                                               #
// #                                                                                            #
// # The textures of the material's units, and the GX changes some draws make after the         #
// # material (an RvlGXDelta, gx_delta.cpp: Mario's silhouette, reflection, alpha...) applied   #
// # over the translated state: blending, tests, channels and stage 0.                          #
// ##############################################################################################
namespace {
    // ##########################################################################################
    // # Reflections of shapes with a matrix for each vertex                                    #
    // #                                                                                        #
    // # The normal of such a vertex is in its joint's space. The Wii brings it to view space   #
    // # with the vertex's matrix and then applies the coordinate's (ShapePacketUserData.cpp,   #
    // # MR::initEnvelopeAndEnvMapOrProjMapModelData), the same for projections from the        #
    // # position. With only the coordinate's matrix the big Lumas had a jagged band around     #
    // # the mouth, whose joint is another one (126 models: Rosalina, Bowser, Penguru...).      #
    // ##########################################################################################
    // Whether the begun material's shape is one of them.
    bool hasViewTexGens() {
        J3DMaterial* mat = const_cast< J3DMaterial* >(sBegunMaterial);
        return mat->getShape() != nullptr && mat->getShape()->mHasPNMTXIdx && sTexMtxOverride == nullptr &&
               (MR::isUseTexMtxEnvMap(mat) || MR::isUseTexMtxProjMap(mat));
    }

    // Unit u's matrix for a vertex in view space, from coordinate coord's data as they are now.
    void viewTexGen(u32 u, u32 coord) {
        RvlNativeTexGen& g = sDraw.gen[u];
        J3DTexMtx* const live = const_cast< J3DMaterial* >(sBegunMaterial)->getTexMtx(coord);
        if (live == nullptr) {
            return;
        }
        J3DTexMtx copy(*live);  // the model's own calculation keeps its matrix
        copy.calcPostTexMtx(MR::getCameraInvViewMtx());
        PSMTXCopy(copy.getMtx(), sViewTexMtx[u]);
        if (!g.stq) {  // GX_TG_MTX2x4 gives (s, t, 1) to the second matrix
            for (u32 r = 0; r < 2; r++) {
                sViewTexMtx[u][r][3] += sViewTexMtx[u][r][2];
                sViewTexMtx[u][r][2] = 0.0f;
            }
        }
        g.view = g.row == 0 ? RvlNativeTexGen::VIEW_POSITION : RvlNativeTexGen::VIEW_NORMAL;
    }

    // Texture coordinate generation of units 0..count-1 from the material record's texgen of each
    // unit's coordinate (coords), and the upload key their vertex inputs make.
    bool setupUnits(const u8* m, u32 count, const u8* coords) {
        RvlNativeDraw& d = sDraw;
        sUploadKey = d.rasChannel;
        sUploadKeyExact = false;
        const bool inView = hasViewTexGens();
        for (u32 u = 0; u < 3; u++) {
            RvlNativeTexGen& g = d.gen[u];
            g = RvlNativeTexGen();
            sUnitRow[u] = 0xFF;
            sUnitCoord[u] = 0;
            sUnitStq[u] = sUnitAbc1[u] = 0;
            sGenTexMtx[u] = -1;
            if (u >= count) {
                continue;
            }
            u32 coord = coords[u] & 7;
            sUnitCoord[u] = static_cast< u8 >(coord);
            const u8* gen = m + 0xF8 + coord * 4;
            u32 type = gen[0], src = gen[1], mtx = gen[2];
            g.generated = type <= 1;
            g.stq = type == 0;
            if (type == 10 && (src == 0x13 || src == 0x14)) {
                // GX_TG_SRTG from GX_TG_COLOR0/1: no vertex input, the shader takes the channel's
                // lit colour (buildTransform, when the pass rasterizes that channel).
                g.srtg = static_cast< s8 >(src - 0x13);
            } else if (src == 0 || src == 1) {
                g.row = static_cast< u8 >(src);
                g.abc1 = true;
            } else if (src >= 4 && src <= 11) {
                g.row = static_cast< u8 >(5 + src - 4);
            } else {
                g.generated = false;
            }
            sUnitStq[u] = g.stq;
            sUnitAbc1[u] = g.abc1;
            g.matrix = &kIdentity[0][0];
            // A btk gives its matrix to a coordinate that has none in the file (writeTexMtx in
            // ModelManager.cpp): Toy Time's wind-up keys, moved to their colour of the texture.
            if (J3DTexCoord* live = const_cast< J3DMaterial* >(sBegunMaterial)->getTexCoord(coord)) {
                mtx = live->getTexGenMtx();
            }
            if (mtx >= 30 && mtx <= 57) {
                u32 t = (mtx - 30) / 3;
                if (t >= 8) {
                    return false;
                }
                sGenTexMtx[u] = static_cast< s8 >(t);
            }
            if (inView && g.generated && g.row <= 1 && sGenTexMtx[u] >= 0) {
                viewTexGen(u, coord);
            }
            sUnitRow[u] = g.generated ? g.row : 0xFF;
            sUploadKey |= static_cast< u32 >(sUnitRow[u]) << (8 + u * 8);
            sUploadKey ^= 0x9E3779B9u + sUnitCoord[u] + (sUploadKey << 6) + (sUploadKey >> 2);
        }
        return true;
    }

    // GXSetAlphaCompare's two comparisons as the one the 3DS has: exact when one side is always
    // (or, with OR, never) true; otherwise the first comparison.
    void alphaCompare(const RvlGXDelta& x, u8& func, u8& ref) {
        const u32 kNever = 0, kAlways = 7;
        u32 c = x.alphaComp0;
        u8 r = x.alphaRef0;
        if (x.alphaCompareOp == 0) {  // GX_AOP_AND
            if (x.alphaComp0 == kAlways) {
                c = x.alphaComp1, r = x.alphaRef1;
            }
        } else if (x.alphaCompareOp == 1) {  // GX_AOP_OR
            if (x.alphaComp0 == kAlways || x.alphaComp1 == kAlways) {
                c = kAlways;
            } else if (x.alphaComp0 == kNever) {
                c = x.alphaComp1, r = x.alphaRef1;
            }
        }
        func = GXToCitro3D::alphaTest(c);
        ref = r;
    }

    // XF channel control word (channelControl's layout) from GXSetChanCtrl's values.
    u32 channelWord(bool enable, u32 ambSrc, u32 matSrc, u32 lights, u32 diffuse, u32 attn) {
        if (attn == 0) {  // GX_AF_SPEC
            diffuse = 0;
        }
        u32 attnEnable = attn != 2 ? 1 : 0, attnSelect = attn != 0 ? 1 : 0;
        return (matSrc & 1) | ((enable ? 1u : 0u) << 1) | ((lights & 0xF) << 2) | ((ambSrc & 1) << 6) | ((diffuse & 3) << 7) |
               (attnEnable << 9) | (attnSelect << 10) | (((lights >> 4) & 0xF) << 11);
    }

    // The fragment state a delta changes. The material's later passes rebuild its own colour:
    // they are dropped once the draw is something else (another blend, Z, stencil or combiner).
    void applyDeltaPixel(const RvlGXDelta& x, HostGfxState& st) {
        const u32 m = x.mask;
        if (m & RvlGXDelta::CULL) {
            sCullAll = x.cull == 3;
            st.cull = x.cull == 2 ? 1 : x.cull == 1 ? 2 : 0;
        }
        if (m & RvlGXDelta::ZMODE) {
            st.depthTest = x.zEnable;
            st.depthFunc = GXToCitro3D::depthTest(x.zFunc);
            st.writeMask = (st.writeMask & ~GXToCitro3D::WRITE_DEPTH) | (x.zEnable && x.zUpdate ? GXToCitro3D::WRITE_DEPTH : 0);
        }
        if (m & RvlGXDelta::ALPHA_COMPARE) {
            alphaCompare(x, st.alphaTestFunc, st.alphaRef);
            sAlphaSplit = false;
        }
        if (m & RvlGXDelta::BLEND) {
            int logic;
            GXToCitro3D::blendMode(x.blendType, x.blendSrc, x.blendDst, x.logicOp, st.blendEquation, st.blendSrc, st.blendDst, logic);
            st.logicOpEnable = logic >= 0;
            st.logicOp = logic >= 0 ? static_cast< u8 >(logic) : 0;
            st.writeMask = (st.writeMask & GXToCitro3D::WRITE_DEPTH) | (x.colorUpdate ? GXToCitro3D::WRITE_RGB : 0) |
                           (x.alphaUpdate ? GXToCitro3D::WRITE_ALPHA : 0);
        }
        if (m & RvlGXDelta::DST_ALPHA) {
            st.dstAlphaEnable = x.dstAlphaEnable;
            st.dstAlpha = x.dstAlpha;
        }
        if (m & RvlGXDelta::STENCIL) {
            st.stencilEnable = x.stencil[0];
            st.stencilFunc = x.stencil[1];
            st.stencilRef = x.stencil[2];
            st.stencilMask = x.stencil[3];
            st.stencilWriteMask = x.stencil[4];
            st.stencilFail = x.stencil[5];
            st.stencilZFail = x.stencil[6];
            st.stencilZPass = x.stencil[7];
        }
        if (m & RvlGXDelta::FOG) {
            st.fogParamA = st.fogParamB = st.fogParamShift = st.fogParamC = st.fogColor = 0;
            J3DFogInfo f;
            std::memset(&f, 0, sizeof(f));
            f.mType = x.fogType;
            f.mStartZ = x.fogStart;
            f.mEndZ = x.fogEnd;
            f.mNearZ = x.fogNear;
            f.mFarZ = x.fogFar;
            f.mColor.r = x.fogColor[0];
            f.mColor.g = x.fogColor[1];
            f.mColor.b = x.fogColor[2];
            f.mColor.a = x.fogColor[3];
            encodeFog(f, st);
        }
        if (m & (RvlGXDelta::BLEND | RvlGXDelta::ZMODE | RvlGXDelta::STENCIL | RvlGXDelta::ALPHA_COMPARE | RvlGXDelta::TEV_COLOR |
                 RvlGXDelta::GENMODE)) {
            sPassCount = 0;
        }
    }

    // The value of a TEV register (GX_TEVPREV + r) for the delta's combiners: the delta's own, else
    // the material's.
    void deltaRegister(const RvlGXDelta& x, u32 r, s16* rgba) {
        if ((x.mask & RvlGXDelta::TEV_REGISTER) && (x.registerMask & (1 << r))) {
            std::memcpy(rgba, x.registers[r], 4 * sizeof(s16));
        } else if (r >= 1 && (sLive.tevValid & (1 << (r - 1)))) {
            std::memcpy(rgba, sLive.tev[r - 1], 4 * sizeof(s16));
        } else {
            rgba[0] = rgba[1] = rgba[2] = rgba[3] = 0;
        }
    }

    // A delta's own TEV stage (J3DModelX's mode lists, Mario's alpha list) replaces the material's
    // combiners; a stage-0 alpha that is only a register becomes the draw's final alpha.
    void applyDeltaStages(const RvlGXDelta& x, HostGfxState& st, RvlNativeDraw& d, u8* coords) {
        const u32 m = x.mask;
        if (m & RvlGXDelta::CHANNEL_COLOR0) {
            d.colorCtrl[0] = channelWord(x.chanEnable[0], x.chanAmbSrc[0], x.chanMatSrc[0], x.chanLights[0], x.chanDiffuse[0], x.chanAttn[0]);
        }
        if (m & RvlGXDelta::CHANNEL_ALPHA0) {
            d.alphaCtrl[0] = channelWord(x.chanEnable[1], x.chanAmbSrc[1], x.chanMatSrc[1], x.chanLights[1], x.chanDiffuse[1], x.chanAttn[1]);
        }
        if (m & (RvlGXDelta::GENMODE | RvlGXDelta::TEV_COLOR)) {
            RvlTevDesc desc;
            std::memset(&desc, 0, sizeof(desc));
            rvlTevDefaultSwapTables(desc);
            desc.stageCount = 1;
            RvlTevStageDesc& sd = desc.stages[0];
            const bool hasOrder = (m & RvlGXDelta::TEV_ORDER) != 0;
            sd.texCoord = hasOrder ? x.orderCoord : 0xFF;
            sd.texMap = hasOrder ? x.orderMap : 0xFF;
            sd.channel = hasOrder ? x.orderChannel : 4;  // GX_COLOR0A0
            if ((m & RvlGXDelta::GENMODE) && x.channels == 0) {
                sd.channel = 0xFF;
            }
            if ((m & RvlGXDelta::GENMODE) && x.texGens == 0) {
                sd.texMap = 0xFF;
            }
            // A calculation the lists leave alone keeps the material's stage 0: unknown here, so a
            // colour of zero (those lists write no colour) and the texture's alpha, or one.
            static const u8 kZeroColor[4] = {15, 15, 15, 15};  // GX_CC_ZERO
            static const u8 kTextureAlpha[4] = {7, 7, 7, 4};   // GX_CA_TEXA
            static const u8 kOneAlpha[4] = {7, 7, 7, 6};       // GX_CA_KONST, GX_TEV_KASEL_1
            const u8* ci = (m & RvlGXDelta::TEV_COLOR) ? x.colorIn : kZeroColor;
            const u8* ai = (m & RvlGXDelta::TEV_ALPHA) ? x.alphaIn : sd.texMap != 0xFF ? kTextureAlpha : kOneAlpha;
            for (u32 i = 0; i < 4; i++) {
                sd.colorIn[i] = ci[i];
                sd.alphaIn[i] = ai[i];
            }
            if (m & RvlGXDelta::TEV_COLOR) {
                sd.colorOp = x.colorOp, sd.colorBias = x.colorBias, sd.colorScale = x.colorScale;
            }
            if (m & RvlGXDelta::TEV_ALPHA) {
                sd.alphaOp = x.alphaOp, sd.alphaBias = x.alphaBias, sd.alphaScale = x.alphaScale;
            }
            sd.colorOut = sd.alphaOut = 0;  // GX_TEVPREV
            for (u32 r = 0; r < 4; r++) {
                deltaRegister(x, r, desc.registers[r]);
            }
            for (u32 k = 0; k < 4; k++) {
                for (u32 c = 0; c < 4; c++) {
                    desc.konst[k][c] = (sLive.konstValid & (1 << k)) ? static_cast< u8 >(clampByte(sLive.konst[k][c])) : 0xFF;
                }
            }
            RvlTevProgram prog;
            rvlTevCompile(desc, prog);
            st.stageCount = prog.stageCount;
            for (u32 i = 0; i < prog.stageCount && i < HOST_GFX_STAGES; i++) {
                st.stages[i] = prog.stages[i];
            }
            d.unitCount = prog.unitCount;
            d.rasChannel = prog.rasChannel;
            for (u32 u = 0; u < prog.unitCount && u < 3; u++) {
                sUnitMap[u] = prog.unitMap[u] & 7;
                coords[u] = prog.unitCoord[u] & 7;
            }
            sDeltaStages = true;
            sPassCount = 0;
        } else if (m & RvlGXDelta::TEV_ALPHA) {
            // GX_CA_APREV, A0, A1 or A2 alone (ADD, no bias, scale 1): a constant alpha.
            const u8* a = x.alphaIn;
            if (a[1] == 7 && a[2] == 7 && a[3] == 7 && x.alphaOp == 0 && x.alphaBias == 0 && x.alphaScale == 0 && a[0] <= 3) {
                s16 rgba[4];
                deltaRegister(x, a[0], rgba);
                sDeltaAlpha = clampByte(rgba[3]);
            }
        }
    }

    // ##############################################################################################
    // # Indirect texturing                                                                         #
    // #                                                                                            #
    // # The approximation of indirect texturing (gx_state.h, RvlDistortion): which units take the  #
    // # samples, and rvlDistortionPlan, where they sit.                                            #
    // ##############################################################################################
    const u8 kFormatETC1 = 0x20;  // rvl/jut_texture.cpp, kNativeFormatFirst
    RvlLens sLens;  // the begun material's, for its packets (rvlNativePacket)

    // The values of the 4 quarters of the crystals' texture (native_clip.cpp, "Facets that move
    // the picture"). False for every other texture of the game: its quarters are not flat.
    bool facetValues(const ResTIMG* image, s32 (&values)[4]) {
        if (image->mFormat != GX_TF_I4 || image->mWidth != 32 || image->mHeight != 32) {
            return false;
        }
        // Blocks of 8 by 8 texels, 32 bytes each, 4 in a row.
        const u8* const texels = reinterpret_cast< const u8* >(image) + image->mImageDataOffset;
        const u8 quarter[4] = {texels[0], texels[2 * 32], texels[8 * 32], texels[10 * 32]};
        for (u32 i = 0; i < 16 * 32; i++) {
            if (texels[i] != quarter[(i / 64 & 1) + (i / 256) * 2]) {
                return false;
            }
        }
        const bool stretched = (image->_19 & 0xC0) == 0xC0;  // texreduce._stretched
        const s32 low = image->mPaletteDataOffset & 0xFF;
        const s32 range = (image->mPaletteDataOffset >> 8 & 0xFF) - low;
        for (u32 q = 0; q < 4; q++) {
            values[q] = (quarter[q] & 15) * 17;
            if (stretched) {  // to one of the 16 values it had
                values[q] = (low + values[q] * range / 255 + 8) / 17 * 17;
            }
        }
        return values[0] != values[3];
    }

    // A material whose stages displace its textures by an indirect texture (the game's 975 indirect
    // materials: water, crystals, ice, metal, lava), for native_submit.cpp: the indirect textures are
    // intensities, so the three inputs are one value (but see alphaS). Two samples where they fit,
    // else the displacement of the middle of the values alone.
    void setupDistortion(J3DMaterial* pMat, u8* coords, u32 lensCuts) {
        RvlNativeDraw& d = sDraw;
        d.distort = RVL_DISTORT_NONE;
        d.distortDraw = 0;
        d.lens = 0.0f;
        sLens.image = nullptr;
        sCopyLossStage = 0;
        J3DIndBlock* ind = pMat->getIndBlock();
        J3DTevBlock* tev = pMat->getTevBlock();
        const HostGfxState& st = sState;
        if (sDelta != nullptr || d.unitCount == 0 || ind == nullptr || ind->getIndTexStageNum() != 1 || st.stageCount == 0 ||
            sTextures == nullptr) {
            return;
        }
        const J3DIndTexOrder* order = ind->getIndTexOrder(0);
        const J3DIndTexCoordScale* scale = ind->getIndTexCoordScale(0);
        if (order == nullptr || scale == nullptr || order->mCoord >= 8 || order->mMap >= 8) {
            return;
        }
        // The displaced units: those of the stages with an indirect matrix, all with the same one.
        u32 mtxSel = 0, displaced = 0;
        for (u32 i = 0; i < tev->getTevStageNum(); i++) {
            const J3DIndTevStage* stage = tev->getIndTevStage(i);
            const J3DTevOrder* tevOrder = tev->getTevOrder(i);
            if (stage == nullptr || tevOrder == nullptr) {
                return;
            }
            const u32 info = stage->mInfo, sel = (info >> 9) & 0xF;
            if ((info & (1u << 20)) != 0 || ((info >> 13) & 0x3F) != 0) {
                return;  // adds the previous stage's offset, or wraps: not a plain displacement
            }
            if (sel == 0) {
                continue;
            }
            if (sel > 3 || (mtxSel != 0 && sel != mtxSel) || ((info >> 2) & 3) != 0 || ((info >> 4) & 7) != 7) {
                return;
            }
            mtxSel = sel;
            for (u32 u = 0; u < d.unitCount; u++) {
                if (sUnitMap[u] == tevOrder->mTexMap && coords[u] == tevOrder->mTexCoord) {
                    displaced |= 1u << u;
                }
            }
        }
        const J3DIndTexMtx* mtx = mtxSel != 0 ? ind->getIndTexMtx(mtxSel - 1) : nullptr;
        const MatValues& live = liveValues();
        const u16 indNo = live.texNo[order->mMap];
        if (mtx == nullptr || displaced == 0 || indNo >= sTextures->getNum()) {
            return;
        }
        const f32 exponent = ldexpf(1.0f, static_cast< s8 >(mtx->field_0x18));
        f32 rowS = (mtx->field_0x0[0][0] + mtx->field_0x0[0][1] + mtx->field_0x0[0][2]) * exponent;
        f32 rowT = (mtx->field_0x0[1][0] + mtx->field_0x0[1][1] + mtx->field_0x0[1][2]) * exponent;
        if (rowS == 0.0f && rowT == 0.0f) {
            return;
        }
        const ResTIMG* indirect = sTextures->getResTIMG(indNo);
        // The GPU of the Wii reads the first input in the texture's alpha. Without one it is always
        // 255 (127 once centred): the same move everywhere, and the values only make the rest.
        f32 allS = 0.0f, allT = 0.0f;
        if (indirect->mFormat == GX_TF_CMPR || indirect->mFormat == GX_TF_RGB565 || indirect->mFormat == kFormatETC1) {
            const f32 alphaS = mtx->field_0x0[0][0] * exponent, alphaT = mtx->field_0x0[1][0] * exponent;
            rowS -= alphaS;
            rowT -= alphaT;
            allS = 127.0f * alphaS;
            allT = 127.0f * alphaT;
        }
        const bool meanOnly = sPassCount != 0 || sAlphaSplit || d.unitCount > 2 || scale->mScaleS != 0 || scale->mScaleT != 0;
        // A draw for each sample: the next ones blend over the first, so the material must replace
        // what is behind it and write its depth. Two samples when the game is falling behind.
        const u8 kOne = 1, kZero = 0, kAlways = 1, kWriteDepth = 0x10;
        bool draws = !meanOnly && !(sZCompBefore && st.alphaTestFunc != kAlways) && st.blendSrc == kOne && st.blendDst == kZero && st.depthTest &&
                     (st.writeMask & kWriteDepth) != 0;
        const HostGfxStage& last = st.stages[st.stageCount - 1];
        for (u32 k = 0; k < 3; k++) {
            const u32 op = last.colorOp[k];
            if (last.colorSrc[k] == 0x0E && (op == 2 || op == 3)) {  // GPU_CONSTANT, its alpha
                draws = false;
            }
        }
        RvlDistortion plan = {};
        for (u32 u = 0; u < d.unitCount; u++) {
            if ((displaced & (1u << u)) == 0) {
                continue;
            }
            const u16 texNo = live.texNo[sUnitMap[u]];
            if (texNo >= sTextures->getNum()) {
                return;
            }
            const ResTIMG* timg = sTextures->getResTIMG(texNo);
            if (timg->mWidth == 0 || timg->mHeight == 0) {
                return;
            }
            // A reflection is a soft picture seen from the normals: far samples do not read as a double
            // image, and they make the scratches of Battlerock's metal walls. Always 3 or 4 of them,
            // as 2 are too few for that. 1 or 2% of a loop on the Old 3DS there.
            const bool reflects = pMat->getTexCoord(coords[u])->getTexGenSrc() == GX_TG_NRM;
            rvlDistortionPlan(indirect, rowS, rowT, timg->mWidth, timg->mHeight, timg->_19 & 7,
                              draws && (reflects || !hostGfxFallingBehind()) ? 4 : 2, plan.samples, plan, reflects ? 64.0f : 4.0f);
            d.distortMean[u][0] = plan.mean[0] + allS / static_cast< f32 >(timg->mWidth << (timg->_19 & 7));
            d.distortMean[u][1] = plan.mean[1] + allT / static_cast< f32 >(timg->mHeight << (timg->_19 & 7));
            d.distortStep[u][0] = plan.step[0];
            d.distortStep[u][1] = plan.step[1];
            sLens.move = 255.0f * rowS / static_cast< f32 >(timg->mWidth << (timg->_19 & 7));
        }
        d.distortLow = plan.low;
        d.distortScale = plan.scale;
        d.distortSamples = plan.samples;
        d.distortUnits = static_cast< u8 >(displaced);
        d.distort = RVL_DISTORT_MEAN;
        if (lensCuts != 0) {  // 1 displaced unit, and the same move for s and t in both models
            sLens.image = indirect;
            sLens.cuts = lensCuts;
            const s32 matrix = pMat->getTexCoord(order->mCoord)->getTexGenMtx();
            sLens.matrix = matrix == GX_IDENTITY ? -1 : (matrix - GX_TEXMTX0) / 3 & 7;
            return;
        }
        const J3DTexCoord* place = pMat->getTexCoord(order->mCoord);
        s32 values[4];
        if (displaced == 1 && d.unitCount <= 2 && !meanOnly &&
            place->getTexGenSrc() == GX_TG_TEX0 && place->getTexGenMtx() == GX_IDENTITY &&
            facetValues(indirect, values)) {
            const ResTIMG* timg = sTextures->getResTIMG(live.texNo[sUnitMap[0]]);
            const f32 perS = rowS / static_cast< f32 >(timg->mWidth << (timg->_19 & 7));
            const f32 perT = rowT / static_cast< f32 >(timg->mHeight << (timg->_19 & 7));
            for (u32 q = 0; q < 4; q++) {
                sLens.facets[q][0] = static_cast< f32 >(values[q] - 128) * perS;
                sLens.facets[q][1] = static_cast< f32 >(values[q] - 128) * perT;
            }
            sLens.image = indirect;
            sLens.cuts = 0;
            sLens.matrix = -1;
            const u32 unit = d.unitCount++;  // only for the facets' place in the vertices
            sLens.facetUnit = unit;
            sUnitMap[unit] = order->mMap;
            coords[unit] = order->mCoord;
            addCopyLoss(sState);
            return;
        }
        if (meanOnly) {
            return;
        }
        const u32 kTexture0 = 3, kBuffer = 0x0D, kPrevious = 0x0F, kSourceAlpha = 6;
        const bool binary = (indirect->_19 & 0xC0) == 0xC0 && plan.samples == 2 &&
                            (indirect->mPaletteDataOffset & 0xFFFF) == 0xFF00 && st.blendSrc == kSourceAlpha;
        const bool room = st.stageCount + 2 <= HOST_GFX_STAGES;
        if (d.unitCount == 1 && (!draws || (plan.samples == 2 && room))) {
            if (!room) {
                return;
            }
            // The blend goes through PREVIOUS when only stage 0 reads the texture, else the buffer.
            bool later = false, reads = false, usesBuffer = st.bufferUpdateRgb != 0 || st.bufferUpdateAlpha != 0;
            for (u32 i = 0; i < st.stageCount; i++) {
                for (u32 k = 0; k < 3; k++) {
                    const u32 c = st.stages[i].colorSrc[k], a = st.stages[i].alphaSrc[k];
                    reads |= c == kTexture0 || a == kTexture0;
                    later |= i != 0 && (c == kTexture0 || a == kTexture0);
                    usesBuffer |= c == kBuffer || a == kBuffer;
                    if (i == 0 && (c == kPrevious || a == kPrevious)) {
                        return;
                    }
                }
            }
            if (!reads || (later && usesBuffer)) {
                return;
            }
            d.distort = RVL_DISTORT_ONE_DRAW;
        } else if (!draws) {
            // Glass with chequers of two values (bake.py): each sample's draw shows the pixels
            // of its value alone.
            if (!binary || st.stageCount >= HOST_GFX_STAGES) {
                return;
            }
            d.distort = RVL_DISTORT_MASKED_DRAWS;
        } else {
            d.distort = RVL_DISTORT_TWO_DRAWS;
        }
        if (d.unitCount == 1) {
            sUnitMap[1] = sUnitMap[0];
            coords[1] = coords[0];
        }
        d.unitCount = 3;
        sUnitMap[2] = order->mMap;
        coords[2] = order->mCoord;
    }
}  // namespace

void rvlDistortionPlan(const ResTIMG* indirect, f32 rowS, f32 rowT, u32 width, u32 height, u32 halvings, u32 maxSamples, u32 samples, RvlDistortion& plan,
                       f32 maxApart) {
    // Texels of the 3DS texture between two samples at most: near enough that the blend reads as a
    // shift (measured on the game's materials with a development audit, not published).
    const f32 kMaxApart = 3.0f;
    u32 low = 0, high = 255;
    if ((indirect->_19 & 0x80) != 0) {
        low = indirect->mPaletteDataOffset & 0xFF;
        high = (indirect->mPaletteDataOffset >> 8) & 0xFF;
    } else if (indirect->mFormat == GX_TF_I8 || indirect->mFormat == GX_TF_I4) {
        // Particle textures, as the file has them: their values, as texreduce._value_range counts them.
        static const ResTIMG* sCounted;  // the batches of an effect ask again and again
        static u8 sCountedLow, sCountedHigh;
        if (indirect != sCounted) {
            const u8* image = reinterpret_cast< const u8* >(indirect) + indirect->mImageDataOffset;
            const bool four = indirect->mFormat == GX_TF_I4;
            const u32 pixels = indirect->mWidth * indirect->mHeight;
            u32 count[256] = {};
            for (u32 i = 0; i < pixels; i++) {
                count[four ? ((i & 1) != 0 ? image[i / 2] & 0xF : image[i / 2] >> 4) * 17 : image[i]]++;
            }
            u32 below = 0;
            for (low = 0; low < 255 && (below += count[low]) <= pixels / 100;) {
                low++;
            }
            u32 above = 0;
            for (high = 255; high > low && (above += count[high]) <= pixels / 100;) {
                high--;
            }
            sCounted = indirect;
            sCountedLow = static_cast< u8 >(low);
            sCountedHigh = static_cast< u8 >(high);
        }
        low = sCountedLow;
        high = sCountedHigh;
    }
    // A texture stretched to the whole range (texreduce._stretched): the blend covers it with no bias.
    const bool stretched = (indirect->_19 & 0xC0) == 0xC0;
    const u32 span = high - low;
    const f32 perS = rowS / static_cast< f32 >(width << halvings), perT = rowT / static_cast< f32 >(height << halvings);
    const f32 texelsS = fabsf(perS) * width, texelsT = fabsf(perT) * height;
    const f32 texels = texelsS > texelsT ? texelsS : texelsT;  // of the 3DS texture, per unit of the value
    if (samples == 0) {
        samples = maxSamples <= 2 || texels * span <= kMaxApart ? 2 : stretched ? 3 : span * 4 <= 255 ? 2 : span * 4 <= 255 * 2 || span * 4 > 255 * 3 ? 3 : 4;
    }
    plan.samples = static_cast< u8 >(samples);
    const u32 bands = samples - 1;
    plan.scale = stretched ? bands - 1 : span * 4 <= 255 * bands ? 2 : span * 2 <= 255 * bands ? 1 : 0;
    const f32 band = stretched ? static_cast< f32 >(span) / bands : 255.0f / static_cast< f32 >(1 << plan.scale), range = band * bands;
    f32 first = 0.5f * static_cast< f32 >(low + high) - 0.5f * range;
    first = first < 0.0f ? 0.0f : first > 255.0f - range ? 255.0f - range : first;
    plan.low = stretched ? 0 : static_cast< u8 >(first);
    const f32 middle = first + 0.5f * range - 128.0f;
    plan.mean[0] = perS * middle;
    plan.mean[1] = perT * middle;
    plan.step[0] = perS * band;
    plan.step[1] = perT * band;
    const f32 apart = texels * band, limit = samples == 2 && maxApart < 16.0f ? kMaxApart : maxApart;  // 16 and over: a reflection
    if (apart > limit) {
        plan.step[0] *= limit / apart;
        plan.step[1] *= limit / apart;
    }
}

// ##############################################################################################
// # Beginning a material                                                                       #
// #                                                                                            #
// # Called when a material starts drawing its packets: finds the model's .n3d and the          #
// # material's record (from the model that owns the material when it is lent), and builds the  #
// # draw's state and units. False when the material cannot be drawn: the reason is counted.    #
// ##############################################################################################
// ##############################################################################################
// # Draw time by model                                                                         #
// #                                                                                            #
// # With profile=1 the native work of each material and packet goes to its model (the one     #
// # current when the call ends), and the log names the costliest models: the category lines   #
// # say only that the Comet Observatory's map objects took 6% of the time, not which ones      #
// # (owner, 25 Nov 2026).                                                                      #
// ##############################################################################################
namespace {
    struct ModelDrawTimer {
        explicit ModelDrawTimer(bool packet) : mPacket(packet), mStart(gGXProfileOn ? hostGetTick() : 0) {}
        ~ModelDrawTimer() {
            if (mStart != 0 && sModel != nullptr) {
                sModel->drawTicks += hostGetTick() - mStart;
                sModel->drawPackets += mPacket ? 1 : 0;
            }
        }
        bool mPacket;
        u64 mStart;
    };

    void logModelDrawTimes(u64 ms) {
        hostLog("native models ms:");
        for (int k = 0; k < 20; k++) {
            NativeModel* best = nullptr;
            for (u32 i = 0; i < sModelCount; i++) {
                if (sModels[i].drawTicks != 0 && (best == nullptr || sModels[i].drawTicks > best->drawTicks)) {
                    best = &sModels[i];
                }
            }
            if (best == nullptr) {
                break;
            }
            const char* name = best->path != nullptr ? strrchr(best->path, '/') : nullptr;
            name = name != nullptr ? name + 1 : (best->path != nullptr ? best->path : "?");
            hostLog(" %.*s=%lu/%lu/%lu/%lu", static_cast< int >(strcspn(name, ".")), name,
                    static_cast< u32 >(best->drawTicks / ms), best->drawPackets,
                    static_cast< u32 >(best->submitTicks / ms), best->submitDraws);
            best->drawTicks = 0;
        }
        hostLog("%s", " (ms/packets/submit ms/submits with passes)\n");
        for (u32 i = 0; i < sModelCount; i++) {
            sModels[i].drawTicks = 0;
            sModels[i].drawPackets = 0;
            sModels[i].submitTicks = 0;
            sModels[i].submitDraws = 0;
        }
    }
}  // namespace

// ##############################################################################################
// # Material time                                                                              #
// #                                                                                            #
// # How long rvlNativeBegin takes on core 0 (the material's state for its packets), logged     #
// # with the packet setup (rvlNativeLogFrame). The CIA 0.24.4 log only gave it as what was     #
// # left of the opaque draw time after the other timers (about 4-7 ms of a drawn frame).       #
// ##############################################################################################
namespace {
    u64 sBeginTicks;
    u32 sBeginCalls;
}  // namespace

// ##############################################################################################
// # Material and packet parts                                                                  #
// #                                                                                            #
// # Where the material and packet time of core 0 goes, logged after 'native materials' as      #
// # 'Native parts ms' (rvlNativeLogFrame). Materials: find (model lookup and checks), state    #
// # (combiners, fog, blend, later passes), values (fillValues reads the game's J3DMaterial),   #
// # units (deltas, distortion, texture units), apply (applyValues, textures). Packets: values  #
// # (snapshot or live values, applyValues when they change), setup (lights, texture matrices), #
// # matrices (the joints of each group). Uploads and submits keep their own lines. partLap     #
// # adds the time since the last mark to a part and moves the mark: nothing runs without the   #
// # profile.                                                                                   #
// ##############################################################################################
namespace {
    enum NativePart { PART_FIND, PART_STATE, PART_VALUES, PART_UNITS, PART_APPLY, PART_PACKET_VALUES, PART_PACKET_SETUP, PART_PACKET_MATRICES, PART_COUNT };
    u64 sPartTicks[PART_COUNT];

    inline void partLap(u64& mark, NativePart part) {
        if (gGXProfileOn) {
            const u64 now = hostGetTick();
            sPartTicks[part] += now - mark;
            mark = now;
        }
    }
}  // namespace

static bool beginMaterial(J3DMaterial* pMat, J3DShapePacket* pFirst, bool userData);
namespace {
    void forgetPlaced();
}

bool rvlNativeBegin(J3DMaterial* pMat, J3DShapePacket* pFirst, bool userData) {
    const u64 start = gGXProfileOn ? hostGetTick() : 0;
    const bool begun = beginMaterial(pMat, pFirst, userData);
    if (gGXProfileOn) {
        sBeginTicks += hostGetTick() - start;
        sBeginCalls++;
    }
    if (!begun) {
        forgetPlaced();  // none of its packets comes
    }
    return begun;
}

static bool beginMaterial(J3DMaterial* pMat, J3DShapePacket* pFirst, bool userData) {
    ModelDrawTimer drawTimer(false);
    u64 mark = gGXProfileOn ? hostGetTick() : 0;
    sFrameDrewModels = true;
    if (pMat == nullptr || pFirst == nullptr || pFirst->mpModel == nullptr) {
        return fallback(FB_USER_DATA);
    }
    J3DModel* model = pFirst->mpModel;
    J3DModelData* data = model->getModelData();
    if (data == nullptr) {
        return fallback(FB_USER_DATA);
    }
    NativeModel* n = findModel(data);
    // The material record comes from the .n3d of the model that owns the material.
    NativeModel* owner = n;
    if (n != nullptr && (pMat->getIndex() >= data->getMaterialNum() || data->getMaterialNodePointer(pMat->getIndex()) != pMat)) {
        owner = findMaterialOwner(pMat);
    }
    if (n == nullptr || owner == nullptr || pMat->getIndex() >= owner->materialCount) {
        if (n == nullptr && gGXProfile.nativeFallbacks[FB_NO_FILE] < 8) {
            hostLog("native: draw skipped: no matching .n3d for model %p (material %u)\n", data, pMat->getIndex());
        }
        return fallback(FB_NO_FILE);
    }
    // The material of a shape merged into another (n3d.py merge_shapes) is not begun: its
    // packets are all of that shape, and draw nothing.
    const J3DShape* firstShape = pFirst->mpShape;
    const u32 first = firstShape != nullptr ? firstShape->getIndex() : n->shapeCount;
    if (first < n->shapeCount && n->shapes[first].groupCount == 0) {
        return false;
    }
    // LOD selection is resolved by the J3D model before the packet reaches this
    // renderer. The converted model contains the same shape/material tables, so
    // the active packet can be submitted without entering the Wii display-list path.
    sDeferredTexMtx = false;
    sDeferredTexInvalid = false;
    sHasUserData = userData;
    if (userData) {
        if (gGXProfileOn) {
            if (MR::isUseTexMtxProjMap(pMat)) {
                gGXProfile.nativeUserDataProj++;
            }
            if (MR::isUseTexMtxEnvMap(pMat)) {
                gGXProfile.nativeUserDataEnv++;
            }
            for (u32 i = 0; i < pMat->getTexGenNum(); i++) {
                u8 source = pMat->getTexCoord(i)->getTexGenSrc();
                u32 category = source == GX_TG_POS ? 0 : source == GX_TG_NRM ? 1 : 2;
                gGXProfile.nativeUserDataTexGenSrc[category]++;
            }
        }
    }
    // Converted groups carry their joint matrix indices, so these model flags do not
    // require entering the legacy J3D display-list path.
    const u8* m = owner->materials + pMat->getIndex() * kMaterialSize;
    // FLAG_INEXACT records a deliberate approximation (for example a constant combination
    // that PICA cannot encode exactly, or TEV stages left out of a material that cannot use
    // later passes), so these records remain renderable rather than disappearing as whole
    // objects.
    if (m[0] > HOST_GFX_STAGES || m[1] > 3 || m[0xC5] > 8) {
        if (gGXProfile.nativeFallbacks[FB_MATERIAL] < 8) {
            hostLog("native: draw skipped: material %u exceeds native stage/unit/texgen limits\n", pMat->getIndex());
        }
        return fallback(FB_MATERIAL);
    }
    if (pMat->getTevBlock() == nullptr || pMat->getColorBlock() == nullptr) {
        return fallback(FB_MATERIAL);
    }
    sSkinning = model->checkFlag(J3DMdlFlag_SkinPosCpu) || model->checkFlag(J3DMdlFlag_SkinNrmCpu);
    sCpuPositions = false;
    sSkinVertexBuffer = sSkinning ? model->getVertexBuffer() : nullptr;
    sSkinNormals = model->checkFlag(J3DMdlFlag_SkinNrmCpu);
    if (sSkinning && sSkinVertexBuffer == nullptr) {
        if (gGXProfile.nativeFallbacks[FB_MODEL_FLAGS] < 8) {
            hostLog("native: draw skipped: model %p lacks CPU skin vertex data\n", model);
        }
        return fallback(FB_MODEL_FLAGS);
    }
    if (sSkinning) {
        const J3DVertexData* vertexData = sSkinVertexBuffer->getVertexData();
        if (vertexData == nullptr || !supportedComponentType(vertexData->getVtxPosType()) ||
            vertexData->getVtxPosFrac() > 30 ||
            (sSkinNormals && (!supportedComponentType(vertexData->getVtxNrmType()) ||
                              vertexData->getVtxNrmFrac() > 30))) {
            return fallback(FB_MODEL_FLAGS);
        }
    }
    sMat = m;
    // A lent material's texture numbers index its owner's texture table: MarioActor::copyMaterial
    // also gives the packet the owner's (J3DMatPacket::mpTexture). With the drawn model's own
    // table, Mario's hands (a shorter table) were skipped and his eyes took the face model's
    // placeholder texture.
    sTextures = owner->model->getTexture();
    partLap(mark, PART_FIND);

    HostGfxState& st = sState;
    st = HostGfxState();
    u32 units = m[1] > 3 ? 3 : m[1];
    loadStages(m, st);
    if (hostDebugNative() >= 2 && units > 0) {
        // Check modes: the first texture alone, without the material's combiners.
        st.stageCount = 1;
        HostGfxStage& h = st.stages[0];
        h = HostGfxStage();
        h.colorSrc[0] = h.alphaSrc[0] = 0x03;  // texture 0
        h.colorSrc[1] = h.colorSrc[2] = h.alphaSrc[1] = h.alphaSrc[2] = 0x0F;
        h.colorFunc = h.alphaFunc = 0;  // replace
    }
    // The material's fog, as J3DFog::load gives it to GXSetFog.
    if (J3DPEBlock* pe = pMat->getPEBlock()) {
        if (const J3DFog* fog = pe->getFog()) {
            encodeFog(*fog, st);
        }
    }
    u32 cull = m[4];
    sCullAll = cull == 3;
    // GXCullMode (GX_CULL_FRONT 1, GX_CULL_BACK 2) reaches the hardware swapped (GXSetCullMode),
    // and the GX translation mapped the hardware bits: back faces culled is 1 (CULL_FRONT_CCW).
    st.cull = cull == 2 ? 1 : cull == 1 ? 2 : 0;
    st.blendEquation = m[5];
    st.blendSrc = m[6];
    st.blendDst = m[7];
    st.alphaTestFunc = m[8];
    st.alphaRef = m[9];
    if (hostDebugNative() == 3) {
        st.alphaTestFunc = 1;  // GPU_ALWAYS: isolate alpha-cutout materials.
    } else if (hostDebugNative() == 4) {
        st.alphaTestFunc = 5;  // GPU_LEQUAL: check the sampled alpha's polarity.
    }
    st.depthTest = m[10];
    st.depthFunc = m[11];
    st.writeMask = m[12];
    sZCompBefore = m[0x0D] != 0;
    sAlphaSplit = (m[3] & 8) != 0 && hostDebugNative() < 3;  // FLAG_ALPHA_SPLIT
    sAlphaSplitFunc = m[0x14A];
    sAlphaSplitRef = m[0x14B];
    st.dstAlphaEnable = false;
    st.dstAlpha = 0;
    // Later passes: the same textures and vertices, their own combiners, blend and depth test
    // (colour rebuilt in the frame buffer on the pixels the first pass wrote), without fog.
    sPassCount = hostDebugNative() >= 2 ? 0 : m[0x0F];
    for (u32 p = 0; p < sPassCount; p++) {
        const u8* r = owner->materials + (rd16(m + 0xC6) + p) * kMaterialSize;
        HostGfxState& ps = sPassStates[p];
        ps = st;
        loadStages(r, ps);
        ps.blendEquation = r[5];
        ps.blendSrc = r[6];
        ps.blendDst = r[7];
        ps.alphaTestFunc = r[8];
        ps.alphaRef = r[9];
        ps.depthTest = r[10];
        ps.depthFunc = r[11];
        ps.writeMask = r[12];
        ps.fogParamA = ps.fogParamB = ps.fogParamShift = ps.fogParamC = ps.fogColor = 0;
        sPassRecords[p] = r;
        sPassChannels[p] = r[2] & 1;  // lit by the GPU; its colours come from registers (mat.py)
        sPassOwnUnits[p] = memcmp(r + 0x10, m + 0x10, 12) != 0 ? 1 : 0;
    }

    RvlNativeDraw& d = sDraw;
    d.state = &st;
    d.unitCount = units;
    d.rasChannel = m[2] & 1;
    const u8* chans = m + 0xC8;  // colour 0, alpha 0, colour 1, alpha 1
    for (u32 c = 0; c < 2; c++) {
        d.colorCtrl[c] = channelControl(chans + (c * 2) * 8);
        d.alphaCtrl[c] = channelControl(chans + (c * 2 + 1) * 8);
    }
    u8 coords[3];
    for (u32 u = 0; u < 3; u++) {
        sUnitMap[u] = m[0x12 + u * 4] & 7;
        coords[u] = m[0x13 + u * 4] & 7;
    }
    partLap(mark, PART_STATE);
    sBegunMaterial = pMat;
    sIsLiveRead = false;
    sApplied = nullptr;  // the first packet applies its values
    sDeltaStages = false;
    sDeltaAlpha = -1;
    if (sDelta != nullptr) {
        liveValues();
        applyDeltaPixel(*sDelta, st);
        applyDeltaStages(*sDelta, st, d, coords);
    }
    setupDistortion(pMat, coords, n->lensCuts);
    if (!setupUnits(m, d.unitCount, coords)) {
        return fallback(FB_TEXTURE);
    }
    partLap(mark, PART_UNITS);
    sModel = n;
    return true;
}


// Fur layers (NativeFur3DS.hpp): the fur material replaces the model's once the packet is set up.
namespace {
    const RvlNativeFurMaterial* sFur;
    J3DModel* sFurLayer;  // the layer's packets are the model's, and name the model
    HostGfxState sFurState;

    void applyFur(RvlNativeDraw& d, J3DModel* pLayer) {
        const RvlNativeFurMaterial& f = *sFur;
        sFurState = f.state;
        if (f.fog != nullptr) {
            encodeFog(*f.fog, sFurState);
        }
        d.state = &sFurState;
        d.unitCount = 2;
        d.distort = RVL_DISTORT_NONE;
        d.captureMask = 0;
        d.rasChannel = 0;
        d.colorCtrl[0] = f.colorCtrl;
        d.alphaCtrl[0] = f.alphaCtrl;
        d.colorCtrl[1] = d.alphaCtrl[1] = 0;
        d.matColor[0] = f.matColor;
        d.ambColor[0] = f.ambColor;
        d.ownAmbient = true;
        for (u32 u = 0; u < 3; u++) {
            RvlNativeTexGen& g = d.gen[u];
            g = RvlNativeTexGen();
            sUnitRow[u] = 0xFF;
            sUnitCoord[u] = 0;
            sUnitStq[u] = sUnitAbc1[u] = 0;
            sGenTexMtx[u] = -1;
            if (u < 2) {
                // GX_TG_MTX2x4 of texture coordinate 0 with the body's or the fur's matrix.
                g.generated = true;
                g.row = 5;
                g.matrix = &f.texMtx[u][0][0];
                sUnitRow[u] = 5;
            }
        }
        sUploadKey = 0x46555200u;  // "FUR": the layer's own vertices, uploaded each frame
        sUploadKeyExact = true;
        sCpuPositions = true;
        sSkinVertexBuffer = pLayer->getVertexBuffer();
    }

    // The Wii's lights are GX state: LightFunction::loadActorLightInfo loads one, and every
    // packet drawn after it (a group's map parts, the packets sorted after the actor that loaded
    // it) is lit by it until the next load.
    const ActorLightInfo* sLoadedLight;
}  // namespace

// ##############################################################################################
// # Lights                                                                                     #
// #                                                                                            #
// # The actor light the game loaded for the next draws (ActorLightCtrl), and the player's      #
// # point light (GX_LIGHT4).                                                                   #
// ##############################################################################################
void rvlNativeLoadLight(const ActorLightInfo* pInfo) {
    sLoadedLight = pInfo;
}

const ActorLightInfo* rvlNativeLoadedLight() {
    return sLoadedLight;
}

// GX_LIGHT4, the point light (LightFunction::loadPointLightInfo): its view-space position at load
// time, as GXInitLightPos took it, its colour, and GXInitLightDistAttn's coefficients (the GX SDK's
// formula, src/RVL_SDK/gx/GXLight.c); no spot (GXInitLightSpot GX_SP_OFF: angular 1, 0, 0).
namespace {
    RvlNativePointLight sPointLight;
}

void rvlNativeLoadPointLight(const PointLightInfo* pInfo) {
    RvlNativePointLight& l = sPointLight;
    TVec3f pos(pInfo->mPos);
    MR::getCameraViewMtx().mult(pos, pos);
    l.pos[0] = pos.x;
    l.pos[1] = pos.y;
    l.pos[2] = pos.z;
    l.color[0] = pInfo->mColor.r;
    l.color[1] = pInfo->mColor.g;
    l.color[2] = pInfo->mColor.b;
    l.color[3] = pInfo->mColor.a;
    f32 dist = pInfo->mRefDistance, br = pInfo->mRefBrightness;
    u32 fn = pInfo->mDistAttnFn;
    if (dist < 0.0f || br <= 0.0f || br >= 1.0f) {
        fn = GX_DA_OFF;
    }
    l.k[0] = 1.0f;
    l.k[1] = l.k[2] = 0.0f;
    if (fn == GX_DA_GENTLE) {
        l.k[1] = (1.0f - br) / (br * dist);
    } else if (fn == GX_DA_MEDIUM) {
        l.k[1] = 0.5f * (1.0f - br) / (br * dist);
        l.k[2] = 0.5f * (1.0f - br) / (br * dist * dist);
    } else if (fn == GX_DA_STEEP) {
        l.k[2] = (1.0f - br) / (br * dist * dist);
    }
    l.loaded = true;
}

const RvlNativePointLight* rvlNativePointLight() {
    return sPointLight.loaded ? &sPointLight : nullptr;
}

namespace {
    // ##############################################################################################
    // # Mirrored position matrices                                                                 #
    // #                                                                                            #
    // # A position matrix with a negative determinant turns its triangles over on screen, so the   #
    // # GPU culls the other side of them. The Mandibugs' (KoteBug) wing shells have an orange      #
    // # inner layer above the purple one, hidden only by culling: on the console a whole wing      #
    // # turned orange at times (owner's video, CIA 0.21.10), as if its matrix were mirrored. The   #
    // # game's data and the joint maths read the same as the Wii's, so the log counts the draws   #
    // # with such a matrix and names the first ones (material, shape, determinant).                #
    // ##############################################################################################
    // Each model's shape is named once (the Mandibug's right antenna is mirrored in the file
    // itself, scale z -1, and would fill the reports alone).
    u32 sMirroredDraws, sMirroredReports;
    const J3DModelData* sMirroredData[32];
    u32 sMirroredShape[32];

    void countMirroredMatrices(const RvlNativeDraw& d, J3DModelData* pData, J3DMaterial* pMaterial, u32 shapeIndex) {
        for (u32 k = 0; k < d.matrixCount && k < 10; k++) {
            const f32(*m)[4] = d.matrices[k];
            if (m == nullptr) {
                continue;
            }
            const f32 det = m[0][0] * (m[1][1] * m[2][2] - m[1][2] * m[2][1]) - m[0][1] * (m[1][0] * m[2][2] - m[1][2] * m[2][0]) +
                            m[0][2] * (m[1][0] * m[2][1] - m[1][1] * m[2][0]);
            if (!(det < 0.0f)) {
                continue;
            }
            sMirroredDraws++;
            bool reported = false;
            for (u32 r = 0; r < sMirroredReports && !reported; r++) {
                reported = sMirroredData[r] == pData && sMirroredShape[r] == shapeIndex;
            }
            if (!reported && sMirroredReports < 32) {
                sMirroredData[sMirroredReports] = pData;
                sMirroredShape[sMirroredReports] = shapeIndex;
                sMirroredReports++;
                const JUTNameTab* names = pData != nullptr ? pData->getMaterialName() : nullptr;
                const char* name = names != nullptr && pMaterial != nullptr ? names->getName(pMaterial->getIndex()) : nullptr;
                hostLog("native: mirrored matrix: material %s, shape %lu, slot %lu, determinant %d/1000\n", name != nullptr ? name : "?",
                        static_cast< unsigned long >(shapeIndex), static_cast< unsigned long >(k), static_cast< int >(det * 1000.0f));
            }
            return;
        }
    }

    // sZCompBefore: the depth-only draw of a group, and d.state set to the material on the depths
    // it left (GPU_EQUAL, no depth write) for the draw after; nothing when the material has no
    // alpha test or writes no depth (the order does not matter then). False when the draw failed.
    bool depthFirst(RvlNativeDraw& d) {
        const HostGfxState& st = sState;
        const u8 kAlways = 1, kEqual = 2, kWriteDepth = 0x10;  // GPU_ALWAYS, GPU_EQUAL, GPU_WRITE_DEPTH
        if (!sZCompBefore || sFur != nullptr || d.state != &sState || st.alphaTestFunc == kAlways || !st.depthTest ||
            (st.writeMask & kWriteDepth) == 0) {
            return true;
        }
        sDepthOnlyState = st;
        sDepthOnlyState.writeMask = kWriteDepth;
        sDepthOnlyState.alphaTestFunc = kAlways;
        d.state = &sDepthOnlyState;
        const bool ok = rvlNativeDrawSubmit(d);
        sDepthEqualState = st;
        sDepthEqualState.depthFunc = kEqual;
        sDepthEqualState.writeMask = static_cast< u8 >(st.writeMask & ~kWriteDepth);
        d.state = ok ? &sDepthEqualState : &sState;
        return ok;
    }

    // ##########################################################################################
    // # The values a packet draws with                                                         #
    // #                                                                                        #
    // # An instance's own values (rvlNativeSnapshot), or those of the model it follows: a      #
    // # lower detail model (MR::syncMaterialAnimation) draws on the Wii with the whole display #
    // # list of that model, not only its animated values. Without a snapshot of that model's   #
    // # material (it takes one only while an animation changes it) come the colours that       #
    // # instance had last (keepOwnerColors), else its material's, over the live values, with   #
    // # the drawn model's own texture numbers and matrices. Its own file's differ              #
    // # (RosettaMiddle's hair and face: A1 0, where Rosetta's is 255, and each Luma's colour,  #
    // # CIA 0.19.10). The followed model itself, without a snapshot: its last colours too.     #
    // #                                                                                        #
    // # textures is the table the texture numbers name. The numbers of a followed model's      #
    // # snapshot are that model's: Penguin's body is texture 9 (Penguin_gray) and its white    #
    // # part 7 (Penguin_color), while PenguinLow has no texture 9 and its 7 is Penguin_gray.   #
    // # Read from the low model's own table, the far penguins of Loopdeeloop lost their body   #
    // # and showed only the white parts (owner, CIA 0.21.8).                                   #
    // ##########################################################################################
    struct ValueSource {
        const MatValues* snapshot;  // all the values, or null: the live values with
        const OwnerColors* colors;  // these colours, or with
        J3DMaterial* colorsOf;      // the colours of this material, or as they are
        J3DTexture* textures;
    };

    // For a packet of the begun material.
    ValueSource valueSource(const J3DModel* model) {
        const J3DModel* owner = snapshotOwner(model);
        const u16 material = sBegunMaterial->getIndex();
        ValueSource v = {findSnapshot(owner, material), nullptr, nullptr, sTextures};
        J3DModelData* data = const_cast< J3DModel* >(owner)->getModelData();
        if (v.snapshot != nullptr) {
            if (owner != model && data != nullptr) {
                v.textures = data->getTexture();
            }
        } else if ((owner != model || isOwnerModel(owner)) && data != nullptr &&
                   material < data->getMaterialNum()) {
            v.colors = findOwnerColors(owner, material);
            if (v.colors == nullptr) {
                v.colorsOf = data->getMaterialNodePointer(material);
            }
        }
        return v;
    }

    bool sameValues(const ValueSource& a, const ValueSource& b) {
        if (a.textures != b.textures || a.colorsOf != b.colorsOf) {
            return false;
        }
        if (a.snapshot != b.snapshot &&
            (a.snapshot == nullptr || b.snapshot == nullptr ||
             memcmp(a.snapshot, b.snapshot, sizeof(MatValues)) != 0)) {
            return false;
        }
        const u32 size = sizeof(OwnerColors) - offsetof(OwnerColors, tevValid);  // the colours
        return a.colors == b.colors ||
               (a.colors != nullptr && b.colors != nullptr &&
                memcmp(&a.colors->tevValid, &b.colors->tevValid, size) == 0);
    }

    template < typename Colors >
    void copyColors(MatValues& to, const Colors& from) {
        memcpy(to.tev, from.tev, sizeof(from.tev));
        memcpy(to.konst, from.konst, sizeof(to.konst));
        memcpy(to.matColor, from.matColor, sizeof(to.matColor));
        memcpy(to.ambColor, from.ambColor, sizeof(to.ambColor));
        to.tevValid = from.tevValid;
        to.konstValid = from.konstValid;
        to.colorValid = from.colorValid;
    }

    const MatValues& valuesOf(const ValueSource& v) {
        if (v.snapshot != nullptr) {
            return *v.snapshot;
        }
        if (v.colors == nullptr && v.colorsOf == nullptr) {
            return liveValues();
        }
        static MatValues sMixed;
        sMixed = liveValues();
        if (v.colors != nullptr) {
            copyColors(sMixed, *v.colors);
        } else {
            MatValues own;
            fillValues(v.colorsOf, own);
            copyColors(sMixed, own);
        }
        sApplied = nullptr;  // the same record holds another material's values each time
        return sMixed;
    }

    // ##########################################################################################
    // # Where a packet is                                                                      #
    // #                                                                                        #
    // # The position matrices of a plain packet of 1 group are made once, tested against the   #
    // # view (rvlNativeViewTest) and kept for its draw. Outside the view it costs nothing      #
    // # more. Until CIA 0.25.55 only a material with no packet in view was left out here: the  #
    // # others had their values, matrices and copies made, and the test of each draw then      #
    // # threw them away (462 to 814 draws in 100 loops of the Star Festival, most of them      #
    // # pieces of far Toads).                                                                  #
    // ##########################################################################################
    struct Placed {
        const J3DShapePacket* packet;  // null: none
        int where;                     // RVL_VIEW_*
        Mtx matrices[10];
    };
    Placed sPlaced;  // the last one
    // The packets left out before their material was begun (rvlNativePacketInView), in the order
    // DrawBufferShapeDrawer::draw hands them over again after it.
    const J3DShapePacket* sLeftOut[32];
    u32 sLeftOutCount, sLeftOutNext;

    void forgetPlaced() {
        sPlaced.packet = nullptr;
        sLeftOutCount = sLeftOutNext = 0;
    }

    // The position matrices of a group come from the joints alone, and the bounds of the file's
    // vertices hold for them: no billboard (modes 1 and 2), positions made on the CPU, override
    // or state changed by a display list. Until CIA 0.25.55 shapes with several matrices (mode
    // 3) and files with source positions (models with animations have them, in case the CPU
    // skins them) were not plain: no character was left out early.
    bool plainShape(const J3DShapePacket* p, const N3DShape& s, bool billboards = false) {
        return (s.mode == 0 || s.mode == 3 || billboards) &&
               !p->mpShape->checkFlag(J3DShpFlag_NoMtx) &&
               !p->mpModel->checkFlag(J3DMdlFlag_SkinPosCpu) &&
               !p->mpModel->checkFlag(J3DMdlFlag_SkinNrmCpu) && sOverrideMatrix == nullptr &&
               sDelta == nullptr;
    }

    // The matrices of a group's slots in view space, as the Wii makes them at draw time: models
    // loaded with J3DMdlDataFlag_ConcatView (most of the game's) multiply the packet's base
    // (view) matrix with the joint's (J3DShapeMtxConcatView::loadMtxConcatView_PNGP), the others
    // read the matrix buffer. False when a table is missing.
    bool groupMatrices(J3DShapePacket* p, const N3DGroup& grp, Mtx* out) {
        J3DModel* model = p->mpModel;
        J3DModelData* data = model->getModelData();
        J3DMtxBuffer* buffer = p->mpMtxBuffer;
        const bool concatView = (data->getFlag() & 0x10) != 0;
        for (u32 k = 0; k < grp.matrixCount; k++) {
            const u16 drw = grp.matrices[k] != 0xFFFF ? grp.matrices[k] : grp.matrices[0];
            if (drw == 0xFFFF) {
                PSMTXCopy(kIdentity, out[k]);
            } else if (concatView) {
                MtxPtr table = data->getDrawMtxFlag(drw) ? model->getWeightAnmMtx(0)
                               : buffer != nullptr       ? buffer->getUserAnmMtx(0)
                                                         : nullptr;
                if (table == nullptr) {
                    return false;
                }
                MtxPtr joint = reinterpret_cast< Mtx* >(table)[data->getDrawMtxIndex(drw)];
                PSMTXConcat(*p->getBaseMtxPtr(), joint, out[k]);
            } else {
                if (buffer == nullptr || buffer->getDrawMtx(drw) == nullptr) {
                    return false;
                }
                PSMTXCopy(*buffer->getDrawMtx(drw), out[k]);
            }
        }
        return true;
    }

    // The matrix of a billboard's slot (modes 1 and 2), turned to the camera. False when a table
    // is missing.
    bool billboardMatrix(J3DShapePacket* p, u32 mode, u16 drw, Mtx out) {
        J3DModel* model = p->mpModel;
        J3DModelData* data = model->getModelData();
        J3DMtxBuffer* buffer = p->mpMtxBuffer;
        MtxPtr table = data->getDrawMtxFlag(drw) ? model->getWeightAnmMtx(0)
                       : buffer != nullptr       ? buffer->getUserAnmMtx(0)
                                                 : nullptr;
        if (table == nullptr) {
            return false;
        }
        MtxPtr joint = reinterpret_cast< Mtx* >(table)[data->getDrawMtxIndex(drw)];
        PSMTXConcat(j3dSys.getViewMtx(), joint, out);
        if (mode == 1) {
            J3DCalcBBoardMtx(out);
        } else {
            J3DCalcYBBoardMtx(out);
        }
        return true;
    }

    // Where a group of a plain shape is with these matrices (RVL_VIEW_*). The bounds come from
    // its upload: unknown before it. The positions are the file's whatever the upload's key, but
    // a fur layer's (exact) are its own.
    int groupView(const NativeModel& n, u32 index, u32 g, const Mtx* matrices) {
        const u32 group = n.firstGroup[index] + g;
        const Upload* ways = &n.uploads[group * 2 * kUploadWays];
        for (u32 w = 0; w < kUploadWays; w++) {
            const Upload& up = ways[w];
            if (up.indices == nullptr || up.exact || (up.bounds & kTransientBounds) ||
                !hostGfxArenaHolds(up.first, up.epoch)) {
                continue;
            }
            const GroupBounds* bounds = boundsOf(up.bounds);
            if (bounds != nullptr && rvlNativeProjectionScaleY() > 0.0f) {
                u32 serial;
                const f32(*clip)[4] = rvlNativeViewToClip(&serial);
                const u32 slots = (1u << n.groups[group].matrixCount) - 1;
                return rvlNativeViewTest(clip, serial, matrices[0], bounds->spheres,
                                         bounds->halves, bounds->slotMask & slots);
            }
        }
        return RVL_VIEW_UNKNOWN;
    }

    // The packet placed, or null for a shape that is not plain or has not 1 group. A billboard
    // of 1 matrix gets its matrix but no view test: it can go in a batch.
    const Placed* place(J3DShapePacket* p, const NativeModel& n) {
        if (sPlaced.packet == p) {
            return &sPlaced;
        }
        const u32 index = p->mpShape->getIndex();
        const N3DShape& s = n.shapes[index];
        const N3DGroup& grp = n.groups[n.firstGroup[index]];
        const bool billboard = (s.mode == 1 || s.mode == 2) && grp.matrixCount == 1 &&
                               grp.matrices[0] != 0xFFFF;
        if (s.groupCount != 1 || grp.matrixCount > 10 || !plainShape(p, s, billboard)) {
            return nullptr;
        }
        sPlaced.packet = nullptr;
        if (billboard ? !billboardMatrix(p, s.mode, grp.matrices[0], sPlaced.matrices[0])
                      : !groupMatrices(p, grp, sPlaced.matrices)) {
            return nullptr;
        }
        sPlaced.where = billboard ? RVL_VIEW_UNKNOWN
                                  : groupView(n, index, 0, sPlaced.matrices);
        sPlaced.packet = p;
        return &sPlaced;
    }

    // "Decorations not drawn while small", below.
    bool sceneryDrawn(const J3DShapePacket* pPacket, const NativeModel& n);  // Far models
    bool decorHidden(J3DShapePacket* pPacket, J3DModel* model, J3DModelData* data,
                     const NativeModel& n);
    extern u32 sDecorHidden;

    // ##########################################################################################
    // # Equal packets drawn together (Old 3DS)                                                 #
    // #                                                                                        #
    // # Every draw costs the Old 3DS's CPU about 0.3 ms, whatever its size. At the end of the  #
    // # festival the flowers took 1428 draws in 100 loops, one per flower (CIA 0.25.42 log),   #
    // # and later the far Toads 1629, 3 for each Toad (0.25.55). A drawer's packets of a shape #
    // # with 1 to 5 matrices and with the same material values and light go out together: the  #
    // # group's vertices are uploaded a few times, each copy on its own matrix slots (the      #
    // # shader picks the slot of each vertex), and one draw shows as many packets as the 10    #
    // # slots hold. DrawBufferShapeDrawer::draw hands the packets over (rvlNativeBatchPacket)  #
    // # and draws the rest at the end (rvlNativeBatchFlush). An opaque material keeps several  #
    // # batches open, one for each set of values: the festival's Toads come in 5 colours that  #
    // # take turns in the list, and the depth test makes the order of opaque draws not matter. #
    // #                                                                                        #
    // # Packets may also differ in the texture matrices of their values: a reflection turns    #
    // # with its object. The palette's 30 rows then hold, behind the position matrices, 2 rows #
    // # for each of those units and each copy, and the copies' vertices name theirs (the       #
    // # shader's vtxmtx). At the Comet Observatory the pods, the gears and the Lumas' eyes     #
    // # take 14 draws fewer of a picture's 265 that way (PC test, 25 Dec 2026).                #
    // ##########################################################################################
    struct Batch {
        J3DShapePacket* packets[10];
        u32 count;  // 0: free
        u32 shape;
        const ActorLightInfo* light;
        ValueSource values;
        bool ambient;
        bool inView;  // the view test has placed them all
        u8 ownUnits;  // units (bit u) whose texture matrix is not the same for all
        const MatValues* own[10];  // each packet's values, for those matrices
        Mtx matrices[10];
    };
    Batch sBatches[8];
    bool sBatchesOpen;  // false: all 8 are free, without a look at them
    u32 sNextBatch;  // the one to draw when they are all taken: the oldest, roughly
    // Set while rvlNativePacket draws a batch, with the copies' upload (batchUpload).
    const Batch* sBatch;
    const Upload* sBatchUpload;
    const J3DShape* sLoneShape;        // the drawer's packet before this one, drawn alone
    u32 sBatchDraws, sBatchedPackets;  // since the last log
    struct BatchUpload {
        u32 sourceFirst, sourceEpoch;  // the one-copy upload it was made from
        u32 ownUnits;
        u32 used;  // the last picture (sFrame) that drew it
        Upload up;
    };
    // The copies of a group: as many as the palette's rows hold, in at most 2048 vertices.
    u32 rowsOwn(u32 ownUnits) {
        return 2 * ((ownUnits & 1) + (ownUnits >> 1 & 1) + (ownUnits >> 2 & 1));
    }
    bool copiesFit(const N3DGroup& grp, u32 ownUnits, u32 copies) {
        return copies * (grp.matrixCount * 3 + rowsOwn(ownUnits)) <= 30 &&
               copies * grp.vertexCount <= 2048;
    }
    u32 copiesOf(const N3DGroup& grp, u32 ownUnits) {
        const u32 byRows = 30 / (grp.matrixCount * 3 + rowsOwn(ownUnits));
        const u32 byVertices = grp.vertexCount != 0 ? 2048 / grp.vertexCount : 0;
        return byRows < byVertices ? byRows : byVertices;
    }

    // Room for the copies of 24 shapes in the arena (at most 24 x 2048 vertices).
    // Past that a new shape takes the place of one not drawn for kBatchUploadIdle pictures (the
    // coins and bees of another planet kept Honeyhive's flowers out, PC test, 25 Dec 2026). With
    // none the packets draw one by one: replacing one in use would upload again every frame.
    const u32 kBatchUploadIdle = 60;
    BatchUpload sBatchUploads[24];

    bool sameLightInfo(const LightInfo& a, const LightInfo& b) {
        return memcmp(&a.mColor, &b.mColor, sizeof(a.mColor)) == 0 && a.mPos.x == b.mPos.x &&
               a.mPos.y == b.mPos.y && a.mPos.z == b.mPos.z &&
               a.mIsFollowCamera == b.mIsFollowCamera;
    }

    bool sameLight(const ActorLightInfo* a, const ActorLightInfo* b) {
        if (a == b) {
            return true;
        }
        return a != nullptr && b != nullptr && sameLightInfo(a->mInfo0, b->mInfo0) &&
               sameLightInfo(a->mInfo1, b->mInfo1) && a->mAlpha2 == b->mAlpha2 &&
               memcmp(&a->mColor, &b->mColor, sizeof(a->mColor)) == 0;
    }

    // The packet can go in a batch: a small plain shape of the begun material, drawn the plain
    // way (no far model, passes, fur, skinning or texture matrices of its own).
    bool batchable(J3DShapePacket* p) {
        if (!OLD3DS_LIGHT_MODE() || sModel == nullptr || !isLive(*sModel) || sCullAll ||
            sModel->model != p->mpModel->getModelData()) {
            return false;
        }
        const NativeModel& n = *sModel;
        const u32 index = p->mpShape->getIndex();
        if (p->mpShape->getMaterial() != sBegunMaterial || p->checkFlag(J3DShpFlag_Hidden) ||
            p->getTexMtxObj() != nullptr || n.farVertexCount != 0 ||
            sFur != nullptr || sPassCount != 0 || sAlphaSplit || sSkinning || sCpuPositions ||
            sHasUserData || sDraw.distort != RVL_DISTORT_NONE || index >= n.shapeCount) {
            return false;
        }
        const N3DShape& s = n.shapes[index];
        const N3DGroup& grp = n.groups[n.firstGroup[index]];
        return s.groupCount == 1 && !(s.mask & ATTR_TEXMTX) && grp.matrixCount != 0 &&
               grp.matrixCount <= 5 && copiesFit(grp, 0, 2);
    }

    // The units whose texture matrix is all that differs between 2 packets' values: 0 for equal
    // values, or -1 when more differs. Not with a projected coordinate in the draw: only unit 0
    // divides for each pixel, and swapProjectedUnit (native_submit.cpp) moves it there.
    int differentMatrices(const ValueSource& a, const ValueSource& b) {
        if (sameValues(a, b)) {
            return 0;
        }
        if (a.snapshot == nullptr || b.snapshot == nullptr || a.textures != b.textures ||
            sTexMtxOverride != nullptr || sDraw.captureMask != 0 ||
            memcmp(a.snapshot, b.snapshot, offsetof(MatValues, texMtx)) != 0) {
            return -1;
        }
        int units = 0;
        for (u32 u = 0; u < sDraw.unitCount; u++) {
            const s8 t = sGenTexMtx[u];
            if (sDraw.gen[u].view != RvlNativeTexGen::VIEW_NONE) {
                continue;  // the same matrix for all of them
            }
            if (sDraw.gen[u].stq) {
                return -1;
            }
            if (sDraw.gen[u].generated && t >= 0 && (a.snapshot->texMtxValid >> t & 1) != 0 &&
                memcmp(a.snapshot->texMtx[t], b.snapshot->texMtx[t], 8 * sizeof(f32)) != 0) {
                units |= 1 << u;
            }
        }
        return units;
    }

    // Draws of the begun material can change places: opaque, with the depth test and depth
    // writes on (GPU_ONE, GPU_ZERO). Not when the depths go first (depthFirst): the holes of the
    // alpha test then show what was drawn before.
    bool orderFree() {
        const HostGfxState& st = sState;
        return st.blendSrc == 1 && st.blendDst == 0 && st.depthTest && (st.writeMask & 0x10) &&
               (!sZCompBefore || st.alphaTestFunc == 1);
    }

    // The group's vertices for as many packets as the slots hold, copy c on the matrix slots of
    // packet c, with their indices. Kept in the arena like the group's own upload. Null when
    // there is no room.
    const Upload* batchUpload(const NativeModel& n, const Upload& source, const N3DGroup& grp,
                              u32 ownUnits) {
        for (BatchUpload& e : sBatchUploads) {
            if (e.sourceFirst == source.first && e.sourceEpoch == source.epoch &&
                e.ownUnits == ownUnits &&
                e.up.indices != nullptr && hostGfxArenaUse(e.up.first, e.up.epoch)) {
                e.used = sFrame;
                return &e.up;
            }
        }
        BatchUpload* entry = nullptr;
        for (BatchUpload& e : sBatchUploads) {
            if (e.up.indices == nullptr || !hostGfxArenaHolds(e.up.first, e.up.epoch)) {
                entry = &e;
                break;
            }
            if (sFrame - e.used > kBatchUploadIdle &&
                (entry == nullptr || e.used < entry->used)) {
                entry = &e;
            }
        }
        if (entry == nullptr) {
            return nullptr;
        }
        entry->up.indices = nullptr;
        unsigned long stride = 0;
        const u8* in = hostGfxArenaBytes(source.first, &stride);
        const u32 copies = copiesOf(grp, ownUnits);
        const u32 count = grp.vertexCount, total = count * copies;
        u8* out = nullptr;
        u16* indices = nullptr;
        const u32 first = hostGfxArenaAllocKept(total, grp.indexCount * copies,
                                                stride == HOST_GFX_COMPACT_VERTEX, &out, &indices);
        if (in == nullptr || first == HOST_GFX_NO_ARENA) {
            return nullptr;
        }
        const u32 base = first % 65536, sourceBase = source.first % 65536;
        if (total > 65536 - base) {
            return nullptr;
        }
        for (u32 c = 0; c < copies; c++) {
            memcpy(out + c * count * stride, in, count * stride);
            for (u32 v = 0; v < count; v++) {
                u8* vertex = out + (c * count + v) * stride;
                HostGfxModelVertex& copy = *reinterpret_cast< HostGfxModelVertex* >(vertex);
                copy.matrix += c * grp.matrixCount * 3;
                u32 row = copies * grp.matrixCount * 3 + c * rowsOwn(ownUnits);
                for (u32 u = 0; u < 3; u++) {
                    if ((ownUnits >> u & 1) != 0) {
                        copy.texRow[u] = static_cast< u8 >(row);
                        row += 2;
                    }
                }
            }
            const u32 copyBase = base + c * count;
            for (u32 k = 0; k < grp.indexCount; k++) {
                const u32 index = copyBase + (source.indices[k] - sourceBase);
                indices[c * grp.indexCount + k] = static_cast< u16 >(index);
            }
        }
        Upload& up = entry->up;
        up = source;
        GroupBounds* bounds = nullptr;
        up.bounds = newBounds(true, first, bounds);
        if (bounds != nullptr) {
            computeBounds(out, stride, total, *bounds);
        }
        up.epoch = hostGfxArenaEpochOf(first);
        up.first = first;
        up.indices = indices;
        entry->sourceFirst = source.first;
        entry->sourceEpoch = source.epoch;
        entry->ownUnits = ownUnits;
        entry->used = sFrame;
        return &up;
    }

    // The rows of the batch's own texture matrices, where batchUpload's vertices look for them.
    void setOwnMatrices(RvlNativeDraw& d, const Batch& batch, const N3DGroup& grp) {
        static f32 sRows[30][4];
        u32 rows = 0;
        for (u32 c = 0; c < batch.count; c++) {
            for (u32 u = 0; u < 3; u++) {
                if ((batch.ownUnits >> u & 1) != 0) {
                    const f32* m = batch.own[c]->texMtx[sGenTexMtx[u]][0];
                    memcpy(sRows[rows], m, 2 * sizeof(sRows[0]));
                    rows += 2;
                }
            }
        }
        d.ownUnits = batch.ownUnits;
        d.ownRow = static_cast< u8 >(copiesOf(grp, batch.ownUnits) * grp.matrixCount * 3);
        d.ownRowCount = static_cast< u8 >(rows);
        d.ownRows = sRows;
    }

    // One draw for the batch, or one for each packet without room for the copies.
    void drawBatch(Batch& batch) {
        const u32 count = batch.count;
        if (count == 0) {
            return;
        }
        if (sModel != nullptr) {
            NativeModel& n = *sModel;
            Upload* source = nullptr;
            const N3DGroup& grp = n.groups[n.firstGroup[batch.shape]];
            const bool copies = count > 1 && uploadGroup(n, batch.shape, 0, source);
            sBatchUpload = copies ? batchUpload(n, *source, grp, batch.ownUnits) : nullptr;
            if (count == 1 || sBatchUpload != nullptr) {
                sBatch = &batch;
                rvlNativePacket(batch.packets[0], batch.light, batch.ambient);
                sBatch = nullptr;
                sBatchUpload = nullptr;
                sBatchDraws += count > 1;
                sBatchedPackets += count > 1 ? count : 0;
            } else {
                for (u32 i = 0; i < count; i++) {
                    rvlNativePacket(batch.packets[i], batch.light, batch.ambient);
                }
            }
        }
        batch.count = 0;
    }

    void drawBatches() {
        if (!sBatchesOpen) {
            return;
        }
        for (Batch& batch : sBatches) {
            if (batch.count != 0) {
                drawBatch(batch);
            }
        }
        sBatchesOpen = false;
    }
}  // namespace

// The end of a drawer: the batches still open are drawn.
void rvlNativeBatchFlush() {
    drawBatches();
    sLoneShape = nullptr;
    forgetPlaced();
}

// True when the packet was taken for a batch (drawn by a later call or rvlNativeBatchFlush), or
// is not to be drawn (rvlNativePacketInView left it out). False: the caller draws the packet.
bool rvlNativeBatchPacket(J3DShapePacket* pPacket, const ActorLightInfo* pLight, bool ambient) {
    // Not for a model with a far model: its first packet draws the whole instance
    // (rvlNativeFarPacket), itself in view or not.
    if (sLeftOutNext < sLeftOutCount && sLeftOut[sLeftOutNext] == pPacket) {
        sLeftOutNext++;
        if (sModel != nullptr && sModel->farVertexCount == 0) {
            return true;
        }
    }
    if (pPacket == nullptr || pPacket->mpShape == nullptr || pPacket->mpModel == nullptr ||
        pPacket->getBaseMtxPtr() == nullptr) {
        return false;
    }
    // Most shapes are drawn once in a picture: they stay out of the batches, which would only
    // cost them time, until a drawer brings a second packet of theirs.
    const u32 bit = 1u << (pPacket->mpShape->getIndex() & 31);
    if (sModel != nullptr && (sModel->manyDrawn & bit) == 0) {
        if (sLoneShape != pPacket->mpShape) {
            drawBatches();
            sLoneShape = pPacket->mpShape;
            return false;
        }
        sModel->manyDrawn |= bit;
    }
    const bool free = orderFree();
    const bool can = batchable(pPacket);
    // A small decoration of the Observatory is not drawn, as in rvlNativeFarPacket.
    if (can && sModel->decor && sDelta == nullptr &&
        decorHidden(pPacket, pPacket->mpModel, pPacket->mpModel->getModelData(), *sModel)) {
        sDecorHidden++;
        return true;
    }
    const Placed* placed = can ? place(pPacket, *sModel) : nullptr;
    if (placed == nullptr) {
        if (!free) {
            drawBatches();
        }
        return false;
    }
    const u32 index = pPacket->mpShape->getIndex();
    const u32 slots = sModel->groups[sModel->firstGroup[index]].matrixCount;
    if (placed->where == RVL_VIEW_OUTSIDE) {
        rvlNativeCountLeftOut();
        return true;
    }
    const ValueSource values = valueSource(pPacket->mpModel);
    const N3DGroup& grp = sModel->groups[sModel->firstGroup[index]];
    Batch* batch = nullptr;
    int ownUnits = 0;
    for (Batch& b : sBatches) {
        if (b.count == 0) {
            if (batch == nullptr) {
                batch = &b;
            }
        } else if (b.shape == index && b.ambient == ambient && sameLight(b.light, pLight) &&
                   (ownUnits = differentMatrices(b.values, values)) >= 0 &&
                   copiesFit(grp, b.ownUnits | ownUnits, b.count + 1)) {
            batch = &b;
            break;
        } else if (!free) {
            drawBatch(b);
            batch = &b;
        }
    }
    if (batch == nullptr) {
        batch = &sBatches[sNextBatch];
        sNextBatch = (sNextBatch + 1) % 8;
        drawBatch(*batch);
    }
    placed = place(pPacket, *sModel);  // drawBatch may have placed another
    if (batch->count == 0) {
        batch->shape = index;
        batch->light = pLight;
        batch->ambient = ambient;
        batch->values = values;
        batch->inView = true;
        batch->ownUnits = 0;
    } else {
        batch->ownUnits |= static_cast< u8 >(ownUnits);
    }
    batch->own[batch->count] = values.snapshot;
    batch->inView = batch->inView && placed->where != RVL_VIEW_UNKNOWN;
    memcpy(batch->matrices[batch->count * slots], placed->matrices, slots * sizeof(Mtx));
    batch->packets[batch->count++] = pPacket;
    sBatchesOpen = true;
    sPlaced.packet = nullptr;
    if (!copiesFit(grp, batch->ownUnits, batch->count + 1)) {
        drawBatch(*batch);
    }
    return true;
}

// ##############################################################################################
// # Drawing a packet                                                                           #
// #                                                                                            #
// # One J3D packet: its shape's groups are uploaded if needed and drawn with the position      #
// # matrices of the model's joints, each through native_submit.cpp. Materials that test alpha  #
// # before depth (ZCompLoc) draw the depths first, then the colour on them.                    #
// ##############################################################################################
bool rvlNativePacket(J3DShapePacket* pPacket, const ActorLightInfo* pActorLight, bool materialAmbient) {
    ModelDrawTimer drawTimer(true);
    u64 mark = gGXProfileOn ? hostGetTick() : 0;
    if (pPacket == nullptr || pPacket->mpShape == nullptr || pPacket->mpModel == nullptr ||
        pPacket->getBaseMtxPtr() == nullptr || sModel == nullptr ||
        sModel->model != pPacket->mpModel->getModelData() || !isLive(*sModel)) {
        return fallback(FB_USER_DATA);
    }
    J3DShape* shape = pPacket->mpShape;
    if (shape->getMaterial() == nullptr) {
        return fallback(FB_USER_DATA);
    }
    NativeModel& n = *sModel;
    u32 index = shape->getIndex();
    if (index >= n.shapeCount) {
        return fallbackShape(SHAPE_BAD_INDEX);
    }
    const N3DShape& s = n.shapes[index];
    if ((sSkinning || sCpuPositions) && !(s.mask & ATTR_SOURCE_POS)) {
        // n3d.py leaves the source positions out of models without animations or fur only.
        if (gGXProfile.nativeFallbacks[FB_MODEL_FLAGS] < 8) {
            hostLog("native: draw skipped: %s needs source positions it was converted without\n", n.path);
        }
        return fallback(FB_MODEL_FLAGS);
    }
    if (s.mode > 3) {
        return fallbackShape(SHAPE_BAD_INDEX);
    }
    // A shape with no groups was merged into another (tools/3ds/native/n3d.py merge_shapes).
    if (sCullAll || pPacket->checkFlag(J3DShpFlag_Hidden) || s.groupCount == 0) {
        return true;
    }
    bool billboard = s.mode == 1 || s.mode == 2;
    if (billboard) {
        gGXProfile.nativeBillboards++;
    }
    // Left out before anything is prepared for it ("Where a packet is").
    const Placed* placed = sBatch == nullptr && sFur == nullptr ? place(pPacket, n) : nullptr;
    sPlaced.packet = nullptr;  // for this draw alone: the next one may have another view
    if (placed != nullptr && placed->where == RVL_VIEW_OUTSIDE) {
        rvlNativeCountLeftOut();
        return true;
    }
    // A lent material (findMaterialOwner) has no snapshot under this model: its live values.
    const MatValues* values = nullptr;
    J3DTexture* const drawnTextures = sTextures;
    J3DMaterial* own = shape->getMaterial();
    if (own == sBegunMaterial) {
        const ValueSource source = valueSource(pPacket->mpModel);
        values = &valuesOf(source);
        sTextures = source.textures;
    } else if (sBegunMaterial != nullptr && pPacket->mpDisplayListObj != nullptr) {
        // Materials made from the same file entry share one diff flag, and DrawBuffer::initTable
        // gives them one drawer, begun with the first of them. On the Wii each packet then calls
        // its own differed display list, with what its own material's animations changed
        // (texture, colours, matrices). Here: that material's own values. Dino Piranha's two
        // petal rings (FlowerFirst_Mat_v, FlowerSecond_Mat_v) are such a pair: when
        // flowerhalf.btp made the first ring's texture the transparent one, the second ring took
        // it too and the head lost all its petals (AppleBerries, 9 Nov).
        J3DModelData* data = pPacket->mpModel->getModelData();
        const u16 ownIndex = own->getIndex();
        if (data != nullptr && ownIndex < data->getMaterialNum() &&
            data->getMaterialNodePointer(ownIndex) == own &&
            own->getDiffFlag() == sBegunMaterial->getDiffFlag()) {
            values = findSnapshot(snapshotOwner(pPacket->mpModel), ownIndex);
            if (values == nullptr) {
                static MatValues sSiblingValues;
                fillValues(own, sSiblingValues);
                values = &sSiblingValues;
                sApplied = nullptr;  // the same record holds another material's values each time
            }
        }
    }
    if (values == nullptr) {
        values = &liveValues();
    }
    const bool applied = values == sApplied || applyValues(*values);
    sTextures = drawnTextures;
    if (!applied) {
        sApplied = nullptr;
        return fallback(FB_TEXTURE);
    }

    // This direct path does not invoke legacy display lists or load state through GX.
    partLap(mark, PART_PACKET_VALUES);
    u64 setupStart = gGXProfileOn ? hostGetTick() : 0;
    RvlNativeDraw& d = sDraw;
    d.normals = (s.mask & ATTR_NRM) != 0;
    d.actorLight = pActorLight;
    d.state = &sState;
    d.ownAmbient = materialAmbient;
    if (sFur != nullptr) {
        applyFur(d, sFurLayer);
    }
    // A channel may also name lights an ActorLightInfo does not load (3-7: the coin's specular
    // light, point lights): they are left out (setLightList) and the packet is drawn. Refusing it
    // made parts of the scene vanish and come back as the light state changed (CIA 0.11.5).
    if (pActorLight != nullptr && gGXProfileOn) {
        for (u32 c = 0; c < 2; c++) {
            const u32 colorMask = ((d.colorCtrl[c] >> 2) & 0xF) | (((d.colorCtrl[c] >> 11) & 0xF) << 4);
            const u32 alphaMask = ((d.alphaCtrl[c] >> 2) & 0xF) | (((d.alphaCtrl[c] >> 11) & 0xF) << 4);
            if ((colorMask & ~0x3u) != 0 || (alphaMask & ~0x7u) != 0) {
                gGXProfile.nativeFallbacks[FB_LIGHTS]++;  // still counted, for the log
                break;
            }
        }
    }
    J3DModel* model = pPacket->mpModel;
    J3DModelData* modelData = model->getModelData();
    if (modelData == nullptr) {
        return fallback(FB_USER_DATA);
    }
    // Models loaded with J3DMdlDataFlag_ConcatView (most of the game's) make their view-space
    // matrices at draw time: the packet's base (view) matrix times the joint's animation matrix
    // (J3DShapeMtxConcatView::loadMtxConcatView_PNGP); the others read the matrix buffer.
    bool concatView = (modelData->getFlag() & 0x10) != 0;
    J3DTexMtxObj* texMtxObj = pPacket->getTexMtxObj();
    // ShapePacketUserData replaces the per-joint texture-matrix setup that the Wii
    // display list performed. The same CPU calculation used by concat-view packets
    // represents its POS/NRM and environment-map generators when an object exists.
    Mtx userDataTexMtx[8];
    Mtx44 userDataEffectMtx[8];
    J3DTexMtxObj userDataTexMtxObj;
    if (sHasUserData && texMtxObj == nullptr) {
        u32 texGenCount = shape->getMaterial()->getTexGenNum();
        if (texGenCount > 8) {
            return fallback(FB_USER_DATA);
        }
        for (u32 i = 0; i < texGenCount; i++) {
            const MatValues& live = liveValues();
            if (live.texMtxValid & (1 << i)) {
                memcpy(userDataTexMtx[i], live.texMtx[i], sizeof(Mtx));
            } else {
                PSMTXIdentity(userDataTexMtx[i]);
            }
            memset(userDataEffectMtx[i], 0, sizeof(Mtx44));
            userDataEffectMtx[i][0][0] = userDataEffectMtx[i][1][1] = userDataEffectMtx[i][2][2] = userDataEffectMtx[i][3][3] = 1.0f;
        }
        userDataTexMtxObj.mpTexMtx = userDataTexMtx;
        userDataTexMtxObj.mpEffectMtx = userDataEffectMtx;
        userDataTexMtxObj.mTexMtxNum = static_cast< u16 >(texGenCount);
        texMtxObj = &userDataTexMtxObj;
    }
    sDeferredTexMtx = texMtxObj != nullptr && (concatView || sHasUserData);
    sDeferredTexInvalid = false;
    for (u32 u = 0; u < d.unitCount; u++) {
        d.gen[u].direct = sDeferredTexMtx;
    }
    if (sDeferredTexMtx) {
        if (!(s.mask & ATTR_TEXMTX) || texMtxObj->getNumTexMtx() > 8) {
            return fallback(FB_USER_DATA);
        }
        sDeferredTexGenCount = texMtxObj->getNumTexMtx();
        for (u32 u = 0; u < d.unitCount; u++) {
            if (!d.gen[u].generated || sUnitCoord[u] >= sDeferredTexGenCount) {
                return fallback(FB_USER_DATA);
            }
        }
        J3DDifferedTexMtx::sTexGenBlock = shape->getMaterial()->getTexGenBlock();
        J3DDifferedTexMtx::sTexMtxObj = texMtxObj;
    }
    static Mtx sMatrices[10];
    const bool noMatrix = shape->checkFlag(J3DShpFlag_NoMtx);
    const bool fromJoints = sOverrideMatrix == nullptr && !sSkinning && !noMatrix && !billboard;
    const bool plain = plainShape(pPacket, s) && sFur == nullptr;
    const N3DGroup* groups = n.groups + n.firstGroup[index];
    bool submitted = false;
    partLap(mark, PART_PACKET_SETUP);
    for (u32 g = 0; g < s.groupCount; g++) {
        const N3DGroup& grp = groups[g];
        if (gGXProfileOn) {
            mark = hostGetTick();  // the group's matrices start here
        }
        if (grp.matrixCount > 10) {
            return !submitted ? fallbackShape(SHAPE_MISSING_MATRIX_TABLE) : true;
        }
        d.matrixCount = grp.matrixCount;
        d.inView = false;
        const Mtx* matrices = sMatrices;
        if (sBatch != nullptr) {
            matrices = sBatch->matrices;
            d.matrixCount = grp.matrixCount * sBatch->count;
            d.inView = sBatch->inView;
        } else if (placed != nullptr) {
            matrices = placed->matrices;
            d.inView = placed->where == RVL_VIEW_IN;
        } else if (fromJoints) {
            if (!groupMatrices(pPacket, grp, sMatrices)) {
                return fallback(FB_USER_DATA);
            }
            const int where = plain ? groupView(n, index, g, sMatrices) : RVL_VIEW_UNKNOWN;
            if (where == RVL_VIEW_OUTSIDE) {
                rvlNativeCountLeftOut();
                submitted = true;
                continue;
            }
            d.inView = where == RVL_VIEW_IN;
        }
        for (u32 k = 0; k < d.matrixCount; k++) {
            d.matrices[k] = matrices[k];
            if (matrices != sMatrices || fromJoints) {
                continue;
            }
            const u16 drw = grp.matrices[k] != 0xFFFF ? grp.matrices[k] : grp.matrices[0];
            if (sOverrideMatrix != nullptr) {
                d.matrices[k] = sOverrideMatrix;
            } else if (sSkinning || noMatrix) {
                d.matrices[k] = *pPacket->getBaseMtxPtr();
            } else if (drw == 0xFFFF) {
                d.matrices[k] = kIdentity;
            } else {
                if (!billboardMatrix(pPacket, s.mode, drw, sMatrices[k])) {
                    return fallback(FB_USER_DATA);
                }
            }
        }
        if (gGXProfileOn) {
            countMirroredMatrices(d, modelData, shape->getMaterial(), index);
        }
        if (sDeferredTexMtx) {
            sDeferredMatrixCount = d.matrixCount;
            for (u32 k = 0; k < d.matrixCount; k++) {
                J3DDifferedTexMtx::loadExecute(d.matrices[k], sDeferredTexMatrices[k]);
            }
        }
        Upload* up;
        sDeferredTexInvalid = false;
        partLap(mark, PART_PACKET_MATRICES);
        const u64 uploadStart = gGXProfileOn ? hostGetTick() : 0;
        const bool uploaded = uploadGroup(n, index, g, up);
        if (gGXProfileOn) {
            sUploadTicks += hostGetTick() - uploadStart;
        }
        if (!uploaded) {
            return fallback(sDeferredTexInvalid ? FB_USER_DATA : FB_UPLOAD);
        }
        if (!submitted) {
            submitted = true;
        }
        const Upload* source = sBatchUpload != nullptr ? sBatchUpload : up;
        d.ownUnits = 0;
        if (sBatchUpload != nullptr && sBatch->ownUnits != 0) {
            setOwnMatrices(d, *sBatch, grp);
        }
        d.first = source->first;
        d.indices = source->indices;
        d.indexCount = grp.indexCount * (sBatchUpload != nullptr ? sBatch->count : 1);
        sSubmittedTriangles += d.indexCount / 3;
        const GroupBounds* bounds = boundsOf(source->bounds);
        d.spheres = bounds != nullptr ? bounds->spheres : nullptr;
        d.slotMask = bounds != nullptr ? bounds->slotMask : 0;
        if (sBatchUpload != nullptr) {
            d.slotMask &= (1u << d.matrixCount) - 1;  // the copies past the batch are not drawn
        }
        d.chunks = bounds != nullptr && bounds->chunkCount != 0 ? &sChunks[bounds->chunkFirst] : nullptr;
        d.chunkCount = bounds != nullptr ? bounds->chunkCount : 0;
        if (sLens.image != nullptr && d.distort == RVL_DISTORT_MEAN && sLens.cuts == 0) {
            d.distortUnits = rvlNativeMoveFacets(sLens, d) ? 0 : 1;  // else the mean move
            noteCrystal(d);
        } else if (sLens.image != nullptr && d.distort == RVL_DISTORT_MEAN) {
            sLens.fromNormal = sLens.matrix >= 0 ? values->texMtx[sLens.matrix] : nullptr;
            d.lens = rvlNativeBend(sLens, d, grp.vertexCount) ? sLens.move : 0.0f;
        }
        u64 submitStart = gGXProfileOn ? hostGetTick() : 0;
        if (!depthFirst(d)) {
            return fallback(FB_SUBMIT);
        }
        bool drawn = rvlNativeDrawSubmit(d);
        if (drawn && sAlphaSplit && sFur == nullptr) {
            sAlphaSplitState = *d.state;
            sAlphaSplitState.alphaTestFunc = sAlphaSplitFunc;
            sAlphaSplitState.alphaRef = sAlphaSplitRef;
            d.state = &sAlphaSplitState;
            drawn = rvlNativeDrawSubmit(d);
        }
        if (d.distort == RVL_DISTORT_TWO_DRAWS || d.distort == RVL_DISTORT_MASKED_DRAWS) {
            for (d.distortDraw = 1; drawn && d.distortDraw < d.distortSamples; d.distortDraw++) {
                drawn = rvlNativeDrawSubmit(d);
            }
            d.distortDraw = 0;
        }
        d.state = &sState;
        if (!drawn) {
            return fallback(FB_SUBMIT);
        }
        u32 passes = 0;
        for (u32 p = 0; p < sPassCount && sFur == nullptr; p++) {
            if (sPassIdle[p]) {
                continue;
            }
            passes++;
            const u32 channel = d.rasChannel;
            d.state = &sPassStates[p];
            d.rasChannel = sPassChannels[p];
            const bool passSubmitted = sPassOwnUnits[p] != 0 ? submitOwnUnits(n, index, g, p, s) : rvlNativeDrawSubmit(d);
            d.state = &sState;
            d.rasChannel = channel;
            if (!passSubmitted) {
                return fallback(FB_SUBMIT);
            }
        }
        if (gGXProfileOn) {
            sNativeSubmitTicks += hostGetTick() - submitStart;
            sNativeSubmitCalls++;
            n.submitTicks += hostGetTick() - submitStart;
            n.submitDraws += 1 + passes;
        }
    }
    if (gGXProfileOn) {
        sNativeSetupTicks += hostGetTick() - setupStart;
    }
    return true;
}

// ##############################################################################################
// # Early culling                                                                              #
// #                                                                                            #
// # DrawBufferShapeDrawer::draw asks this before it begins a material: false when the packet   #
// # is not to be drawn ("Where a packet is"). A material none of whose packets is in view is   #
// # not begun. In the Comet Observatory (0.24.12 log) the render worker threw away 1000-2100   #
// # draws in 100 loops as wholly outside the view, each with its material, matrices and copy   #
// # already made on core 0. Anything it cannot place cheaply counts as in view: billboards,    #
// # skinned or CPU-made positions, groups not uploaded yet, a matrix override.                 #
// ##############################################################################################
namespace {
    u32 sEarlyCulled;

    bool leftOut(J3DShapePacket* p) {
        J3DModelData* data = p->mpModel->getModelData();
        const NativeModel* n = data != nullptr ? findModel(data) : nullptr;
        const u32 index = p->mpShape->getIndex();
        if (n == nullptr || index >= n->shapeCount) {
            return false;
        }
        if (n->scenery != nullptr && sceneryDrawn(p, *n)) {
            return true;
        }
        const N3DShape& s = n->shapes[index];
        const N3DGroup* groups = n->groups + n->firstGroup[index];
        if (s.groupCount == 1) {
            sPlaced.packet = nullptr;
            const Placed* placed = place(p, *n);
            return placed != nullptr && placed->where == RVL_VIEW_OUTSIDE;
        }
        // No groups: merged into another shape (n3d.py merge_shapes), nothing to draw.
        bool out = s.groupCount == 0 || plainShape(p, s);
        for (u32 g = 0; g < s.groupCount && out; g++) {
            static Mtx sMatrices[10];
            out = groups[g].matrixCount <= 10 && groupMatrices(p, groups[g], sMatrices) &&
                  groupView(*n, index, g, sMatrices) == RVL_VIEW_OUTSIDE;
        }
        return out;
    }
}  // namespace

bool rvlNativePacketInView(J3DShapePacket* pPacket) {
    if (pPacket == nullptr || pPacket->mpShape == nullptr || pPacket->mpModel == nullptr ||
        pPacket->getBaseMtxPtr() == nullptr || !leftOut(pPacket)) {
        return true;
    }
    if (sLeftOutCount < 32) {
        sLeftOut[sLeftOutCount++] = pPacket;
    }
    return false;
}

void rvlNativeCountEarlyCulled(u32 packets) {
    sEarlyCulled += packets;
    forgetPlaced();
}

bool rvlNativeDrawFurLayer(J3DModel* pLayer, u32 shapeIndex, const RvlNativeFurMaterial& rMaterial, const ActorLightInfo* pActorLight) {
    if (pLayer == nullptr || pLayer->getModelData() == nullptr || shapeIndex >= pLayer->getModelData()->getShapeNum()) {
        return false;
    }
    J3DShapePacket* packet = pLayer->getShapePacket(static_cast< u16 >(shapeIndex));
    if (packet == nullptr || packet->mpShape == nullptr || packet->mpShape->getMaterial() == nullptr) {
        return false;
    }
    sFur = &rMaterial;
    sFurLayer = pLayer;
    bool submitted = rvlNativeBegin(packet->mpShape->getMaterial(), packet, false) && rvlNativePacket(packet, pActorLight);
    sFur = nullptr;
    sCpuPositions = false;
    return submitted;
}

// ##############################################################################################
// # For other drawers                                                                          #
// #                                                                                            #
// # The native material state for code that draws its own geometry with a model's material     #
// # (ElectricRailHolder), and simple model draws with one colour (DirectDraw.cpp).             #
// ##############################################################################################
bool rvlNativeMaterialState(J3DMaterial* pMaterial, J3DShapePacket* pPacket, HostGfxState& rState, f32 (*pTexMtx)[3][4],
                            u32& rRasterColor) {
    // The values of the packet's own model: the red and the yellow rails share one material, and
    // its live values are those of the last one animated (Battlerock's yellow rails drew red).
    if (pMaterial == nullptr || pPacket == nullptr || !rvlNativeBegin(pMaterial, pPacket, false) ||
        !applyValues(pPacket->mpModel != nullptr ? valuesOf(valueSource(pPacket->mpModel)) : liveValues())) {
        return false;
    }
    rState = sState;
    const RvlNativeDraw& d = sDraw;
    for (u32 u = 0; u < 3; u++) {
        const f32* m = u < d.unitCount ? d.gen[u].matrix : nullptr;
        for (u32 r = 0; r < 3; r++) {
            for (u32 c = 0; c < 4; c++) {
                pTexMtx[u][r][c] = m != nullptr ? m[r * 4 + c] : (r == c ? 1.0f : 0.0f);
            }
        }
    }
    // Channel control bit 0: the material colour from the vertex (1) or the register (0).
    const u32 channel = d.rasChannel & 1;
    rRasterColor = (d.colorCtrl[channel] & 1) ? 0xFFFFFFFFu : d.matColor[channel];
    return true;
}

bool rvlNativeDrawSimpleModel(J3DModelData* pModelData, const f32 (*pViewMtx)[4], const HostGfxState& rState, u32 color) {
    return rvlNativeDrawSimpleModelSlots(pModelData, pViewMtx, nullptr, rState, color);
}

bool rvlNativeDrawSimpleModelSlots(J3DModelData* pModelData, const f32 (*pViewMtx)[4], const f32 (*const* pSlots)[4],
                                   const HostGfxState& rState, u32 color) {
    NativeModel* n = pModelData != nullptr ? findModel(pModelData) : nullptr;
    if (n == nullptr || !isLive(*n)) {
        return false;
    }
    sSkinning = false;
    sCpuPositions = false;
    sDeferredTexMtx = false;
    sDraw.rasChannel = 0;
    for (u32 u = 0; u < 3; u++) {
        sUnitRow[u] = 0xFF;
        sUnitCoord[u] = 0;
        sUnitStq[u] = sUnitAbc1[u] = 0;
        sGenTexMtx[u] = -1;
    }
    sUploadKey = 0x53494D00u;  // "SIM": positions only
    sUploadKeyExact = true;
    RvlNativeDraw d = RvlNativeDraw();
    d.state = &rState;
    d.matColor[0] = d.matColor[1] = color;
    bool submitted = false;
    for (u32 shape = 0; shape < n->shapeCount; shape++) {
        const N3DShape& s = n->shapes[shape];
        for (u32 g = 0; g < s.groupCount; g++) {
            const N3DGroup& grp = n->groups[n->firstGroup[shape] + g];
            Upload* up;
            sDeferredTexInvalid = false;
            if (grp.matrixCount > 10 || !uploadGroup(*n, shape, g, up)) {
                continue;
            }
            d.matrixCount = grp.matrixCount;
            for (u32 k = 0; k < d.matrixCount; k++) {
                d.matrices[k] = pSlots != nullptr && pSlots[k] != nullptr ? pSlots[k] : pViewMtx;
            }
            d.first = up->first;
            d.indices = up->indices;
            d.indexCount = grp.indexCount;
            const GroupBounds* bounds = boundsOf(up->bounds);
            d.spheres = bounds != nullptr ? bounds->spheres : nullptr;
            d.slotMask = bounds != nullptr ? bounds->slotMask : 0;
            d.chunks = bounds != nullptr && bounds->chunkCount != 0 ? &sChunks[bounds->chunkFirst] : nullptr;
            d.chunkCount = bounds != nullptr ? bounds->chunkCount : 0;
            submitted |= rvlNativeDrawSubmit(d);
        }
    }
    return submitted;
}

// ##############################################################################################
// # Far models                                                                                 #
// #                                                                                            #
// # An instance whose far model's sphere is under kFarPixels pixels of radius on screen draws  #
// # as that one draw (far.py), in place of all its packets. The instance decides at its first  #
// # packet of the frame (DrawBufferShapeDrawer::draw), lit by the light loaded for that        #
// # packet, and its other packets then follow that decision. Back to the full model past       #
// # kNearPixels.                                                                               #
// #                                                                                            #
// # Simplified scenery (scenery.py): the planets of the galaxies, by kPlanetLow below, and     #
// # 11 large models of the Comet Observatory, whose opaque                                     #
// # materials alone are in the far model. It is drawn alone from FadeRange::away units between #
// # the camera and the model's box, and the whole model alone under FadeRange::near. Between   #
// # the two the whole model is drawn with the far one over it, fainter the nearer it is        #
// # (drawScenery): the swap in one picture was seen on the Terrace's dome (CIA 0.25.71). A     #
// # dome is over 3800 units from a camera at the Observatory's centre, simplified there and    #
// # whole at the foot of the first steps down.                                                 #
// ##############################################################################################

namespace {
    const f32 kFarPixels = 16.0f;
    const f32 kNearPixels = 20.0f;
    struct FadeRange {
        f32 near, away;
    };
    const FadeRange kDomeRange = {2800.0f, 3700.0f}, kSceneryRange = {1400.0f, 2000.0f};
    // A planet's Low model takes over 10,000 units from Mario to its centre (LodCtrl).
    // The camera is less than kPlanetCamera nearer: by then the planet is simplified all over.
    const f32 kPlanetLow = 10000.0f, kPlanetCamera = 1500.0f, kPlanetNear = 0.7f;
    const f32 kPlanetLeast = 3000.0f;
    // Over the whole model, the far one is this much nearer the camera (0.998 hid leaves on it).
    const f32 kFadeCloser = 0.9998f;

    struct FarInstance {
        const J3DModel* model;
        u32 pass;
        bool far;
    };
    FarInstance sFarInstances[512];  // power of two
    u32 sFarDrawn, sFarPackets, sFarUploads;
    // Draws of a DrawBuffer (rvlNativeFarPrepare): an instance decides once in each, so that a
    // buffer drawn twice in a frame draws its far instances both times.
    u32 sFarPass = 1;

    FarInstance& farInstance(const J3DModel* model) {
        return sFarInstances[(reinterpret_cast< u32 >(model) * 2654435761u >> 23) & 511];
    }

    bool inScenery(const NativeModel& n, const J3DShape* shape) {
        const J3DMaterial* m = const_cast< J3DShape* >(shape)->getMaterial();
        return m != nullptr && (n.scenery->materials >> m->getIndex() & 1) != 0;
    }

    // A material already drawn in this pass's scenery need not be begun (leftOut).
    bool sceneryDrawn(const J3DShapePacket* pPacket, const NativeModel& n) {
        const FarInstance& e = farInstance(pPacket->mpModel);
        return n.farVertexCount != 0 && e.model == pPacket->mpModel && e.pass == sFarPass &&
               e.far && inScenery(n, pPacket->mpShape);
    }

    // Which colours the scenery has now: 0 asleep, 1 awake, -1 while it wakes.
    s32 sceneryEnd(const Scenery& scenery, J3DModelData* pData) {
        const SceneryRegister* registers =
            reinterpret_cast< const SceneryRegister* >(&scenery + 1);
        bool is[2] = {true, true};
        for (u32 i = 0; i < scenery.registerCount && (is[0] || is[1]); i++) {
            const SceneryRegister& r = registers[i];
            J3DTevBlock* tev = pData->getMaterialNodePointer(r.material)->getTevBlock();
            s16 now[3];
            if (r.reg < 4) {
                const J3DGXColorS10* c = tev->getTevColor(r.reg);
                now[0] = c->r, now[1] = c->g, now[2] = c->b;
            } else {
                const J3DGXColor* c = tev->getTevKColor(r.reg - 4);
                now[0] = c->r, now[1] = c->g, now[2] = c->b;
            }
            for (u32 end = 0; end < 2; end++) {
                is[end] = is[end] && memcmp(now, r.ends[end], sizeof(now)) == 0;
            }
        }
        return is[1] ? 1 : is[0] ? 0 : -1;
    }

    // How much of the far model is seen, 0 to 1, by the camera's distance from the scenery's
    // box. 0 while its colours are not those of an end. matrix, from the model to the view,
    // turns, moves and scales alike in every direction.
    f32 sceneryShare(NativeModel& n, J3DModelData* pData, const Mtx& matrix) {
        Scenery& scenery = *n.scenery;
        const f32 scale2 = matrix[0][0] * matrix[0][0] + matrix[1][0] * matrix[1][0] +
                           matrix[2][0] * matrix[2][0];
        if (!(scale2 > 0.0f)) {
            return 0.0f;
        }
        f32 away = 0.0f;
        for (u32 k = 0; k < 3; k++) {
            f32 camera = 0.0f;
            for (u32 row = 0; row < 3; row++) {
                camera -= matrix[row][k] * matrix[row][3];
            }
            camera /= scale2;
            const f32 past = camera < scenery.low[k]    ? scenery.low[k] - camera
                             : camera > scenery.high[k] ? camera - scenery.high[k]
                                                        : 0.0f;
            away += past * past;
        }
        away *= scale2;
        FadeRange range = kSceneryRange;
        if (n.isPlanet) {
            const f32 size = n.farSphere[0][3] * std::sqrt(scale2);
            range.away = kPlanetLow - kPlanetCamera - size;
            if (range.away < kPlanetLeast) {
                return 0.0f;  // so large that it fills the screen from where it would change
            }
            range.near = range.away * kPlanetNear;
        } else if (strstr(n.path, "domeentrance") != nullptr) {
            range = kDomeRange;
        }
        if (!(away > range.near * range.near)) {
            return 0.0f;
        }
        const s32 end = sceneryEnd(scenery, pData);
        if (end >= 0 && end != scenery.end) {
            scenery.end = end;
            n.farUpload.indices = nullptr;  // the other colours
        }
        const f32 share = (std::sqrt(away) - range.near) / (range.away - range.near);
        return end < 0 ? 0.0f : share < 1.0f ? share : 1.0f;
    }

    // Is the scenery's box off screen? Its materials are then done for this pass, undrawn: a
    // corner of theirs in view by their own spheres had the whole of it sent.
    bool sceneryOffScreen(const NativeModel& n, const Mtx& matrix) {
        f32 half[3];
        for (u32 k = 0; k < 3; k++) {
            half[k] = (n.scenery->high[k] - n.scenery->low[k]) * 0.5f;
        }
        u8 halves[1][4];
        rvlNativeBoxHalves(half, n.farSphere[0][3], halves[0]);
        u32 serial;
        const f32(*clip)[4] = rvlNativeViewToClip(&serial);
        return rvlNativeViewTest(clip, serial, matrix, n.farSphere, halves, 1) ==
               RVL_VIEW_OUTSIDE;
    }

    // The far model's vertices in the persistent arena, read from its file when not there.
    bool uploadFar(NativeModel& n) {
        Upload& up = n.farUpload;
        if (up.indices != nullptr && hostGfxArenaUse(up.first, up.epoch)) {
            return true;
        }
        up.indices = nullptr;
        char path[384];
        if (!farPath(n, path)) {
            return false;
        }
        waitForEarly(path);
        UploadReadTimer farTimer(n.farEarly == nullptr);
        const u32 vertexBytes = n.farVertexCount * sizeof(FarVertex);
        const u32 dataBytes = vertexBytes + n.farIndexCount * 2;
        u8* readData = nullptr;  // from the card just for this
        const u8* data = nullptr;
        bool ok = true;
        if (n.farEarly != nullptr && farHeaderSize(n.scenery) + dataBytes <= n.farEarlySize) {
            data = n.farEarly + farHeaderSize(n.scenery);
        } else {
            void* file = hostFileOpen(path);
            if (file == nullptr) {
                return false;
            }
            readData = static_cast< u8* >(mallocOverEarly(dataBytes));
            ok = readData != nullptr && readAt(file, readData, dataBytes, farHeaderSize(n.scenery));
            hostFileClose(file);
            data = readData;
        }
        // No unit takes an input (0, 0, 1 in each): compact vertices (gfx.c).
        u8* out = nullptr;
        u16* indices = nullptr;
        const u32 first = ok ? hostGfxArenaAllocKept(n.farVertexCount, n.farIndexCount, 1, &out,
                                                     &indices)
                             : HOST_GFX_NO_ARENA;
        const u32 base = first % 65536;
        ok = first != HOST_GFX_NO_ARENA && n.farVertexCount <= 65536 - base;
        for (u32 i = 0; ok && i < n.farVertexCount; i++) {
            FarVertex v;
            memcpy(&v, data + i * sizeof(FarVertex), sizeof(v));
            if (n.scenery != nullptr && n.scenery->end == 0) {
                v.rgba[0] = v.pad;
                v.rgba[1] = v.pad2[0];
                v.rgba[2] = v.pad2[1];
            }
            HostGfxModelVertex o;
            memset(&o, 0, sizeof(o));
            o.x = v.pos[0] * n.farPosScale;
            o.y = v.pos[1] * n.farPosScale;
            o.z = v.pos[2] * n.farPosScale;
            o.nx = v.nrm[0] / 127.0f;
            o.ny = v.nrm[1] / 127.0f;
            o.nz = v.nrm[2] / 127.0f;
            memcpy(o.rgba, v.rgba, 4);
            for (u32 u = 0; u < 3; u++) {
                o.tex[u][2] = 1.0f;
            }
            memcpy(out + i * HOST_GFX_COMPACT_VERTEX, &o, HOST_GFX_COMPACT_VERTEX);
        }
        const u16* src = ok ? reinterpret_cast< const u16* >(data + vertexBytes) : nullptr;
        for (u32 i = 0; ok && i < n.farIndexCount; i++) {
            u16 k;
            memcpy(&k, src + i, 2);
            ok = k < n.farVertexCount;
            indices[i] = static_cast< u16 >(base + k);
        }
        free(readData);
        if (!ok) {
            n.farVertexCount = 0;  // no far model for it any more
            return false;
        }
        up.epoch = hostGfxArenaEpochOf(first);
        up.first = first;
        up.indices = indices;
        sFarUploads++;
        return true;
    }

    bool submitFar(const NativeModel& n, const HostGfxState& state, const Mtx& matrix,
                   const ActorLightInfo* light) {
        RvlNativeDraw d = RvlNativeDraw();
        d.state = &state;
        d.unitCount = 0;
        d.rasChannel = 0;
        d.colorCtrl[0] = n.farColorCtrl;
        d.alphaCtrl[0] = 0;  // unlit, from the register: opaque
        d.matColor[0] = 0xFFFFFFFFu;
        d.ambColor[0] = n.farAmbColor;
        d.matrices[0] = matrix;
        d.matrixCount = 1;
        d.normals = true;
        d.actorLight = light;
        d.first = n.farUpload.first;
        d.indices = n.farUpload.indices;
        d.indexCount = n.farIndexCount;
        d.spheres = n.farSphere;
        d.slotMask = 1;
        return rvlNativeDrawSubmit(d);
    }

    // The scenery to draw over its whole model, once that is drawn. A DrawBuffer has 1 model, of
    // which more than these instances never fade at the same time: the rest would only not fade.
    struct Fade {
        NativeModel* model;
        f32 share;
        Mtx matrix;
        const ActorLightInfo* light;
    };
    Fade sFades[4];
    u32 sFadeCount;

    void drawFade(const Fade& fade) {
        NativeModel* n = fade.model;
        if (!uploadFar(*n)) {
            return;
        }
        HostGfxState st = n->farState;
        const u32 alpha = static_cast< u32 >(fade.share * 255.0f);
        HostGfxStage& stage = st.stages[0];
        stage.alphaSrc[0] = stage.alphaSrc[1] = stage.alphaSrc[2] = 0x0E;  // GPU_CONSTANT
        stage.alphaFunc = 0;                                               // GPU_REPLACE
        stage.constant = alpha << 24;
        st.blendEquation = 0;  // GPU_BLEND_ADD
        st.blendSrc = 6;       // GPU_SRC_ALPHA
        st.blendDst = 7;       // GPU_ONE_MINUS_SRC_ALPHA
        st.writeMask = 7;      // red, green and blue: no alpha, no depth
        if (submitFar(*n, st, fade.matrix, fade.light)) {
            sFarDrawn++;
        }
    }
}  // namespace

// DrawBuffer::drawOpa, a model's opaque materials (tools/3ds/configure.py wraps it).
extern "C" void __real__ZNK10DrawBuffer7drawOpaEv(const void* self);
extern "C" void __wrap__ZNK10DrawBuffer7drawOpaEv(const void* self) {
    __real__ZNK10DrawBuffer7drawOpaEv(self);
    for (; sFadeCount != 0; sFadeCount--) {
        drawFade(sFades[sFadeCount - 1]);
    }
}

void rvlNativeFarPrepare(J3DModel* pModel) {
    sFarPass++;
    J3DModelData* data = pModel != nullptr ? pModel->getModelData() : nullptr;
    NativeModel* n = data != nullptr ? findModel(data) : nullptr;
    if (n == nullptr || n->farVertexCount == 0 || n->farPrepared != 0 || sDelta != nullptr) {
        return;
    }
    // The main material's state, as its own draws take it: depth mode, fog, lighting channel.
    J3DMaterial* material = data->getMaterialNodePointer(n->farMaterial);
    J3DShape* shape = material != nullptr ? material->getShape() : nullptr;
    J3DShapePacket* packet = shape != nullptr ? pModel->getShapePacket(shape->getIndex()) : nullptr;
    if (packet == nullptr || !rvlNativeBegin(material, packet, false) ||
        !applyValues(liveValues())) {
        n->farPrepared = 2;
        return;
    }
    HostGfxState& st = n->farState;
    st = sState;
    st.textures[0] = st.textures[1] = st.textures[2] = nullptr;
    st.stageCount = 1;
    st.stages[0] = HostGfxStage();  // the lit vertex colour (GPU_PRIMARY_COLOR, replace)
    st.alphaTestFunc = 1;           // GPU_ALWAYS
    st.alphaRef = 0;
    st.bufferUpdateRgb = st.bufferUpdateAlpha = 0;
    if (n->farCullNone) {
        st.cull = 0;
    }
    const u32 channel = sDraw.rasChannel & 1;
    // The material colour from the vertex (bit 0), the ambient from the register (bit 6 clear).
    n->farColorCtrl = (sDraw.colorCtrl[channel] | 1u) & ~0x40u;
    n->farAmbColor = sDraw.ambColor[channel];
    n->farPrepared = 1;
}

// ##############################################################################################
// # Decorations not drawn while small                                                          #
// #                                                                                            #
// # A decoration of the Comet Observatory (setDecor) is not drawn while its sphere is under    #
// # kDecorPixels pixels of radius on screen, and is drawn again past kDecorShowPixels. Each    #
// # instance decides at its first packet of a DrawBuffer's draw, as the far models do.         #
// ##############################################################################################
namespace {
    // 22 and 26 since CIA 0.22.9 (12 and 15 hid about 16 of 340 packets a frame, CIA 0.22.2; the
    // owner asked for a higher threshold).
    const f32 kDecorPixels = 22.0f;
    const f32 kDecorShowPixels = 26.0f;
    FarInstance sDecorInstances[256];  // power of two
    u32 sDecorHidden;

    bool decorHidden(J3DShapePacket* pPacket, J3DModel* model, J3DModelData* data, const NativeModel& n) {
        FarInstance& e = sDecorInstances[(reinterpret_cast< u32 >(model) * 2654435761u >> 24) & 255];
        if (e.model == model && e.pass == sFarPass) {
            return e.far;
        }
        const bool wasHidden = e.model == model && e.far;
        e.model = model;
        e.pass = sFarPass;
        e.far = false;
        const f32 projection = rvlNativeProjectionScaleY();
        J3DMtxBuffer* buffer = pPacket->mpMtxBuffer;
        if (projection <= 0.0f || buffer == nullptr || pPacket->getBaseMtxPtr() == nullptr) {
            return false;
        }
        Mtx matrix;
        if ((data->getFlag() & 0x10) != 0) {
            MtxPtr table = buffer->getUserAnmMtx(0);
            if (table == nullptr || n.decorDrw >= data->getDrawMtxNum()) {
                return false;
            }
            PSMTXConcat(*pPacket->getBaseMtxPtr(), reinterpret_cast< Mtx* >(table)[data->getDrawMtxIndex(n.decorDrw)], matrix);
        } else {
            if (buffer->getDrawMtx(n.decorDrw) == nullptr) {
                return false;
            }
            PSMTXCopy(*buffer->getDrawMtx(n.decorDrw), matrix);
        }
        const f32* c = n.decorSphere;
        const f32 depth = -(matrix[2][0] * c[0] + matrix[2][1] * c[1] + matrix[2][2] * c[2] + matrix[2][3]);
        const f32 scale = std::sqrt(matrix[0][0] * matrix[0][0] + matrix[1][0] * matrix[1][0] + matrix[2][0] * matrix[2][0]);
        if (!(depth > 0.0f)) {
            return false;  // around or behind the camera: the draws' own culling decides
        }
        const f32 pixels = c[3] * scale * projection * 120.0f / depth;
        e.far = pixels < (wasHidden ? kDecorShowPixels : kDecorPixels);
        return e.far;
    }
}  // namespace

bool rvlNativeFarPacket(J3DShapePacket* pPacket, const ActorLightInfo* pActorLight) {
    J3DModel* model = pPacket != nullptr ? pPacket->mpModel : nullptr;
    J3DModelData* data = model != nullptr ? model->getModelData() : nullptr;
    NativeModel* n = data != nullptr ? findModel(data) : nullptr;
    // A small decoration of the Observatory: nothing drawn, as if its far model were.
    if (n != nullptr && n->decor && sDelta == nullptr && decorHidden(pPacket, model, data, *n)) {
        sDecorHidden++;
        return true;
    }
    if (n == nullptr || n->farVertexCount == 0 || n->farPrepared != 1) {
        return false;
    }
    if (n->scenery != nullptr && !inScenery(*n, pPacket->mpShape)) {
        return false;
    }
    FarInstance& e = farInstance(model);
    if (e.model == model && e.pass == sFarPass) {
        sFarPackets += e.far ? 1 : 0;
        return e.far;
    }
    const bool wasFar = e.model == model && e.far;
    e.model = model;
    e.pass = sFarPass;
    e.far = false;
    const f32 projection = rvlNativeProjectionScaleY();
    J3DMtxBuffer* buffer = pPacket->mpMtxBuffer;
    if (projection <= 0.0f || buffer == nullptr || pPacket->getBaseMtxPtr() == nullptr) {
        return false;
    }
    // A hidden part would show in the far model.
    for (u16 i = 0; i < data->getShapeNum(); i++) {
        J3DShapePacket* part = model->getShapePacket(i);
        if (n->scenery != nullptr && !inScenery(*n, data->getShapeNodePointer(i))) {
            continue;
        }
        if (part == nullptr || part->checkFlag(J3DShpFlag_Hidden) || (data->getShapeNodePointer(i)->mFlags & 1) != 0) {
            return false;
        }
    }
    // The view matrix of the far model's joint, as rvlNativePacket makes a packet's.
    static Mtx sFarMatrix;
    if ((data->getFlag() & 0x10) != 0) {
        MtxPtr table = buffer->getUserAnmMtx(0);
        if (table == nullptr) {
            return false;
        }
        PSMTXConcat(*pPacket->getBaseMtxPtr(), reinterpret_cast< Mtx* >(table)[data->getDrawMtxIndex(n->farDrw)], sFarMatrix);
    } else {
        if (buffer->getDrawMtx(n->farDrw) == nullptr) {
            return false;
        }
        PSMTXCopy(*buffer->getDrawMtx(n->farDrw), sFarMatrix);
    }
    bool isFar = false;
    if (n->scenery != nullptr) {
        const f32 share = sceneryShare(*n, data, sFarMatrix);
        isFar = share >= 1.0f;
        if (share > 0.0f && !isFar && sFadeCount < 4) {
            Fade& fade = sFades[sFadeCount++];
            fade.model = n;
            fade.share = share;
            for (u32 i = 0; i < 12; i++) {
                fade.matrix[i / 4][i % 4] = sFarMatrix[i / 4][i % 4] * kFadeCloser;
            }
            fade.light = pActorLight;
        }
    } else {
        const f32* c = n->farSphere[0];
        const f32 depth = -(sFarMatrix[2][0] * c[0] + sFarMatrix[2][1] * c[1] +
                            sFarMatrix[2][2] * c[2] + sFarMatrix[2][3]);
        const f32 scale = std::sqrt(sFarMatrix[0][0] * sFarMatrix[0][0] +
                                    sFarMatrix[1][0] * sFarMatrix[1][0] +
                                    sFarMatrix[2][0] * sFarMatrix[2][0]);
        if (!(depth > 0.0f)) {
            return false;
        }
        // Pixels of the top screen's 240 lines.
        const f32 pixels = c[3] * scale * projection * 120.0f / depth;
        isFar = pixels < (wasFar ? kNearPixels : kFarPixels);
    }
    if (isFar && n->scenery != nullptr && sceneryOffScreen(*n, sFarMatrix)) {
        e.far = true;
        return true;
    }
    if (!isFar || !uploadFar(*n)) {
        return false;
    }
    e.far = submitFar(*n, n->farState, sFarMatrix, pActorLight);
    if (e.far) {
        sFarDrawn++;
        sFarPackets++;
    }
    return e.far;
}

// ##############################################################################################
// # The periodic log                                                                           #
// #                                                                                            #
// # The native renderer's lines in the log: draws, fallbacks by reason, uploads, far models    #
// # and texture statistics.                                                                    #
// ##############################################################################################
void rvl3DSLogTextureStats();  // jut_texture.cpp

void rvlNativeLogFrame() {
    rvl3DSLogTextureStats();
    u64 ms = hostGetTickFrequency() / 1000;
    if (gGXProfileOn) {
        logModelDrawTimes(ms);
    }
    hostLog("native timing: packet setup %lu ms, Citro3D submit %lu ms/%lu calls (overlaps packet setup)\n",
            static_cast< u32 >(sNativeSetupTicks / ms), static_cast< u32 >(sNativeSubmitTicks / ms), sNativeSubmitCalls);
    sNativeSetupTicks = sNativeSubmitTicks = 0;
    sNativeSubmitCalls = 0;
    hostLog("native materials: %lu ms in %lu calls\n", static_cast< u32 >(sBeginTicks / ms), sBeginCalls);
    sBeginTicks = 0;
    sBeginCalls = 0;
    u32 parts[PART_COUNT];
    for (u32 i = 0; i < PART_COUNT; i++) {
        parts[i] = static_cast< u32 >(sPartTicks[i] / ms);
        sPartTicks[i] = 0;
    }
    hostLog("Native parts ms: materials find %lu, state %lu, values %lu, units %lu, apply %lu; packets values %lu, setup %lu, "
            "matrices %lu\n",
            parts[PART_FIND], parts[PART_STATE], parts[PART_VALUES], parts[PART_UNITS], parts[PART_APPLY], parts[PART_PACKET_VALUES],
            parts[PART_PACKET_SETUP], parts[PART_PACKET_MATRICES]);
    hostLog("native uploads: %lu persistent, %lu transient groups, %lu vertices, %lu ms; %lu for a second key, %lu replacing a "
            "current key, %lu draws on another key's vertices\n",
            sPersistentUploads, sTransientUploads, sUploadedVertices, static_cast< u32 >(sUploadTicks / ms), sSecondKeyUploads,
            sReplacedKeyUploads, sCompatibleUploads);
    hostLog("native upload bounds: %lu entries in use of %lu, %lu uploads found no room\n",
            sPersistentBoundCount, sPersistentBoundCapacity, sUnbounded);
    sUnbounded = 0;
    sPersistentUploads = sTransientUploads = sUploadedVertices = 0;
    sSecondKeyUploads = sReplacedKeyUploads = sCompatibleUploads = 0;
    sUploadTicks = 0;
    hostLog("native upload files: %lu read whole, %lu groups from memory, %lu KB kept\n", sUploadFileReads, sUploadFileHits,
            sUploadCacheBytes / 1024);
    sUploadFileReads = sUploadFileHits = 0;
    hostLog("native upload pacing: %lu ms reading whole files, %lu triangles asked of the GPU, %lu first uploads put off to a later frame\n",
            static_cast< u32 >(sUploadFileTicks / ms), sSubmittedTriangles, sDeferredUploads);
    sUploadFileTicks = 0;
    sDeferredUploads = 0;
    sSubmittedTriangles = 0;
    hostLog("native: %lu draws, skipped unsupported packets: no file %lu, user data %lu, model flags %lu, texture %lu, shape %lu, upload %lu, lights %lu, material %lu, submit %lu "
            "(models with a file: %lu, without: %lu)\n",
            gGXProfile.nativeDraws, gGXProfile.nativeFallbacks[FB_NO_FILE], gGXProfile.nativeFallbacks[FB_USER_DATA],
            gGXProfile.nativeFallbacks[FB_MODEL_FLAGS], gGXProfile.nativeFallbacks[FB_TEXTURE], gGXProfile.nativeFallbacks[FB_SHAPE],
            gGXProfile.nativeFallbacks[FB_UPLOAD], gGXProfile.nativeFallbacks[FB_LIGHTS], gGXProfile.nativeFallbacks[FB_MATERIAL],
            gGXProfile.nativeFallbacks[FB_SUBMIT],
            sLoaded, sMissing);
    hostLog("native shape fallbacks: bad index %lu, no matrix %lu, missing matrix table %lu\n",
            gGXProfile.nativeShapeFallbacks[SHAPE_BAD_INDEX], gGXProfile.nativeShapeFallbacks[SHAPE_NO_MATRIX],
            gGXProfile.nativeShapeFallbacks[SHAPE_MISSING_MATRIX_TABLE]);
    hostLog("native billboard packets: %lu\n", gGXProfile.nativeBillboards);
    u32 farModels = 0;
    for (u32 i = 0; i < sModelCount; i++) {
        farModels += isLive(sModels[i]) && sModels[i].farVertexCount != 0 ? 1 : 0;
    }
    hostLog("native far: %lu instances drawn far (%lu packets replaced), %lu uploads, %lu models with a far model\n", sFarDrawn,
            sFarPackets, sFarUploads, farModels);
    sFarDrawn = sFarPackets = sFarUploads = 0;
    hostLog("native decorations: %lu packets of small Observatory decorations not drawn\n", sDecorHidden);
    sDecorHidden = 0;
    hostLog("native early culling: %lu packets of materials wholly outside the view, not begun\n", sEarlyCulled);
    sEarlyCulled = 0;
    hostLog("native batches: %lu draws for %lu packets of equal parts\n",
            static_cast< unsigned long >(sBatchDraws),
            static_cast< unsigned long >(sBatchedPackets));
    sBatchDraws = sBatchedPackets = 0;
    hostLog("native snapshots: %lu found no room (of %lu places)\n", sSnapshotMisses, kSnapshots);
    sSnapshotMisses = 0;
    // Draws whose position matrix is mirrored (countMirroredMatrices).
    hostLog("native mirrored: %lu draws with a mirrored position matrix\n", static_cast< unsigned long >(sMirroredDraws));
    sMirroredDraws = 0;
    extern u32 gRvl3DSLodShown[4];  // LodCtrl.cpp
    hostLog("LOD models (instances x loops): high %lu, middle %lu, low %lu, hidden %lu\n", gRvl3DSLodShown[0], gRvl3DSLodShown[1],
            gRvl3DSLodShown[2], gRvl3DSLodShown[3]);
    memset(gRvl3DSLodShown, 0, sizeof(gRvl3DSLodShown));
    hostLog("native user data: proj %lu, env %lu, texgen source slots POS %lu, NRM %lu, other %lu\n",
            gGXProfile.nativeUserDataProj, gGXProfile.nativeUserDataEnv, gGXProfile.nativeUserDataTexGenSrc[0],
            gGXProfile.nativeUserDataTexGenSrc[1], gGXProfile.nativeUserDataTexGenSrc[2]);
}
