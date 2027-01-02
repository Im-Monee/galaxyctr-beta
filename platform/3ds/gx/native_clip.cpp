// ##############################################################################################
// # Clipping native draws before the GPU                                                       #
// #                                                                                            #
// # The PICA clips only against the near and far planes. A model whose triangles cross the     #
// # camera plane far off to the side (a sky or backdrop around the camera) leaves the clipper  #
// # with triangles thousands of screens wide, and rasterizing them stalls the GPU for good: on #
// # hardware the title screen's backdrop did (CIA 0.10.5). The Wii's GX clips every side of    #
// # the view volume, so those triangles are clipped here instead (host clip.c), and the result #
// # on screen is the same.                                                                     #
// #                                                                                            #
// # Every draw is first tested with the bounding spheres of its matrix slots (computed when    #
// # the group is uploaded): a draw wholly inside the near plane and the guard band goes to the #
// # GPU as before. The others are processed triangle by triangle: triangles inside are drawn   #
// # with their cached vertices, triangles outside one plane are dropped (the GPU would drop    #
// # them), and the rest are clipped into new vertices in the frame's transient vertices.       #
// #                                                                                            #
// # Each vertex is classified once (a triangle list reads a vertex about six times), with the  #
// # clip and position matrices folded together: the large ground models of a scene go this way #
// # every frame, and transforming every triangle's three vertices took most of the frame (CIA  #
// # 0.11.11, about 10 FPS). A new vertex interpolates the model-space attributes of its edge,  #
// # which the shader then transforms, lights and maps as it does any vertex. When a triangle's #
// # vertices use different position matrices, the vertices are first brought into the space of #
// # the first one's matrix (same view-space position; normals through the matrices' inverses); #
// # their texture generation inputs are interpolated as they are.                              #
// ##############################################################################################
#include "gx_state.h"
#include "host.h"
#include <JSystem/JUtility/JUTTexture.hpp>
#include <revolution/mtx.h>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace {

    // ##############################################################################################
    // # Clip vertices and matrix spaces                                                            #
    // #                                                                                            #
    // # A vertex being clipped carries its clip-space position (which clip.c reads) and the arena  #
    // # vertex. The helpers move a position and a normal between a matrix row's model space, view  #
    // # space and clip space, and flushOut draws the clipped triangles from the transient          #
    // # vertices.                                                                                  #
    // ##############################################################################################
    struct ClipVertex {
        f32 clip[4];  // first: clip.c reads the clip-space position here
        HostGfxModelVertex v;
    };

    u32 sClipDraws, sClipTriangles, sInvalidTriangles, sInvalidReports, sCulledDraws;
    u32 sRunCullDraws, sRunCullTriangles;  // rvlNativeRunCullSubmit: draws cut, triangles left out
    // Its large groups tested, the time testing their runs and copying the indices kept, and the
    // triangles sent (whole draws of large groups included): the festival's garden planet cost
    // about 0.69 ms a submit on an Old 3DS where a flower's cost 0.25 (CIA 0.25.31).
    u32 sRunCullTests, sRunCullSent;
    u64 sRunCullTestTicks, sRunCullCopyTicks;
    u32 sCoreCulled;  // packets core 0 left out for the same reason as sCulledDraws
    u32 sInvalidMatrixDraws, sMatrixReports;  // draws dropped whole for their matrices

    // Floats of a report as their bits (NaN and infinity stay visible; no %g in the log).
    void logFloatBits(const char* label, const f32* values, u32 count) {
        char line[16 * 9 + 1];
        u32 used = 0;
        for (u32 i = 0; i < count && i < 16; i++) {
            u32 bits;
            memcpy(&bits, &values[i], sizeof(bits));
            used += snprintf(line + used, sizeof(line) - used, " %08lx", static_cast< unsigned long >(bits));
        }
        line[used] = '\0';
        hostLog("%s:%s\n", label, line);
    }
    u64 sClipTicks;
    bool sReportedOverflow;

    // Clipped triangles waiting to be drawn (one triangle list per flush).
    const u32 kOutVertices = 510;
    HostGfxModelVertex sOut[kOutVertices];

    void lerpClipVertex(void* pOut, const void* pA, const void* pB, float t) {
        const ClipVertex& a = *static_cast< const ClipVertex* >(pA);
        const ClipVertex& b = *static_cast< const ClipVertex* >(pB);
        ClipVertex& o = *static_cast< ClipVertex* >(pOut);
        for (u32 i = 0; i < 4; i++) {
            o.clip[i] = a.clip[i] + (b.clip[i] - a.clip[i]) * t;
        }
        const f32* fa = &a.v.x;
        const f32* fb = &b.v.x;
        f32* fo = &o.v.x;
        for (u32 i = 0; i < 6; i++) {
            fo[i] = fa[i] + (fb[i] - fa[i]) * t;
        }
        for (u32 u = 0; u < 3; u++) {
            for (u32 i = 0; i < 3; i++) {
                o.v.tex[u][i] = a.v.tex[u][i] + (b.v.tex[u][i] - a.v.tex[u][i]) * t;
            }
        }
        for (u32 i = 0; i < 4; i++) {
            o.v.rgba[i] = static_cast< u8 >(a.v.rgba[i] + (b.v.rgba[i] - a.v.rgba[i]) * t + 0.5f);
        }
        o.v.matrix = a.v.matrix;
        memcpy(o.v.texRow, a.v.texRow, sizeof(o.v.texRow));
    }

    inline u32 floatBits(f32 value) {
        u32 bits;
        memcpy(&bits, &value, sizeof(bits));
        return bits;
    }

    // Neither NaN nor infinite, on the bits: a float compare makes the ARM11 wait for the VFP's
    // flags, and a draw tests about 40 values.
    inline bool isFiniteBits(u32 bits) {
        return (bits << 1) < 0xFF000000u;
    }

    inline bool allFinite(const f32* values, u32 count) {
        const f32* const end = values + count;
        for (; values != end; values++) {
            if (!isFiniteBits(floatBits(*values))) {
                return false;
            }
        }
        return true;
    }

    // Position matrix row r of the transform (3 palette rows) applied to model position p.
    inline void toView(const HostGfxTransform& t, u32 row, const f32* p, f32* out) {
        for (u32 i = 0; i < 3; i++) {
            const f32* m = t.palette[row + i];
            out[i] = m[0] * p[0] + m[1] * p[1] + m[2] * p[2] + m[3];
        }
    }

    inline void toClip(const HostGfxTransform& t, const f32* view, f32* out) {
        for (u32 i = 0; i < 4; i++) {
            const f32* c = t.clip[i];
            out[i] = c[0] * view[0] + c[1] * view[1] + c[2] * view[2] + c[3];
        }
    }

    void vertexToClip(const HostGfxTransform& t, const HostGfxModelVertex& v, f32* clip) {
        f32 view[3];
        toView(t, v.matrix < 28 ? v.matrix : 0, &v.x, view);
        toClip(t, view, clip);
    }

    void setClip(const HostGfxTransform& t, ClipVertex& cv) {
        vertexToClip(t, cv.v, cv.clip);
    }

    // The normal transform the shader applies with a position matrix (rows m): its cofactor rows
    // (inverse transpose up to a scale) with nrmcofactor, else the matrix itself.
    void normalToView(const HostGfxTransform& t, const Mtx m, const f32* n, f32* out) {
        if (t.nrmcofactor) {
            f32 c[3][3];
            for (u32 i = 0; i < 3; i++) {
                const f32* r1 = m[(i + 1) % 3];
                const f32* r2 = m[(i + 2) % 3];
                c[i][0] = r1[1] * r2[2] - r1[2] * r2[1];
                c[i][1] = r1[2] * r2[0] - r1[0] * r2[2];
                c[i][2] = r1[0] * r2[1] - r1[1] * r2[0];
            }
            // Times the determinant, as the shader does: a mirrored matrix (negative determinant)
            // reversed the normals (gx.v.pica, nrmcofactor).
            const f32 det = m[0][0] * c[0][0] + m[0][1] * c[0][1] + m[0][2] * c[0][2];
            for (u32 i = 0; i < 3; i++) {
                out[i] = det * (c[i][0] * n[0] + c[i][1] * n[1] + c[i][2] * n[2]);
            }
        } else {
            for (u32 i = 0; i < 3; i++) {
                out[i] = m[i][0] * n[0] + m[i][1] * n[1] + m[i][2] * n[2];
            }
        }
    }

    // Brings vertex v (its own matrix row) into the space of matrix row `row`, keeping its view-space
    // position and normal.
    void moveToRow(const HostGfxTransform& t, u32 row, const Mtx inverse, HostGfxModelVertex& v) {
        const Mtx& own = *reinterpret_cast< const Mtx* >(t.palette[v.matrix < 28 ? v.matrix : 0]);
        const Mtx& target = *reinterpret_cast< const Mtx* >(t.palette[row]);
        f32 view[3];
        toView(t, v.matrix < 28 ? v.matrix : 0, &v.x, view);
        for (u32 u = 0; u < 3; u++) {
            if (t.view[u]) {  // the coordinate's input is a normal too (gx.v.pica, view0)
                f32 n[3];
                for (u32 i = 0; i < 3; i++) {
                    n[i] = own[i][0] * v.tex[u][0] + own[i][1] * v.tex[u][1] + own[i][2] * v.tex[u][2];
                }
                for (u32 i = 0; i < 3; i++) {
                    v.tex[u][i] = inverse[i][0] * n[0] + inverse[i][1] * n[1] + inverse[i][2] * n[2];
                }
            }
        }
        f32 p[3];
        for (u32 i = 0; i < 3; i++) {
            p[i] = inverse[i][0] * view[0] + inverse[i][1] * view[1] + inverse[i][2] * view[2] + inverse[i][3];
        }
        if (t.nrmpalette) {
            f32 nView[3], n[3];
            normalToView(t, own, &v.nx, nView);
            if (t.nrmcofactor) {
                // Undo the cofactor transform: its inverse is the transpose up to a scale.
                for (u32 i = 0; i < 3; i++) {
                    n[i] = target[0][i] * nView[0] + target[1][i] * nView[1] + target[2][i] * nView[2];
                }
            } else {
                for (u32 i = 0; i < 3; i++) {
                    n[i] = inverse[i][0] * nView[0] + inverse[i][1] * nView[1] + inverse[i][2] * nView[2];
                }
            }
            v.nx = n[0];
            v.ny = n[1];
            v.nz = n[2];
        }
        v.x = p[0];
        v.y = p[1];
        v.z = p[2];
        v.matrix = static_cast< u8 >(row);
    }

    bool flushOut(u32& used, const HostGfxState* pState, const HostGfxTransform& t, u32 version) {
        if (used == 0) {
            return true;
        }
        HostGfxModelVertex* out;
        unsigned long first = hostGfxArenaAlloc(used, HOST_GFX_ARENA_MODEL_FRAME, &out);
        if (first == HOST_GFX_NO_ARENA) {
            if (!sReportedOverflow) {
                hostLog("native clip: no transient vertices left, clipped triangles dropped\n");
                sReportedOverflow = true;
            }
            used = 0;
            return true;
        }
        memcpy(out, sOut, used * sizeof(HostGfxModelVertex));
        hostGfxDrawArena(first, nullptr, used, HOST_GFX_TRIANGLES, pState, &t, version);
        used = 0;
        return true;
    }

}  // namespace

namespace {

    // ##############################################################################################
    // # Is a draw inside, outside, or across?                                                      #
    // #                                                                                            #
    // # viewTest tests each slot's bounding sphere against the planes in view space: every         #
    // # sphere outside the same screen edge culls the draw. Core 0 asks before it prepares a       #
    // # packet (rvlNativeViewTest), the render worker for the draws core 0 could not place         #
    // # (rvlNativeClipNeeded). A draw with NaN or infinite matrices is dropped whole.              #
    // # Until CIA 0.25.71 draws of a few pixels were dropped too while the game ran behind the     #
    // # clock. They came and went with its speed, and it saved nothing in 23 places (PC test).     #
    // ##############################################################################################
    // The clip planes of clip.c as planes of view space (clip-space plane p becomes p * clip),
    // normalized: [0] with the guard band, [1] with the screen's edges instead (a draw whose every
    // sphere is wholly outside one of them is not seen at all). They depend on the clip matrix
    // alone, which most draws of a frame share.
    // The planes of the last view-to-clip matrix, one cache per core: core 0 tests packets
    // (rvlNativeViewTest, native.cpp) while the render worker tests draws (native_submit.cpp
    // runJob).
    struct PlaneCache {
        f32 planes[2][HOST_CLIP_PLANES][4];
        f32 clip[4][4];
        u32 serial;   // core 0's: the number of that matrix
        bool valid;
        bool finite;  // no NaN or infinite value in the planes
    };
    PlaneCache sCorePlanes, sWorkerPlanes;

    const f32 (*viewPlanesIn(PlaneCache& cache, const f32 (*clip)[4]))[HOST_CLIP_PLANES][4] {
        static const f32 kPlanes[2][HOST_CLIP_PLANES][4] = {
            {{0, 0, 1, 1}, {-1, 0, 0, HOST_CLIP_GUARD}, {1, 0, 0, HOST_CLIP_GUARD}, {0, -1, 0, HOST_CLIP_GUARD}, {0, 1, 0, HOST_CLIP_GUARD}},
            {{0, 0, 1, 1}, {-1, 0, 0, 1}, {1, 0, 0, 1}, {0, -1, 0, 1}, {0, 1, 0, 1}},
        };
        f32(*planes)[HOST_CLIP_PLANES][4] = cache.planes;
        f32(*planesClip)[4] = cache.clip;
        if (cache.valid && memcmp(planesClip, clip, sizeof(cache.clip)) == 0) {
            return planes;
        }
        for (u32 k = 0; k < 2; k++) {
            for (u32 p = 0; p < HOST_CLIP_PLANES; p++) {
                f32* q = planes[k][p];
                const f32* c = kPlanes[k][p];
                for (u32 j = 0; j < 4; j++) {
                    q[j] = c[0] * clip[0][j] + c[1] * clip[1][j] + c[2] * clip[2][j] +
                           c[3] * clip[3][j];
                }
                f32 length = std::sqrt(q[0] * q[0] + q[1] * q[1] + q[2] * q[2]);
                if (length > 0.0f) {
                    for (u32 j = 0; j < 4; j++) {
                        q[j] /= length;
                    }
                }
            }
        }
        memcpy(planesClip, clip, sizeof(cache.clip));
        cache.finite = allFinite(planes[0][0], 2 * HOST_CLIP_PLANES * 4);
        cache.valid = true;
        return planes;
    }

    // The render worker's (every caller but rvlNativeViewTest).
    const f32 (*viewPlanes(const HostGfxTransform& t))[HOST_CLIP_PLANES][4] {
        return viewPlanesIn(sWorkerPlanes, t.clip);
    }

    // Is a box (half sizes in 255ths of radius) outside a plane that its centre is outside by
    // -distance? The matrix m turns and scales its 3 sides exactly. A sphere's radius grows by
    // the matrix's norm, 1.73 for one that only turns: 13 to 43 draws a picture of the Comet
    // Observatory's rings and terraces were wholly off screen in such a sphere (Dec 2026).
    bool boxOutside(const f32* q, f32 distance, const f32 (*m)[4], f32 radius, const u8* half) {
        f32 reach = 0.0f;
        for (u32 k = 0; k < 3; k++) {
            reach += half[k] * std::fabs(q[0] * m[0][k] + q[1] * m[1][k] + q[2] * m[2][k]);
        }
        return distance + reach * radius * (1.0f / 255.0f) < 0.0f;
    }

    // Where a model-space sphere (centre, radius) of position matrix row `row` lies against the
    // guard-band planes: inside all, wholly outside one, or crossing; *pOutside (optional) the
    // screen planes it is wholly outside, one bit each, or its box with halves. Invalid with NaN
    // or infinite values.
    enum { SPHERE_INSIDE, SPHERE_OUTSIDE, SPHERE_CROSSING, SPHERE_INVALID };
    int classifySphere(const HostGfxTransform& t, const f32 (*planes)[HOST_CLIP_PLANES][4], u32 row, const f32* s, u32* pOutside,
                       f32* pPixels = nullptr, const u8* halves = nullptr) {
        f32 centre[3];
        toView(t, row, s, centre);
        // The matrix may scale: its Frobenius norm bounds the radius it can grow to.
        f32 scale = 0.0f;
        for (u32 i = 0; i < 3; i++) {
            const f32* m = t.palette[row + i];
            scale += m[0] * m[0] + m[1] * m[1] + m[2] * m[2];
        }
        const f32 radius = s[3] * std::sqrt(scale);
        if (pPixels != nullptr) {
            // The radius in pixels of the 240-pixel screen height, for a perspective projection
            // (clip row 0 is the Wii's y row, row 3 gives w); a huge size when the centre is not
            // in front of the camera.
            const f32 w = t.clip[3][0] * centre[0] + t.clip[3][1] * centre[1] + t.clip[3][2] * centre[2] + t.clip[3][3];
            *pPixels = w > radius ? radius * std::fabs(t.clip[0][1]) * 120.0f / w : 1.0e30f;
        }
        // The signs of distance + radius (wholly outside) and distance - radius (not wholly
        // inside) as bits, without a float compare a plane (isFiniteBits). largest: the
        // largest size of the values, NaN and infinity above all others.
        u32 outside = 0, notInside = 0;
        u32 largest = floatBits(radius) << 1;
        for (u32 p = 0; p < HOST_CLIP_PLANES; p++) {
            const f32* q = planes[0][p];
            const f32 distance = q[0] * centre[0] + q[1] * centre[1] + q[2] * centre[2] + q[3];
            const u32 size = floatBits(distance) << 1;
            largest = size > largest ? size : largest;
            outside |= floatBits(distance + radius);
            notInside |= floatBits(distance - radius);
        }
        if (largest >= 0xFF000000u) {
            return SPHERE_INVALID;
        }
        if (pOutside != nullptr) {
            u32 mask = 0;
            for (u32 p = 0; p < HOST_CLIP_PLANES; p++) {
                const f32* q = planes[1][p];
                const f32 distance =
                    q[0] * centre[0] + q[1] * centre[1] + q[2] * centre[2] + q[3];
                const bool isPast = floatBits(distance + radius) >> 31 != 0 ||
                                    (halves != nullptr && distance < 0.0f &&
                                     boxOutside(q, distance, t.palette + row, s[3], halves));
                mask |= static_cast< u32 >(isPast) << p;
            }
            *pOutside = mask;
        }
        if (outside >> 31) {
            return SPHERE_OUTSIDE;
        }
        return notInside >> 31 ? SPHERE_CROSSING : SPHERE_INSIDE;
    }

    // Where a draw lies (RVL_VIEW_*, gx_state.h): clip is its view-to-clip matrix, rows the 3
    // rows of each slot's position matrix, spheres the bounding sphere of each slot in slotMask,
    // halves the boxes in them, or null.
    int viewTest(const PlaneCache& cache, const f32 (*rows)[4],
                 const f32 (*spheres)[4], const u8 (*halves)[4], u32 slotMask) {
        const f32(*planes)[4] = cache.planes[1];
        if (!cache.finite) {
            return RVL_VIEW_UNKNOWN;
        }
        // The screen planes every sphere so far is wholly outside. Only a plane all of them are
        // outside hides the draw: a triangle may join vertices of two slots, and a pole
        // stretched between its top and bottom joints has its shaft on screen while both ends
        // are off it, one above and one below (it vanished seen from near its middle,
        // AppleBerries, 10 Nov).
        u32 outsideAll = (1u << HOST_CLIP_PLANES) - 1;
        for (u32 slots = slotMask & 0x3FF; slots != 0; slots &= slots - 1) {
            const u32 slot = __builtin_ctz(slots);
            const f32(*m)[4] = rows + slot * 3;
            const f32* s = spheres[slot];
            f32 centre[3], scale = 0.0f;
            for (u32 i = 0; i < 3; i++) {
                const f32 x = m[i][0], y = m[i][1], z = m[i][2];
                centre[i] = x * s[0] + y * s[1] + z * s[2] + m[i][3];
                scale += x * x + y * y + z * z;
            }
            // NaN or infinity in any of them is still there in the sum, whatever the others are.
            if (!isFiniteBits(floatBits(centre[0] + centre[1] + centre[2] + scale + s[3]))) {
                return RVL_VIEW_UNKNOWN;
            }
            if (outsideAll == 0) {
                continue;  // in view whatever the slots left say, if they are finite
            }
            // The matrix may scale: its Frobenius norm bounds the radius it can grow to.
            const f32 radius = s[3] * std::sqrt(scale);
            // The sign of distance + radius (wholly outside) as a bit, without a float compare a
            // plane. Only the planes that every sphere so far is outside can still hide the draw.
            u32 outside = 0;
            for (u32 left = outsideAll; left != 0; left &= left - 1) {
                const u32 p = __builtin_ctz(left);
                const f32* q = planes[p];
                const f32 distance =
                    q[0] * centre[0] + q[1] * centre[1] + q[2] * centre[2] + q[3];
                const bool isPast = floatBits(distance + radius) >> 31 != 0 ||
                                    (halves != nullptr && distance < 0.0f &&
                                     boxOutside(q, distance, m, s[3], halves[slot]));
                outside |= static_cast< u32 >(isPast) << p;
            }
            outsideAll &= outside;
        }
        return outsideAll != 0 ? RVL_VIEW_OUTSIDE : RVL_VIEW_IN;
    }

    const u32 kSubQCache = 16384;  // vertices whose q a subdivision's whole pass computes once
    // The render worker's tables, 1 job at a time. codes: the outcode of each vertex of the
    // arena window for the draw being clipped, computed on first use, in the low byte (bit 7:
    // invalid) under the draw's stamp, never 0. q: a whole pass's, over the same memory, which
    // clears sStampNow. Clipping has become rare (rvlNativeClipNeeded).
    union {
        u16 codes[65536];
        f32 q[2][kSubQCache];
    } sWork;
    u8 sStampNow;

}  // namespace

// ##############################################################################################
// # Cells of large groups                                                                      #
// #                                                                                            #
// # A large persistent group (512 triangles or more) has runs of 128 triangles with their own   #
// # spheres (native.cpp computeChunks). Drawn by the GPU, the runs wholly outside one screen   #
// # edge are left out. A dome of the Comet Observatory seen in part sends only the part on     #
// # screen (owner's idea of cells, 23 Nov). The runs kept are drawn from the group's own       #
// # indices, a draw for those in a row, so nothing is copied. An Old 3DS copies them into one  #
// # draw instead: there a draw costs much more than the copy (0.34 ms, CIA 0.25.55).           #
// ##############################################################################################
bool rvlNativeRunCullSubmit(const RvlNativeDraw& d, const HostGfxState* pState, const HostGfxTransform& t, u32 version,
                            bool* pSubmitted) {
    if (d.chunks == nullptr || d.chunkCount < 2 || d.chunkCount > 1024) {
        return false;
    }
    static bool sOut[1024];
    const u64 testStart = hostGetTick();
    sRunCullTests++;
    const f32(*planes)[HOST_CLIP_PLANES][4] = viewPlanes(t);
    const u32 runIndices = RVL_NATIVE_CHUNK_TRIANGLES * 3;
    u32 kept = 0, dropped = 0;
    for (u32 c = 0; c < d.chunkCount; c++) {
        const RvlNativeChunk& chunk = d.chunks[c];
        const u32 k0 = c * runIndices;
        const u32 k1 = k0 + runIndices < d.indexCount ? k0 + runIndices : d.indexCount;
        u32 outside = 0;
        sOut[c] = chunk.row < 28 &&
                  classifySphere(t, planes, chunk.row, chunk.sphere, &outside, nullptr,
                                 chunk.halves) != SPHERE_INVALID && outside != 0;
        (sOut[c] ? dropped : kept) += k1 > k0 ? k1 - k0 : 0;
    }
    const u64 testEnd = hostGetTick();
    sRunCullTestTicks += testEnd - testStart;
    if (dropped == 0) {
        sRunCullSent += d.indexCount / 3;
        return false;
    }
    const u32 covered = d.chunkCount * runIndices;
    kept += d.indexCount > covered ? d.indexCount - covered : 0;
    sRunCullDraws++;
    sRunCullTriangles += dropped / 3;
    if (kept == 0) {
        *pSubmitted = true;
        return true;
    }
    if (OLD3DS_LIGHT_MODE()) {
        u16* indices = hostGfxIndexAllocTransient(kept);
        if (indices == nullptr) {
            return false;
        }
        u32 at = 0;
        for (u32 c = 0; c <= d.chunkCount; c++) {  // the last one: the indices past the runs
            const u32 k0 = c * runIndices;
            const u32 k1 = c < d.chunkCount && k0 + runIndices < d.indexCount ? k0 + runIndices : d.indexCount;
            if ((c == d.chunkCount || !sOut[c]) && k1 > k0) {
                memcpy(indices + at, d.indices + k0, (k1 - k0) * sizeof(u16));
                at += k1 - k0;
            }
        }
        sRunCullCopyTicks += hostGetTick() - testEnd;
        sRunCullSent += at / 3;
        *pSubmitted = hostGfxDrawNativeIndexed(d.first, indices, at, pState, &t, version) != 0;
        return true;
    }
    // One run left out between two others is drawn with them: cheaper than another draw.
    bool submitted = true;
    for (u32 c = 0; c < d.chunkCount;) {
        if (sOut[c]) {
            c++;
            continue;
        }
        const u32 from = c;
        u32 to = c + 1;
        while (to < d.chunkCount && (!sOut[to] || (to + 1 < d.chunkCount && !sOut[to + 1]))) {
            to++;
        }
        const u32 k0 = from * runIndices;
        const u32 k1 = to == d.chunkCount || to * runIndices > d.indexCount ? d.indexCount : to * runIndices;
        if (k1 > k0) {
            submitted = hostGfxDrawNativeIndexed(d.first, d.indices + k0, k1 - k0, pState, &t, version) != 0 && submitted;
            sRunCullSent += (k1 - k0) / 3;
        }
        c = to;
    }
    if (d.indexCount > covered && sOut[d.chunkCount - 1]) {
        submitted = hostGfxDrawNativeIndexed(d.first, d.indices + covered, d.indexCount - covered, pState, &t, version) != 0 && submitted;
    }
    sRunCullCopyTicks += hostGetTick() - testEnd;
    *pSubmitted = submitted;
    return true;
}

void rvlNativeBoxHalves(const f32* half, f32 radius, u8* pOut) {
    for (u32 k = 0; k < 3; k++) {
        const u32 part = radius > 0.0f ? static_cast< u32 >(half[k] / radius * 255.0f) + 1 : 0;
        pOut[k] = part < 255 ? part : 255;
    }
}

int rvlNativeViewTest(const f32 (*clip)[4], u32 serial, const f32 (*rows)[4],
                      const f32 (*spheres)[4], const u8 (*halves)[4], u32 slotMask) {
    if (slotMask == 0 || hostDebugCpuClip()) {
        return RVL_VIEW_UNKNOWN;
    }
    if (sCorePlanes.serial != serial) {
        viewPlanesIn(sCorePlanes, clip);
        sCorePlanes.serial = serial;
    }
    return viewTest(sCorePlanes, rows, spheres, halves, slotMask);
}

void rvlNativeCountLeftOut() {
    sCoreCulled++;
}

int rvlNativeClipNeeded(const RvlNativeDraw& d, const HostGfxTransform& t) {
    // A draw whose every position matrix holds NaN or infinite values has no shape to draw: it
    // went to the clipper, which tested and dropped its triangles one by one (up to 7000 a frame
    // in Good Egg's play, about 10 ms: CIA 0.12.6).
    const u32 matrixCount = d.matrixCount < 10 ? d.matrixCount : 10;
    const u32 slots = d.slotMask != 0 ? d.slotMask : (1u << matrixCount) - 1;
    bool finiteSlot = false;
    for (u32 slot = 0; slot < 10 && !finiteSlot; slot++) {
        if (!(slots & (1u << slot))) {
            continue;
        }
        finiteSlot = allFinite(t.palette[slot * 3], 12);
    }
    // So does a draw under a NaN or infinite view-to-clip matrix (every vertex of it is invalid).
    const bool finiteClip = allFinite(t.clip[0], 16);
    if (!finiteClip || (slots != 0 && !finiteSlot)) {
        if (sMatrixReports < 3) {
            sMatrixReports++;
            hostLog("native clip: draw with NaN or infinite %s matrices (first %lu, %lu indices, %lu matrices), dropped\n",
                    finiteClip ? "position" : "view-to-clip", static_cast< unsigned long >(d.first),
                    static_cast< unsigned long >(d.indexCount), static_cast< unsigned long >(d.matrixCount));
            logFloatBits("native clip:   view-to-clip rows", t.clip[0], 16);
            logFloatBits("native clip:   palette slot 0 rows", t.palette[0], 12);
        }
        sInvalidTriangles += d.indexCount / 3;
        sInvalidMatrixDraws++;
        return NATIVE_CLIP_CULL;
    }
    if (d.spheres == nullptr || d.slotMask == 0) {
        return NATIVE_CLIP_CPU;
    }
    viewPlanes(t);
    switch (viewTest(sWorkerPlanes, t.palette, d.spheres, nullptr, d.slotMask)) {
    case RVL_VIEW_OUTSIDE:
        sCulledDraws++;
        return NATIVE_CLIP_CULL;
    case RVL_VIEW_UNKNOWN:
        return NATIVE_CLIP_CPU;  // NaN or infinite bounds: only the triangle test can tell
    }
    // The PICA clips against the near plane itself. The CPU clipped crossing draws because huge
    // near-clipped triangles were thought to stall it (Oct 2026). That stall was the shader's
    // unwritten outputs (CIA 0.10.14), and the clipper never clipped a triangle until CIA
    // 0.12.9, when it cost up to 18 ms a frame on Good Egg's planet. Draws go to the GPU as they
    // are. Debug option cpuclip=1 has the CPU look for triangles to clip again.
    return hostDebugCpuClip() ? NATIVE_CLIP_CPU : NATIVE_CLIP_NONE;
}

// ##############################################################################################
// # Subdividing triangles of projected textures                                                #
// #                                                                                            #
// # Draws with a 3x4 (s/q, t/q) texture coordinate on unit 1 or 2. GX divides it per pixel;    #
// # the shader divides at the vertex (unit 0 alone has the PICA's projection mode, gfx.c), so  #
// # across a triangle whose q changes a lot the coordinates bend, in steps along the edges:    #
// # the title's sea (CometNearOrbitSky's EarthFar_v, clouds on unit 2, q = 7000 - y).          #
// #                                                                                            #
// # Such triangles are cut into an n x n grid of smaller ones, n growing with the ratio of the #
// # vertices' q: the error of the division at the vertex falls as 1 / n^2, and colours and     #
// # other coordinates stay exact (they are linear in model space, where the new vertices are   #
// # interpolated). Triangles whose q hardly changes go as they are. (Scaling the position by 1 #
// # / q instead, CIA 0.20.2-0.20.4, weighted the vertex colours by q: the sea lost its dark    #
// # lower half.) A budget per frame, a minimum size on screen and the memory of draws that     #
// # needed no cut keep the cost down.                                                          #
// #                                                                                            #
// # A grid depends on its triangle and on n alone, not on the camera, so its vertices stay for #
// # the next frames (KeptGrid). Making the same 4000 again for every picture took up to 1/4 of #
// # all of an Old 3DS's time (tests/world: Bowser's Dark Matter Plant, Melty Molten).          #
// ##############################################################################################
namespace {
    const u32 kSubMaxN = 8;
    // Grid vertices a frame may make (it has 24576 transient ones, gfx.c). Without this limit and the
    // screen sizes below, the Comet Observatory's draws made about 200000 triangles a frame
    // (CIA 0.20.5, 3 FPS).
    const u32 kSubBudget = 4000;
    const f32 kSubMinDrawPixels = 40.0f;  // a draw's largest sphere radius worth testing
    const f32 kSubPiecePixels = 32.0f;    // grid triangles no smaller than this on screen
    unsigned long sSubFrame;
    u32 sSubFrameMade;

    // Draws whose last pass cut nothing skip the pass for kSubRecheckFrames: in the Comet
    // Observatory's busy places the pass over large draws with nothing to cut took up to 7 ms a
    // drawn frame (CIA 0.20.7, 'Native clip' 250 ms per 100 loops for the same new vertices).
    const unsigned long kSubRecheckFrames = 30;
    struct SubHistory {
        const u16* indices;
        u32 first;
        unsigned long checked;
        unsigned long scanned;  // the frame of the last pass over every triangle
        bool cut;
        // The lists that pass made (see "The lists of a whole pass"), none with a windowEpoch of 0.
        u32 windowEpoch, gridEpoch, generation;
        u32 at, room;                // in sLists
        u32 plainCount, gridIndices;
        u32 made;                    // grid vertices, for the frame's budget
        f32 forward[3];              // the view's depth axis in the model's space
    };
    SubHistory sSubHistory[128];
    // Between whole passes, every kSubScanFrames drawn frames, only the runs of kSubRunTriangles
    // triangles that had one to cut at the last whole pass are looked at; the others go whole.
    // One large draw cut every frame took about 2.8 ms a drawn frame in the paused Comet
    // Observatory (CIA 0.20.12) for about 200 triangles cut. A triangle that comes to need cutting
    // in between is cut at most kSubScanFrames - 1 frames late.
    const unsigned long kSubScanFrames = 4;
    const u32 kSubRunTriangles = 32;
    const u32 kSubRunMaskBytes = 128;  // runs remembered per draw (32768 triangles)
    u8 sSubRunMask[128][kSubRunMaskBytes];

    SubHistory& subHistory(const RvlNativeDraw& d) {
        const u32 key = (reinterpret_cast< uintptr_t >(d.indices) >> 2) ^ d.first;
        return sSubHistory[(key ^ (key >> 7)) & 127];
    }

    // ##########################################################################################
    // # The lists of a whole pass                                                              #
    // #                                                                                        #
    // # The frames between 2 whole passes draw the indices the last one made. Looking again at #
    // # the 150 triangles of one Comet Observatory draw took an Old 3DS's render worker 5 ms a #
    // # picture (CIA 0.25.61), to come to nearly the same grids. Only lists whose grids all    #
    // # stay in the arena are kept. A view that has turned by about 10 degrees since needs a   #
    // # new pass, and so does the same group drawn a second time in a frame (it may be         #
    // # elsewhere). A triangle off screen at the pass is kept uncut, as one whose run had      #
    // # nothing to cut.                                                                        #
    // ##########################################################################################
    const u32 kListIndices = 24576;
    u16 sLists[kListIndices];
    u32 sListsUsed, sListsGeneration;

    void forwardOf(const RvlNativeDraw& d, const HostGfxTransform& t, f32* out) {
        const u32 slot = d.slotMask != 0 ? __builtin_ctz(d.slotMask) : 0;
        memcpy(out, t.palette[slot * 3 + 2], 3 * sizeof(f32));
    }

    bool hasTurned(const f32* a, const f32* b) {
        const f32 dot = a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
        const f32 sizes = (a[0] * a[0] + a[1] * a[1] + a[2] * a[2]) *
                          (b[0] * b[0] + b[1] * b[1] + b[2] * b[2]);
        return !(dot > 0.0f && dot * dot >= 0.97f * sizes);
    }

    // False when they do not fit.
    bool keepLists(SubHistory& h, const u16* plain, u32 plainCount, const u16* grids,
                   u32 gridIndices) {
        const u32 count = plainCount + gridIndices;
        if (count > kListIndices) {
            return false;
        }
        if (h.generation != sListsGeneration || h.room < count) {
            if (sListsUsed + count > kListIndices) {
                sListsGeneration++;  // every other draw's lists go
                sListsUsed = 0;
            }
            h.generation = sListsGeneration;
            h.at = sListsUsed;
            h.room = count;
            sListsUsed += count;
        }
        memcpy(sLists + h.at, plain, plainCount * sizeof(u16));
        memcpy(sLists + h.at + plainCount, grids, gridIndices * sizeof(u16));
        h.plainCount = plainCount;
        h.gridIndices = gridIndices;
        return true;
    }

    // A copy of kept indices for this frame's draw, or nullptr with no room for it.
    const u16* listCopy(u32 at, u32 count) {
        u16* const out = hostGfxIndexAllocTransient(count);
        if (out != nullptr) {
            memcpy(out, sLists + at, count * sizeof(u16));
        }
        return out;
    }
    u32 sSubDraws, sSubTriangles, sSubMade;
    // For the log: the pass's parts (setup, triangles, the draws), its triangles looked at one by one
    // and copied by runs, and its whole passes.
    u64 sSubSetupTicks, sSubLoopTicks, sSubSubmitTicks;
    u32 sSubLooked, sSubCopied, sSubWholePasses, sSubReused;

    // The vertices of an arena window (gfx.c), whole or compact: front() reads the fields before
    // tex[1] in place (position, normal, colour, rows, unit 0), whole() copies a vertex out with
    // units 1 and 2 as the GPU reads a compact one's (0, 0, 1).
    struct ArenaVertices {
        explicit ArenaVertices(u32 windowStart) { base = hostGfxArenaBytes(windowStart, &stride); }
        const HostGfxModelVertex& front(u32 i) const { return *reinterpret_cast< const HostGfxModelVertex* >(base + i * stride); }
        HostGfxModelVertex whole(u32 i) const {
            HostGfxModelVertex v;
            memcpy(&v, base + i * stride, stride);
            for (u32 u = stride == sizeof(HostGfxModelVertex) ? 3u : 1u; u < 3; u++) {
                v.tex[u][0] = v.tex[u][1] = 0.0f;
                v.tex[u][2] = 1.0f;
            }
            return v;
        }
        // Unit u's input of a vertex, in place.
        const f32* input(u32 i, u32 u) const {
            static const f32 kCompact[3] = {0.0f, 0.0f, 1.0f};
            return u == 0 || stride == sizeof(HostGfxModelVertex) ? front(i).tex[u] : kCompact;
        }
        const u8* base;
        unsigned long stride;
    };

    // The vertex's q for unit u, as the shader computes it.
    f32 vertexQ(const HostGfxTransform& t, u32 u, const f32* in) {
        const f32* m = t.texmtx[u * 3 + 2];
        return m[0] * in[0] + m[1] * in[1] + m[2] * in[2] + m[3];
    }

    // ##########################################################################################
    // # The grids                                                                              #
    // #                                                                                        #
    // # Points i along a->b and j along a->c, row by row: row i starts at point                #
    // # i * (2n + 3 - i) / 2 and has n + 1 - i of them. A grid whose vertices share a position #
    // # matrix is found again by its corners (kept until models leave the arena, which starts  #
    // # a new epoch) and n. The others depend on where the matrices are now.                   #
    // ##########################################################################################
    struct KeptGrid {
        u16 corners[3];
        u8 window;  // the low byte of hostGfxArenaEpochOf, another for each window
        u8 n;
        u16 at;  // its first vertex in the frame's window
        u32 epoch;
    };
    const u32 kKeptGrids = 2048;  // a frame cuts about 500 triangles
    KeptGrid sKeptGrids[kKeptGrids];
    unsigned long sGridWindow;  // the arena index of the frame's window, where they all are

    bool isSameGrid(const KeptGrid& a, const KeptGrid& b) {
        return a.epoch == b.epoch && memcmp(&a, &b, offsetof(KeptGrid, at)) == 0;
    }

    // The place of a grid: its own, or the one to write it in.
    KeptGrid& keptGrid(const KeptGrid& wanted) {
        const u32 mixed = (wanted.corners[0] * 0x9E3779B1u) ^ (wanted.corners[1] * 0x85EBCA77u) ^
                          (wanted.corners[2] * 0xC2B2AE3Du) ^ (wanted.window << 8 | wanted.n);
        KeptGrid* free = nullptr;
        for (u32 k = 0; k < 4; k++) {
            KeptGrid& g = sKeptGrids[((mixed >> 16) + k) % kKeptGrids];
            if (isSameGrid(g, wanted)) {
                return g;
            }
            free = free == nullptr && g.epoch != wanted.epoch ? &g : free;
        }
        return free != nullptr ? *free : sKeptGrids[(mixed >> 16) % kKeptGrids];
    }

    void makeGrid(HostGfxModelVertex* o, const HostGfxModelVertex (&v)[3], u32 n) {
        const f32* pa = &v[0].x;
        const f32* pb = &v[1].x;
        const f32* pc = &v[2].x;
        f32 base[15], toB[15], toC[15], colorBase[4], colorB[4], colorC[4];
        for (u32 e = 0; e < 6; e++) {
            base[e] = pa[e], toB[e] = pb[e] - pa[e], toC[e] = pc[e] - pa[e];
        }
        for (u32 u = 0; u < 3; u++) {
            for (u32 e = 0; e < 3; e++) {
                base[6 + u * 3 + e] = v[0].tex[u][e];
                toB[6 + u * 3 + e] = v[1].tex[u][e] - v[0].tex[u][e];
                toC[6 + u * 3 + e] = v[2].tex[u][e] - v[0].tex[u][e];
            }
        }
        for (u32 e = 0; e < 4; e++) {
            colorBase[e] = v[0].rgba[e] + 0.5f;
            colorB[e] = static_cast< f32 >(v[1].rgba[e] - v[0].rgba[e]);
            colorC[e] = static_cast< f32 >(v[2].rgba[e] - v[0].rgba[e]);
        }
        const f32 step = 1.0f / static_cast< f32 >(n);
        for (u32 i = 0; i <= n; i++) {
            const f32 fb = static_cast< f32 >(i) * step;
            for (u32 j = 0; j + i <= n; j++, o++) {
                const f32 fc = static_cast< f32 >(j) * step;
                o->matrix = v[0].matrix;
                memcpy(o->texRow, v[0].texRow, sizeof(o->texRow));
                f32* po = &o->x;
                for (u32 e = 0; e < 6; e++) {
                    po[e] = base[e] + toB[e] * fb + toC[e] * fc;
                }
                for (u32 u = 0; u < 3; u++) {
                    for (u32 e = 0; e < 3; e++) {
                        o->tex[u][e] = base[6 + u * 3 + e] + toB[6 + u * 3 + e] * fb +
                                       toC[6 + u * 3 + e] * fc;
                    }
                }
                for (u32 e = 0; e < 4; e++) {
                    o->rgba[e] = static_cast< u8 >(colorBase[e] + colorB[e] * fb + colorC[e] * fc);
                }
            }
        }
    }

    void writeGridIndices(u16* out, u32 first, u32 n) {
        for (u32 i = 0; i < n; i++) {
            const u32 next = first + n + 1 - i;  // row i + 1
            for (u32 j = 0; j + i < n; j++) {
                *out++ = static_cast< u16 >(first + j);
                *out++ = static_cast< u16 >(next + j);
                *out++ = static_cast< u16 >(first + j + 1);
                if (j + i + 1 < n) {
                    *out++ = static_cast< u16 >(next + j);
                    *out++ = static_cast< u16 >(next + j + 1);
                    *out++ = static_cast< u16 >(first + j + 1);
                }
            }
            first = next;
        }
    }
}  // namespace

bool rvlNativeSubdivideNeeded(const HostGfxTransform& t) {
    for (u32 u = 1; u < 3; u++) {
        if (t.divide[u] && !t.view[u] && !t.vtxmtx[u]) {
            return true;
        }
    }
    return false;
}

bool rvlNativeSubdivideSubmit(const RvlNativeDraw& d, const HostGfxState* pState, const HostGfxTransform& t, u32 version) {
    if (hostGfxFrameId() != sSubFrame) {
        sSubFrame = hostGfxFrameId();
        sSubFrameMade = 0;
    }
    // Small draws, or none of the frame's budget left: as they are, without the triangle pass.
    bool large = d.spheres == nullptr || d.slotMask == 0;
    if (!large) {
        const f32(*planes)[HOST_CLIP_PLANES][4] = viewPlanes(t);
        for (u32 slot = 0; slot < 10 && !large; slot++) {
            if (d.slotMask & (1u << slot)) {
                f32 pixels = 0.0f;
                classifySphere(t, planes, slot * 3, d.spheres[slot], nullptr, &pixels);
                large = pixels >= kSubMinDrawPixels;
            }
        }
    }
    SubHistory& history = subHistory(d);
    const bool known = history.indices == d.indices && history.first == d.first;
    if (!large || sSubFrameMade >= kSubBudget || (known && !history.cut && hostGfxFrameId() - history.checked < kSubRecheckFrames)) {
        return hostGfxDrawNativeIndexed(d.first, d.indices, d.indexCount, pState, &t, version) != 0;
    }
    const u64 start = hostGetTick();
    sSubDraws++;
    const unsigned long frame = hostGfxFrameId();
    const u32 windowEpoch = static_cast< u32 >(hostGfxArenaEpochOf(d.first));
    const u32 epoch = static_cast< u32 >(hostGfxJobVertexEpoch());
    const bool isFirst = !known || history.checked != frame;  // of this group in the frame
    f32 forward[3];
    forwardOf(d, t, forward);
    bool wholePass = !known || frame - history.scanned >= kSubScanFrames;
    if (!wholePass && isFirst && history.windowEpoch != 0) {
        const bool isValid = history.windowEpoch == windowEpoch && history.gridEpoch == epoch &&
                             history.generation == sListsGeneration &&
                             !hasTurned(history.forward, forward);
        if (!isValid) {
            wholePass = true;
        } else if (sSubFrameMade + history.made <= kSubBudget) {
            const u32 plainCount = history.plainCount, gridIndices = history.gridIndices;
            const u16* plain = plainCount != 0 ? listCopy(history.at, plainCount) : nullptr;
            const u16* grids = listCopy(history.at + plainCount, gridIndices);
            if (grids != nullptr && (plain != nullptr || plainCount == 0)) {
                hostGfxDrawNativeIndexed(sGridWindow, grids, gridIndices, pState, &t, version);
                if (plainCount != 0) {
                    hostGfxDrawNativeIndexed(d.first, plain, plainCount, pState, &t, version);
                }
            } else {
                hostGfxDrawNativeIndexed(d.first, d.indices, d.indexCount, pState, &t, version);
            }
            sSubFrameMade += history.made;
            sSubTriangles += gridIndices / 3;
            sSubReused++;
            history.checked = frame;
            const u64 end = hostGetTick();
            sSubSubmitTicks += end - start;
            sClipTicks += end - start;
            return true;
        }
    }
    const u32 windowStart = d.first - d.first % 65536;
    const ArenaVertices vertices(windowStart);
    u32 units[2], unitCount = 0;
    for (u32 u = 1; u < 3; u++) {
        if (t.divide[u] && !t.view[u] && !t.vtxmtx[u]) {
            units[unitCount++] = u;
        }
    }
    // Triangles left whole keep their own vertices.
    u16* plain = hostGfxIndexAllocTransient(d.indexCount);
    if (plain == nullptr) {
        // No room left for them in this frame: the draw as it is.
        return hostGfxDrawNativeIndexed(d.first, d.indices, d.indexCount, pState, &t, version) != 0;
    }
    u32 plainCount = 0;
    // The grids' indices, one after the other: nothing else takes any during a job.
    u16* grids = nullptr;
    u32 gridIndices = 0;
    const bool areKept = hostGfxArenaIsKept(d.first) != 0;
    const u8 window = static_cast< u8 >(windowEpoch);
    // Whether this pass's lists can serve the next frames.
    const bool isKeeping = wholePass && isFirst && areKept;
    bool canKeep = isKeeping;
    const u32 madeBefore = sSubFrameMade;
    Mtx inverses[10];
    u32 inverseMask = 0;
    // Each vertex's q once: a vertex serves about six triangles, and the scan computed it for
    // every one (about 3.3 ms a drawn frame for one large draw in the paused Comet Observatory,
    // CIA 0.20.11). Only when the draw's vertices span a range the cache holds.
    u8* runMask = sSubRunMask[&history - sSubHistory];
    if (wholePass) {
        memset(runMask, 0, kSubRunMaskBytes);
        history.scanned = frame;
    }
    u32 lowest = 0xFFFF, highest = 0;
    if (wholePass) {
        for (u32 k = 0; k < d.indexCount; k++) {
            const u32 index = d.indices[k];
            lowest = index < lowest ? index : lowest;
            highest = index > highest ? index : highest;
        }
    }
    const bool qCached = wholePass && d.indexCount != 0 && highest - lowest < kSubQCache;
    if (qCached) {
        sStampNow = 0;
        for (u32 i = 0; i < unitCount; i++) {
            for (u32 index = lowest; index <= highest; index++) {
                sWork.q[i][index - lowest] = vertexQ(t, units[i], vertices.input(index, units[i]));
            }
        }
    }
    const u32 wholeIndices = d.indexCount - d.indexCount % 3;
    sSubWholePasses += wholePass ? 1 : 0;
    const u64 loopStart = hostGetTick();
    sSubSetupTicks += loopStart - start;
    for (u32 k = 0; k + 2 < d.indexCount; k += 3) {
        const u32 run = k / 3 / kSubRunTriangles;
        const bool remembered = run < kSubRunMaskBytes * 8;
        if (!wholePass && remembered && (k / 3) % kSubRunTriangles == 0 && !(runMask[run >> 3] & (1u << (run & 7)))) {
            // A run with nothing to cut at the last whole pass: whole, in one copy.
            const u32 end = k + kSubRunTriangles * 3 < wholeIndices ? k + kSubRunTriangles * 3 : wholeIndices;
            memcpy(plain + plainCount, d.indices + k, (end - k) * sizeof(u16));
            plainCount += end - k;
            sSubCopied += (end - k) / 3;
            k = end - 3;
            continue;
        }
        if (sSubFrameMade + 6 > kSubBudget) {
            // The frame's budget is spent: the rest of the draw as it is, in one copy (and looked
            // at again until the next whole pass).
            memcpy(plain + plainCount, d.indices + k, (d.indexCount - k) * sizeof(u16));
            plainCount += d.indexCount - k;
            canKeep = false;
            if (wholePass && remembered) {
                memset(runMask + run / 8, 0xFF, kSubRunMaskBytes - run / 8);
            }
            break;
        }
        sSubLooked++;
        // First the vertices' q, which is cheap: most triangles change it too little to be cut and
        // go whole without their screen positions (about 8 ms a drawn frame in the Comet
        // Observatory, CIA 0.20.6, when those came first).
        const u16* const corners = d.indices + k;
        // n from the largest ratio of the vertices' q over the divided units: 1.1 gives 2, 1.5 gives
        // 5, 1.8 and more the most; none when q changes sign.
        f32 ratio = 1.0f;
        for (u32 i = 0; i < unitCount; i++) {
            f32 q[3];
            for (u32 j = 0; j < 3; j++) {
                q[j] = qCached ? sWork.q[i][corners[j] - lowest]
                               : vertexQ(t, units[i], vertices.input(corners[j], units[i]));
            }
            f32 low = q[0] < q[1] ? (q[0] < q[2] ? q[0] : q[2]) : (q[1] < q[2] ? q[1] : q[2]);
            f32 high = q[0] > q[1] ? (q[0] > q[2] ? q[0] : q[2]) : (q[1] > q[2] ? q[1] : q[2]);
            if (low <= 0.0f && high >= 0.0f) {
                low = high = -1.0f;
                ratio = 0.0f;  // q changes sign (behind the projector): nothing exact to come close to
                break;
            } else if (low < 0.0f) {
                const f32 swap = -low;
                low = -high;
                high = swap;
            }
            if (low > 0.0f && high / low > ratio) {
                ratio = high / low;
            }
        }
        u32 n = ratio > 1.0f ? static_cast< u32 >((ratio - 1.0f) * 10.0f) + 1 : 1;
        if (n > kSubMaxN) {
            n = kSubMaxN;
        }
        f32 clip[3][4];
        if (n > 1) {
            unsigned codes[3];
            for (u32 j = 0; j < 3; j++) {
                vertexToClip(t, vertices.front(corners[j]), clip[j]);
                codes[j] = hostClipOutcode(clip[j]);
            }
            if ((codes[0] | codes[1] | codes[2]) & HOST_CLIP_INVALID_BIT) {
                continue;  // no shape
            }
            if (codes[0] & codes[1] & codes[2]) {
                // Wholly outside one plane: the GPU would drop it, but it may come into view
                // before the next pass.
                if (!isKeeping) {
                    continue;
                }
                n = 1;
            }
        }
        // No smaller than kSubPiecePixels on screen (the 400 x 240 screen spans 2 units of x / w
        // and y / w); a triangle reaching behind the camera stays whole.
        if (n > 1) {
            if (clip[0][3] <= 0.0f || clip[1][3] <= 0.0f || clip[2][3] <= 0.0f) {
                n = 1;
            } else {
                f32 sx[3], sy[3];
                for (u32 j = 0; j < 3; j++) {
                    sx[j] = clip[j][0] / clip[j][3];
                    sy[j] = clip[j][1] / clip[j][3];
                }
                f32 extent = 0.0f;
                for (u32 j = 0; j < 3; j++) {
                    const u32 o = (j + 1) % 3;
                    const f32 dx = std::fabs(sx[j] - sx[o]) * 200.0f, dy = std::fabs(sy[j] - sy[o]) * 200.0f;
                    extent = dx > extent ? dx : extent;
                    extent = dy > extent ? dy : extent;
                }
                const u32 bySize = static_cast< u32 >(extent / kSubPiecePixels);
                n = bySize < n ? (bySize > 1 ? bySize : 1) : n;
            }
        }
        const u32 gridVertices = (n + 1) * (n + 2) / 2;
        // Runs are remembered for a triangle cut (or left whole for the budget), not for every one
        // whose q changes enough: most of those stay whole for their size on screen, which is the
        // costly test (CIA 0.20.13: the pass still took about 3 ms a drawn frame).
        if (n > 1 && remembered) {
            runMask[run >> 3] |= static_cast< u8 >(1u << (run & 7));
        }
        u16* gridOut = nullptr;
        if (n > 1 && sSubFrameMade + gridVertices <= kSubBudget) {
            const u8 matrix = vertices.front(corners[0]).matrix;
            const bool isRigid = matrix == vertices.front(corners[1]).matrix &&
                                 matrix == vertices.front(corners[2]).matrix;
            KeptGrid grid = {{corners[0], corners[1], corners[2]},
                             window, static_cast< u8 >(n), 0, epoch};
            KeptGrid* const place = areKept && isRigid ? &keptGrid(grid) : nullptr;
            canKeep &= place != nullptr;
            bool isMade = place != nullptr && isSameGrid(*place, grid);
            if (isMade) {
                grid.at = place->at;
            } else {
                HostGfxModelVertex v[3], *out;
                for (u32 j = 0; j < 3; j++) {
                    v[j] = vertices.whole(corners[j]);
                }
                const u32 row = matrix < 28 ? matrix : 0, slot = row / 3;
                for (u32 j = 1; j < 3; j++) {
                    if (v[j].matrix == matrix) {
                        continue;
                    }
                    if (!(inverseMask & (1u << slot))) {
                        if (!PSMTXInverse(*reinterpret_cast< const Mtx* >(t.palette[row]), inverses[slot])) {
                            PSMTXIdentity(inverses[slot]);
                        }
                        inverseMask |= 1u << slot;
                    }
                    moveToRow(t, row, inverses[slot], v[j]);
                }
                const unsigned long first = hostGfxArenaAlloc(
                    gridVertices, place != nullptr ? HOST_GFX_ARENA_KEEP : HOST_GFX_ARENA_MODEL_FRAME, &out);
                if (first != HOST_GFX_NO_ARENA) {
                    makeGrid(out, v, n);
                    sSubMade += gridVertices;
                    sGridWindow = first - first % 65536;
                    grid.at = static_cast< u16 >(first % 65536);
                    isMade = true;
                    if (place != nullptr) {
                        *place = grid;
                    }
                }
            }
            gridOut = isMade ? hostGfxIndexAllocTransient(3 * n * n) : nullptr;
            if (gridOut != nullptr) {
                writeGridIndices(gridOut, grid.at, n);
            }
        }
        if (gridOut == nullptr) {  // nothing to cut, or no room left this frame: whole
            canKeep &= n == 1;
            plain[plainCount++] = corners[0];
            plain[plainCount++] = corners[1];
            plain[plainCount++] = corners[2];
            continue;
        }
        grids = grids == nullptr ? gridOut : grids;
        gridIndices += 3 * n * n;
        sSubFrameMade += gridVertices;
        sSubTriangles += n * n;
    }
    const u64 submitStart = hostGetTick();
    sSubLoopTicks += submitStart - loopStart;
    if (gridIndices != 0) {
        hostGfxDrawNativeIndexed(sGridWindow, grids, gridIndices, pState, &t, version);
    }
    if (plainCount != 0) {
        hostGfxDrawNativeIndexed(d.first, plain, plainCount, pState, &t, version);
    }
    history.indices = d.indices;
    history.first = d.first;
    history.checked = frame;
    history.cut = gridIndices != 0;
    if (wholePass && isFirst) {
        history.windowEpoch = 0;
        if (canKeep && gridIndices != 0 &&
            keepLists(history, plain, plainCount, grids, gridIndices)) {
            history.windowEpoch = windowEpoch;
            history.gridEpoch = epoch;
            history.made = sSubFrameMade - madeBefore;
            memcpy(history.forward, forward, sizeof(forward));
        }
    }
    const u64 end = hostGetTick();
    sSubSubmitTicks += end - submitStart;
    sClipTicks += end - start;
    return true;
}

// ##############################################################################################
// # Clipping a draw                                                                            #
// #                                                                                            #
// # The triangles wholly inside go into one index list drawn with the cached vertices; the     #
// # others are clipped (clip.c) into transient vertices and drawn after. A large group's runs  #
// # (gx_state.h, RvlNativeChunk) are judged by their spheres first, so a run wholly inside or  #
// # outside needs no per-triangle test.                                                        #
// ##############################################################################################
bool rvlNativeClipSubmit(const RvlNativeDraw& d, const HostGfxState* pState, const HostGfxTransform& t, u32 version) {
    const u64 start = hostGetTick();
    sClipDraws++;
    u32 windowStart = d.first - d.first % 65536;
    const ArenaVertices vertices(windowStart);
    u16* inside = hostGfxIndexAllocTransient(d.indexCount);
    if (inside == nullptr) {
        return false;
    }
    if (sStampNow == 0 || ++sStampNow == 0) {
        memset(sWork.codes, 0, sizeof(sWork.codes));
        sStampNow = 1;
    }
    // A vertex's outcode, computed once per draw with the clip matrix times its position rows.
    f32 folded[28][4][4];
    u32 foldedMask = 0;
    auto outcode = [&](u32 i) -> unsigned {
        if (sWork.codes[i] >> 8 != sStampNow) {
            const HostGfxModelVertex& v = vertices.front(i);  // position and row only
            const u32 row = v.matrix < 28 ? v.matrix : 0;
            f32(*m)[4] = folded[row];
            if (!(foldedMask & (1u << row))) {
                for (u32 r = 0; r < 4; r++) {
                    const f32* c = t.clip[r];
                    for (u32 k = 0; k < 4; k++) {
                        m[r][k] = c[0] * t.palette[row][k] + c[1] * t.palette[row + 1][k] + c[2] * t.palette[row + 2][k] +
                                  (k == 3 ? c[3] : 0.0f);
                    }
                }
                foldedMask |= 1u << row;
            }
            f32 clip[4];
            for (u32 r = 0; r < 4; r++) {
                clip[r] = m[r][0] * v.x + m[r][1] * v.y + m[r][2] * v.z + m[r][3];
            }
            const unsigned code = hostClipOutcode(clip);
            sWork.codes[i] =
                static_cast< u16 >(sStampNow << 8 | (code == HOST_CLIP_INVALID ? 0x80 : code));
        }
        const u8 code = static_cast< u8 >(sWork.codes[i]);
        return code & 0x80 ? HOST_CLIP_INVALID : code;
    };
    u32 insideCount = 0, used = 0;
    // Inverses of the position matrices, made when a triangle mixes matrices.
    Mtx inverses[10];
    u32 inverseMask = 0;
    // Triangles [k0, k1) (index positions) one by one.
    auto clipTriangles = [&](u32 k0, u32 k1) {
        for (u32 k = k0; k + 2 < k1; k += 3) {
            ClipVertex polygon[HOST_CLIP_MAX_VERTICES], scratch[HOST_CLIP_MAX_VERTICES];
            const unsigned codes[3] = {outcode(d.indices[k]), outcode(d.indices[k + 1]), outcode(d.indices[k + 2])};
            if ((codes[0] | codes[1] | codes[2]) == 0) {
                inside[insideCount++] = d.indices[k];
                inside[insideCount++] = d.indices[k + 1];
                inside[insideCount++] = d.indices[k + 2];
                continue;
            }
            if ((codes[0] | codes[1] | codes[2]) & HOST_CLIP_INVALID_BIT) {
                // A NaN or infinite vertex (skinning, matrices): the triangle has no shape to draw.
                if (sInvalidReports < 3) {
                    sInvalidReports++;
                    // The first invalid vertex, its position matrix rows and the clip matrix's w row.
                    const u32 j = codes[0] & HOST_CLIP_INVALID_BIT ? 0 : codes[1] & HOST_CLIP_INVALID_BIT ? 1 : 2;
                    const HostGfxModelVertex& v = vertices.front(d.indices[k + j]);  // position and row only
                    const u32 row = v.matrix < 28 ? v.matrix : 0;
                    hostLog("native clip: draw with NaN or infinite vertices (first %lu, %lu indices), its triangles dropped; vertex %u, "
                            "matrix row %u\n",
                            static_cast< unsigned long >(d.first), static_cast< unsigned long >(d.indexCount), d.indices[k + j], v.matrix);
                    logFloatBits("native clip:   vertex position", &v.x, 3);
                    logFloatBits("native clip:   its matrix rows", t.palette[row], 12);
                    logFloatBits("native clip:   view-to-clip rows", t.clip[0], 16);
                }
                sInvalidTriangles++;
                continue;
            }
            if (codes[0] & codes[1] & codes[2]) {
                continue;
            }
            for (u32 j = 0; j < 3; j++) {
                polygon[j].v = vertices.whole(d.indices[k + j]);
                setClip(t, polygon[j]);
            }
            u32 row = polygon[0].v.matrix < 28 ? polygon[0].v.matrix : 0;
            for (u32 j = 1; j < 3; j++) {
                if (polygon[j].v.matrix == polygon[0].v.matrix) {
                    continue;
                }
                u32 slot = row / 3;
                if (!(inverseMask & (1u << slot))) {
                    if (!PSMTXInverse(*reinterpret_cast< const Mtx* >(t.palette[row]), inverses[slot])) {
                        PSMTXIdentity(inverses[slot]);
                    }
                    inverseMask |= 1u << slot;
                }
                moveToRow(t, row, inverses[slot], polygon[j].v);
            }
            int n = hostClipPolygon(reinterpret_cast< unsigned char* >(polygon), 3, sizeof(ClipVertex), lerpClipVertex,
                                    reinterpret_cast< unsigned char* >(scratch));
            if (n < 3) {
                continue;
            }
            sClipTriangles++;
            if (used + 3 * static_cast< u32 >(n - 2) > kOutVertices) {
                flushOut(used, pState, t, version);
            }
            for (int j = 1; j + 1 < n; j++) {
                sOut[used++] = polygon[0].v;
                sOut[used++] = polygon[j].v;
                sOut[used++] = polygon[j + 1].v;
            }
        }
    };
    if (d.chunks != nullptr && d.chunkCount != 0) {
        // Large groups come in runs of triangles with their own spheres: runs inside go to the GPU
        // as they are, runs outside are dropped, and only the runs crossing a plane are tested
        // triangle by triangle.
        const f32(*planes)[HOST_CLIP_PLANES][4] = viewPlanes(t);
        const u32 runIndices = RVL_NATIVE_CHUNK_TRIANGLES * 3;
        for (u32 c = 0; c < d.chunkCount; c++) {
            const RvlNativeChunk& chunk = d.chunks[c];
            const u32 k0 = c * runIndices;
            const u32 k1 = k0 + runIndices < d.indexCount ? k0 + runIndices : d.indexCount;
            const int where = chunk.row < 28 ? classifySphere(t, planes, chunk.row, chunk.sphere, nullptr) : SPHERE_CROSSING;
            if (where == SPHERE_INSIDE) {
                memcpy(inside + insideCount, d.indices + k0, (k1 - k0) * sizeof(u16));
                insideCount += k1 - k0;
            } else if (where != SPHERE_OUTSIDE) {
                clipTriangles(k0, k1);
            }
        }
    } else {
        clipTriangles(0, d.indexCount);
    }
    bool submitted = true;
    if (insideCount != 0) {
        submitted = hostGfxDrawNativeIndexed(d.first, inside, insideCount, pState, &t, version) != 0;
    }
    flushOut(used, pState, t, version);
    sClipTicks += hostGetTick() - start;
    return submitted;
}

// ##############################################################################################
// # Counters for the log                                                                       #
// #                                                                                            #
// # Taken and reset by native_submit.cpp's periodic log.                                       #
// ##############################################################################################
void rvlNativeClipTakeStats(u32& draws, u32& triangles, u32& invalid, u32& invalidMatrixDraws, u32& culled, u64& ticks) {
    invalidMatrixDraws = sInvalidMatrixDraws;
    sInvalidReports = sMatrixReports = 0;  // up to three reports of each kind per log
    sInvalidMatrixDraws = 0;
    ticks = sClipTicks;
    sClipTicks = 0;
    culled = sCulledDraws + sCoreCulled;
    sCulledDraws = sCoreCulled = 0;
    hostLog("native cells: %lu draws of large groups partly off screen, %lu triangles of their runs off screen not sent\n",
            static_cast< unsigned long >(sRunCullDraws), static_cast< unsigned long >(sRunCullTriangles));
    {
        const u64 ms = hostGetTickFrequency() / 1000;
        hostLog("native cells work: %lu large groups tested in %lu ms, kept indices copied in"
                " %lu ms, %lu triangles of large groups sent\n",
                static_cast< unsigned long >(sRunCullTests),
                static_cast< unsigned long >(sRunCullTestTicks / ms),
                static_cast< unsigned long >(sRunCullCopyTicks / ms),
                static_cast< unsigned long >(sRunCullSent));
    }
    sRunCullDraws = sRunCullTriangles = 0;
    sRunCullTests = sRunCullSent = 0;
    sRunCullTestTicks = sRunCullCopyTicks = 0;
    if (sSubDraws != 0) {
        hostLog("native subdivide: %lu draws with projected coordinates beyond unit 0, %lu triangles from %lu new vertices\n",
                static_cast< unsigned long >(sSubDraws), static_cast< unsigned long >(sSubTriangles), static_cast< unsigned long >(sSubMade));
        const u64 ms = hostGetTickFrequency() / 1000;
        hostLog("native subdivide pass: setup %lu ms, triangles %lu ms, draws %lu ms; %lu triangles looked at, "
                "%lu copied by runs, %lu whole passes, %lu drawn from kept lists\n",
                static_cast< unsigned long >(sSubSetupTicks / ms), static_cast< unsigned long >(sSubLoopTicks / ms),
                static_cast< unsigned long >(sSubSubmitTicks / ms), static_cast< unsigned long >(sSubLooked),
                static_cast< unsigned long >(sSubCopied), static_cast< unsigned long >(sSubWholePasses),
                static_cast< unsigned long >(sSubReused));
    }
    sSubDraws = sSubTriangles = sSubMade = 0;
    sSubSetupTicks = sSubLoopTicks = sSubSubmitTicks = 0;
    sSubLooked = sSubCopied = sSubWholePasses = sSubReused = 0;
    invalid = sInvalidTriangles;
    sInvalidTriangles = 0;
    draws = sClipDraws;
    triangles = sClipTriangles;
    sClipDraws = 0;
    sClipTriangles = 0;
}

// ##############################################################################################
// # Pictures bent by a lens                                                                    #
// #                                                                                            #
// # 2 of the game's models move their picture by up to half of it with the values of a second  #
// # texture, the lens: the light around a black hole (BlackHole.arc) and the sky of Good Egg's #
// # secret room (DimensionAir.arc). The Wii reads the lens at every pixel (GX indirect         #
// # texturing). The samples of rvlDistortionPlan sit 4 texels apart at most, so the light had  #
// # wide green patches that slid along it, and the sky showed the cuts between its pieces.     #
// #                                                                                            #
// # Here the lens is read at the vertices. Its 2 values go in their red and green, and the     #
// # shader adds those to the picture's coordinate, as it does for the Wii's coordinates from a #
// # colour (buildTransform, native_submit.cpp). The models' own triangles are too large for    #
// # that and are cut into smaller ones: the black hole's once, as neither they nor their lens  #
// # ever change, and the sky's for every picture, as its lens follows the camera, but only     #
// # those on the screen.                                                                       #
// ##############################################################################################
namespace {
    // A lens' texels. GX keeps them in blocks of 32 bytes, 4 rows high.
    struct LensTexels {
        const u8* texels;
        s32 width, height;
        u32 bytes;       // of a texel: 1 (GX_TF_I8), or 2 (GX_TF_IA8, the red apart and first)
        u32 low, range;  // of the green, 0 to 255 in the file (texreduce._stretched)

        explicit LensTexels(const ResTIMG& image)
            : texels(reinterpret_cast< const u8* >(&image) + image.mImageDataOffset),
              width(image.mWidth), height(image.mHeight),
              bytes(image.mFormat == GX_TF_IA8 ? 2 : 1), low(0), range(255) {
            if ((image._19 & 0xC0) == 0xC0) {
                low = image.mPaletteDataOffset & 0xFF;
                range = (image.mPaletteDataOffset >> 8 & 0xFF) - low;
            }
        }
        u32 column(s32 x) const {
            const u32 at = x < 0 ? 0 : x < width ? x : width - 1;
            const u32 wide = 4 - bytes;  // a block has 8 columns, or 4 of 2 bytes
            return (at >> wide) * 32 + (at & ((1 << wide) - 1)) * bytes;
        }
        const u8* row(s32 y) const {
            const u32 at = y < 0 ? 0 : y < height ? y : height - 1;
            return texels + at / 4 * (width * 4 * bytes) + at % 4 * 8;
        }
        // Red in the upper half and green in the lower one.
        u32 pair(const u8* row, u32 column) const {
            return row[column] << 16 | row[column + bytes - 1];
        }
        // The value between the 4 texels around a place, as a GPU reads it: red for the
        // picture's s and, 8 bits higher, green for its t. The place is in 65536ths of a texel
        // from the middle of the first one.
        u16 read(s32 s, s32 t) const {
            const u32 half = 0x800080, right = s >> 8 & 255, down = t >> 8 & 255;
            const u32 a = column(s >> 16), b = column((s >> 16) + 1);
            const u8 *top = row(t >> 16), *bottom = row((t >> 16) + 1);
            const u32 above = pair(top, a) * (256 - right) + pair(top, b) * right + half;
            const u32 below = pair(bottom, a) * (256 - right) + pair(bottom, b) * right + half;
            const u32 both =
                (above >> 8 & 0xFF00FF) * (256 - down) + (below >> 8 & 0xFF00FF) * down + half;
            return both >> 24 | (low + (both >> 8 & 255) * range / 255) << 8;
        }
    };

    // Cuts a triangle in n pieces a side, 8 at most, in the order of writeGridIndices. Each
    // vertex gets its position, 2 units' texture coordinates and the lens. The rest is the first
    // corner's: these 2 materials read none of it. The lens' values are read first, so that each
    // of the 2 halves has room for its numbers in registers.
    HostGfxModelVertex* cutBent(HostGfxModelVertex* o, const HostGfxModelVertex (&v)[3], u32 n,
                                const f32 (*fromNormal)[4], const LensTexels& texels) {
        const f32 step = 1.0f / static_cast< f32 >(n);
        const s32 size[2] = {texels.width, texels.height};
        f32 at[3][9];  // the first corner's place in the lens, position and units' s and t, then
                       // the steps to the 2 others
        for (u32 c = 0; c < 3; c++) {
            for (u32 k = 0; k < 2; k++) {
                const f32* q = fromNormal != nullptr ? fromNormal[k] : nullptr;
                const f32 place =
                    q == nullptr ? v[c].tex[0][k]
                                 : q[0] * v[c].nx + q[1] * v[c].ny + q[2] * v[c].nz + q[3];
                at[c][k] = (place * static_cast< f32 >(size[k]) - 0.5f) * 65536.0f;
                at[c][5 + k] = v[c].tex[0][k];
                at[c][7 + k] = v[c].tex[1][k];
            }
            at[c][2] = v[c].x, at[c][3] = v[c].y, at[c][4] = v[c].z;
            for (u32 e = 0; c != 0 && e < 9; e++) {
                at[c][e] = (at[c][e] - at[0][e]) * step;
            }
        }
        u16 bent[45];
        const s32 right = static_cast< s32 >(at[2][0]), down = static_cast< s32 >(at[2][1]);
        u16* to = bent;
        for (u32 i = 0; i <= n; i++) {
            s32 s = static_cast< s32 >(at[0][0] + at[1][0] * i);
            s32 t = static_cast< s32 >(at[0][1] + at[1][1] * i);
            for (u32 j = i; j <= n; j++, s += right, t += down) {
                *to++ = texels.read(s, t);
            }
        }
        const HostGfxModelVertex rest = v[0];
        const f32 dx = at[2][2], dy = at[2][3], dz = at[2][4];
        const f32 ds = at[2][5], dt = at[2][6], ds1 = at[2][7], dt1 = at[2][8];
        const u16* from = bent;
        for (u32 i = 0; i <= n; i++) {
            const f32 *p = at[0], *q = at[1];
            f32 x = p[2] + q[2] * i, y = p[3] + q[3] * i, z = p[4] + q[4] * i;
            f32 s = p[5] + q[5] * i, t = p[6] + q[6] * i;
            f32 s1 = p[7] + q[7] * i, t1 = p[8] + q[8] * i;
            for (u32 j = i; j <= n; j++, o++, from++) {
                o->x = x, o->y = y, o->z = z;
                o->nx = rest.nx, o->ny = rest.ny, o->nz = rest.nz;
                memcpy(o->rgba, &rest.rgba, 8);  // with the rows of the matrices
                memcpy(o->rgba, from, 2);
                o->tex[0][0] = s, o->tex[0][1] = t, o->tex[0][2] = rest.tex[0][2];
                o->tex[1][0] = s1, o->tex[1][1] = t1, o->tex[1][2] = rest.tex[1][2];
                memcpy(o->tex[2], rest.tex[2], sizeof(o->tex[2]));
                x += dx, y += dy, z += dz, s += ds, t += dt, s1 += ds1, t1 += dt1;
            }
        }
        return o;
    }

    // The cut triangles that are kept, for the group's vertices they were made from.
    struct BentMesh {
        unsigned long sourceFirst, sourceEpoch, first, epoch;
        const u16* indices;
        u32 sourceCount, indexCount;  // of the numbers in the draw's list, before and after
    };
    BentMesh sBentMeshes[64];  // a crystal that breaks has 19 pieces
    u32 sNextBentMesh;

    // The mesh made from the draw's triangles, if it is still there.
    bool useBentMesh(RvlNativeDraw& d) {
        const unsigned long epoch = hostGfxArenaEpochOf(d.first);
        for (const BentMesh& made : sBentMeshes) {
            if (made.sourceFirst == d.first && made.sourceEpoch == epoch &&
                made.sourceCount == d.indexCount && made.indexCount != 0) {
                if (!hostGfxArenaUse(made.first, made.epoch)) {
                    return false;
                }
                d.first = made.first;
                d.indices = made.indices;
                d.indexCount = made.indexCount;
                return true;
            }
        }
        return false;
    }

    void keepBentMesh(const RvlNativeDraw& d, unsigned long first, const u16* indices,
                      u32 count) {
        const unsigned long source = d.first, epoch = hostGfxArenaEpochOf(source);
        BentMesh* to = nullptr;
        for (BentMesh& made : sBentMeshes) {
            if (made.sourceFirst == source && made.sourceCount == d.indexCount) {
                to = &made;  // an older one, of vertices that are no longer there
            }
        }
        to = to != nullptr ? to : &sBentMeshes[sNextBentMesh++ % 64];
        *to = {source, epoch, first, hostGfxArenaEpochOf(first), indices, d.indexCount, count};
    }

    const u32 kBentTriangles = 1024, kBentVertices = 512;  // of a group, the sky has 768 and 480

    // Writes the numbers of the draw's triangles that are not wholly past one edge of the screen
    // (or behind the camera) and returns how many they are. The draw has 1 matrix.
    u32 trianglesOnScreen(const RvlNativeDraw& d, u32 vertexCount, u16* pOut) {
        static u8 sPast[kBentVertices];  // the edges that each vertex is past
        u32 serial;
        const f32(*planes)[4] = viewPlanesIn(sCorePlanes, rvlNativeViewToClip(&serial))[1];
        const f32(*m)[4] = d.matrices[0];
        f32 edge[HOST_CLIP_PLANES][4];  // the planes in the model's own space
        for (u32 p = 0; p < HOST_CLIP_PLANES; p++) {
            const f32* q = planes[p];
            for (u32 e = 0; e < 4; e++) {
                edge[p][e] = q[0] * m[0][e] + q[1] * m[1][e] + q[2] * m[2][e];
            }
            edge[p][3] += q[3];
        }
        const u32 base = d.first % 65536;
        const ArenaVertices vertices(d.first - base);
        for (u32 k = 0; k < vertexCount; k++) {
            const HostGfxModelVertex& v = vertices.front(base + k);  // position and row only
            u32 past = 0;
            for (u32 p = 0; p < HOST_CLIP_PLANES; p++) {
                const f32* q = edge[p];
                past |= floatBits(q[0] * v.x + q[1] * v.y + q[2] * v.z + q[3]) >> 31 << p;
            }
            sPast[k] = past;
        }
        u32 count = 0;
        for (u32 k = 0; k < d.indexCount / 3; k++) {
            u32 past = 0xFF;
            for (u32 c = 0; c < 3; c++) {
                past &= sPast[d.indices[k * 3 + c] - base];
            }
            pOut[count] = k;
            count += past == 0;
        }
        return count;
    }
}  // namespace

// ##############################################################################################
// # Facets that move the picture                                                               #
// #                                                                                            #
// # The crystals that Mario breaks (CrystalCage*.arc and others with IndBendCrystal) show the  #
// # screen behind them, moved by a texture of 4 flat quarters: each facet lies in one of them, #
// # so each shows its own piece of the scene, up to a fifth of the screen away. The samples of #
// # rvlDistortionPlan gave all of them the same mean move and a double image.                  #
// #                                                                                            #
// # Here the texture matrix is in the palette 4 times, moved as each quarter says, and the     #
// # vertices name theirs (RvlNativeDraw::ownRows): the colours stay free for the crystal's     #
// # tint. The pieces of a broken crystal have triangles over more quarters: those are cut      #
// # along the lines between them.                                                              #
// ##############################################################################################
namespace {
    // Keeps the part of a polygon where side * (2 * its coordinate - at) is not negative.
    u32 cutAtLine(const ClipVertex* in, u32 count, u32 unit, u32 axis, f32 at, f32 side,
                  ClipVertex* out) {
        u32 made = 0;
        for (u32 i = 0; i < count; i++) {
            const ClipVertex &a = in[i], &b = in[(i + 1) % count];
            const f32 from = side * (2.0f * a.v.tex[unit][axis] - at);
            const f32 to = side * (2.0f * b.v.tex[unit][axis] - at);
            if (from >= 0.0f) {
                out[made++] = a;
            }
            if ((from >= 0.0f) != (to >= 0.0f)) {
                lerpClipVertex(&out[made++], &a, &b, from / (from - to));
            }
        }
        return made;
    }

    // Writes the triangle's pieces (3 vertices each, none with pOut null) and returns how many.
    // ownRow: the palette row of the first quarter's matrix.
    u32 cutFacets(const HostGfxModelVertex (&v)[3], u32 unit, u32 ownRow,
                  HostGfxModelVertex* pOut) {
        s32 low[2], high[2];
        for (u32 k = 0; k < 2; k++) {
            const f32 a = v[0].tex[unit][k], b = v[1].tex[unit][k], c = v[2].tex[unit][k];
            const f32 least = a < b ? (a < c ? a : c) : (b < c ? b : c);
            const f32 most = a > b ? (a > c ? a : c) : (b > c ? b : c);
            low[k] = static_cast< s32 >(floorf(2.0f * least + 0.02f));  // a corner on a line
            high[k] = static_cast< s32 >(ceilf(2.0f * most - 0.02f)) - 1;
            high[k] = high[k] < low[k] ? low[k] : high[k];
        }
        if ((high[0] - low[0] + 1) * (high[1] - low[1] + 1) > 64) {
            high[0] = low[0], high[1] = low[1];  // no triangle of the game
        }
        const bool whole = low[0] == high[0] && low[1] == high[1];
        u32 triangles = 0;
        for (s32 t = low[1]; t <= high[1]; t++) {
            for (s32 s = low[0]; s <= high[0]; s++) {
                ClipVertex part[2][8] = {};
                u32 count = 3;
                for (u32 c = 0; c < 3; c++) {
                    part[0][c].v = v[c];
                }
                if (!whole) {
                    count = cutAtLine(part[0], count, unit, 0, s, 1.0f, part[1]);
                    count = cutAtLine(part[1], count, unit, 0, s + 1, -1.0f, part[0]);
                    count = cutAtLine(part[0], count, unit, 1, t, 1.0f, part[1]);
                    count = cutAtLine(part[1], count, unit, 1, t + 1, -1.0f, part[0]);
                }
                for (u32 c = 2; c < count; c++, triangles++) {
                    for (u32 e = 0; pOut != nullptr && e < 3; e++, pOut++) {
                        *pOut = part[0][e == 0 ? 0 : c - 2 + e].v;
                        pOut->texRow[0] = static_cast< u8 >(ownRow + (s & 1) * 2 + (t & 1) * 4);
                    }
                }
            }
        }
        return triangles;
    }

    bool useFacetMesh(const RvlLens& lens, RvlNativeDraw& d, u32 ownRow) {
        if (useBentMesh(d)) {
            return true;
        }
        HostGfxModelVertex* out = nullptr;
        u16* indices = nullptr;
        unsigned long first = HOST_GFX_NO_ARENA;
        u32 made = 0;
        for (u32 pass = 0; pass < 2; pass++) {  // counts them, then writes them
            const u32 total = made * 3;
            if (pass == 1) {
                u8* bytes = nullptr;
                first = hostGfxArenaAllocKept(total, total, 0, &bytes, &indices);
                out = reinterpret_cast< HostGfxModelVertex* >(bytes);
                if (first == HOST_GFX_NO_ARENA || indices == nullptr) {
                    return false;
                }
                made = 0;
            }
            for (u32 k = 0; k < d.indexCount; k += 3) {
                HostGfxModelVertex v[3];
                for (u32 c = 0; c < 3; c++) {
                    hostGfxArenaReadVertex(d.first - d.first % 65536 + d.indices[k + c], &v[c]);
                }
                HostGfxModelVertex* const to = pass == 1 ? out + made * 3 : nullptr;
                made += cutFacets(v, lens.facetUnit, ownRow, to);
            }
        }
        for (u32 i = 0; i < made * 3; i++) {
            indices[i] = static_cast< u16 >(first % 65536 + i);
        }
        keepBentMesh(d, first, indices, made * 3);
        d.first = first;
        d.indices = indices;
        d.indexCount = made * 3;
        return true;
    }
}  // namespace

bool rvlNativeMoveFacets(const RvlLens& lens, RvlNativeDraw& d) {
    static f32 sRows[8][4];
    const RvlNativeTexGen& g = d.gen[0];
    const u32 ownRow = (d.matrixCount != 0 ? d.matrixCount : 1) * 3;
    if (!g.generated || g.direct || !g.stq || ownRow + 8 > 30 ||
        !useFacetMesh(lens, d, ownRow)) {
        return false;
    }
    for (u32 q = 0; q < 4; q++) {  // moved by as much after the division: (s + move * q) / q
        for (u32 k = 0; k < 8; k++) {
            const f32 move = lens.facets[q][k / 4] * g.matrix[8 + k % 4];
            sRows[q * 2 + k / 4][k % 4] = g.matrix[k] + move;
        }
    }
    d.ownUnits = 1;
    d.ownRow = static_cast< u8 >(ownRow);
    d.ownRowCount = 8;
    d.ownRows = sRows;
    d.chunks = nullptr;
    d.chunkCount = 0;
    return true;
}

bool rvlNativeBend(const RvlLens& lens, RvlNativeDraw& d, u32 vertexCount) {
    const u32 n = lens.cuts, corners = (n + 1) * (n + 2) / 2, indicesEach = 3 * n * n;
    const bool isKept = lens.fromNormal == nullptr;
    const unsigned long source = d.first;
    u32 count = d.indexCount / 3;
    if (!isKept || !useBentMesh(d)) {
        static u16 sTriangles[kBentTriangles];
        if (count > kBentTriangles || vertexCount > kBentVertices || d.unitCount > 2) {
            return false;
        }
        HostGfxModelVertex* out = nullptr;
        u16* indices = nullptr;
        unsigned long first;
        if (isKept) {
            u8* bytes = nullptr;
            first =
                hostGfxArenaAllocKept(count * corners, count * indicesEach, 0, &bytes, &indices);
            out = reinterpret_cast< HostGfxModelVertex* >(bytes);
        } else {
            count = trianglesOnScreen(d, vertexCount, sTriangles);
            if (count == 0) {
                return false;
            }
            first = hostGfxArenaAlloc(count * corners, HOST_GFX_ARENA_MODEL_FRAME, &out);
            if (first != HOST_GFX_NO_ARENA) {
                indices = hostGfxIndexAllocTransient(count * indicesEach);
            }
        }
        if (first == HOST_GFX_NO_ARENA || indices == nullptr) {
            return false;
        }
        const LensTexels texels(*lens.image);
        for (u32 k = 0; k < count; k++) {
            const u16* corner = &d.indices[(isKept ? k : sTriangles[k]) * 3];
            HostGfxModelVertex v[3];
            for (u32 c = 0; c < 3; c++) {
                hostGfxArenaReadVertex(source - source % 65536 + corner[c], &v[c]);
            }
            out = cutBent(out, v, n, lens.fromNormal, texels);
            writeGridIndices(indices + k * indicesEach, first % 65536 + k * corners, n);
        }
        if (isKept) {
            keepBentMesh(d, first, indices, count * indicesEach);
        }
        d.first = first;
        d.indices = indices;
        d.indexCount = count * indicesEach;
    }
    d.chunks = nullptr;
    d.chunkCount = 0;
    return true;
}
