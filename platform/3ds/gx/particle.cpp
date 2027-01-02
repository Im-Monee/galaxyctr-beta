// ##############################################################################################
// # JPA particles on the 3DS                                                                   #
// #                                                                                            #
// # The game's particles (JParticle, JPA) keep the Wii's drawing code. Where it sends GX its   #
// # vertex arrays, display lists, matrices and TEV state, the 3DS branches of                  #
// # src/JSystem/JParticle hand the same values to this file (JPADraw3DS.hpp). Here the         #
// # vertices and texture coordinates GX would make are computed on the CPU: positions through  #
// # the position matrix, coordinate 0 through the texture coordinate generation, the second    #
// # texture's from the vertex's own. They are drawn with the combiners of particle_tev.inc,    #
// # generated offline from the Wii TEV of every JPA shape and checked against it.              #
// ##############################################################################################
#include "JPADraw3DS.hpp"
#include "Game/Util/DirectDraw.hpp"
#include "Game/Util/ScreenUtil.hpp"
#include "JSystem/JParticle/JPAResourceManager.hpp"
#include "gx_state.h"
#include "host.h"
#include <math.h>
#include <string.h>

void rvl3DSMapJUTTextureCoord(const JUTTexture* texture, f32 s, f32 t, f32& u, f32& v);  // rvl/jut_texture.cpp

// ##############################################################################################
// # State handed over by the JPA code                                                          #
// #                                                                                            #
// # The combiner table's entry type, then what the JPA draw has set so far: its vertex arrays, #
// # texture generation and matrices, the prm and env colours, the colour and alpha modes, and  #
// # the alpha test.                                                                            #
// ##############################################################################################
struct ParticleStage3DS {
    u8 colorSrc[3];
    u8 colorFunc;
    u8 alphaSrc[3];
    u8 alphaFunc;
};

namespace {
#include "particle_tev.inc"

    const u8* sPositions;
    const u8* sTexCoords;
    u32 sTextureMap;
    bool sSecond;
    bool sIndirect;
    f32 sIndirectRows[2];  // the matrix rows' sums times 2^exponent: the texels per unit of the value
    f32 sIndirectMtx[6];   // the matrix times 2^exponent, as GX applies it to (S, T, U) (rippleBatch)
    u32 sTexGen = JPA3DS::TEXGEN_IDENTITY;
    Mtx sTexMtx;
    Mtx sPosMtx;
    GXColor sPrm = {0xFF, 0xFF, 0xFF, 0xFF};
    GXColor sEnv = {0x00, 0x00, 0x00, 0x00};
    u32 sColorMode = 1, sAlphaMode;
    // The highest alpha passing when GX's two comparisons pass a range inside 0-255 (the swimming
    // bubbles' GEQUAL 60 XNOR LEQUAL 39: 40-59), 255 otherwise (setAlphaCompare).
    u32 sAlphaHigh = 255;
    f32 sPointSize = 6.0f, sLineWidth = 6.0f;

    // ##############################################################################################
    // # The batch                                                                                  #
    // #                                                                                            #
    // # Particles are batched: their triangles collect until the texture or a mode changes, then   #
    // # go to the GPU as one draw (TDDraw::drawParticleTriangles, src/Game/Util/DirectDraw.cpp). A #
    // # draw per particle cost about 29 ms a frame at 268 MHz. Quads wholly beyond one side of the #
    // # screen are dropped before they reach the batch.                                            #
    // ##############################################################################################
    // A camera-space vertex with its texture coordinates (0: the generated one, 1: the vertex's).
    struct Vertex {
        TVec3f position;
        TVec2f uv0, uv1;
    };

    // Triangles waiting for one draw (TDDraw::drawParticleTriangles takes up to 192 vertices): the
    // particles of an emitter, each with its prm colour, until a texture or a mode changes. A draw
    // per particle cost about 29 ms a frame at 268 MHz in the file selection (CIA 0.16.0).
    // Clip space when they join the batch: a quad of particles, nearly all of them, is 4 vertices and
    // 6 indices, and none at all when it lies wholly beyond one side of the screen (the 3D particles
    // took about 3 ms of each loop in the CIA 0.18.9 log, 9 at the worst tenth of it).
    const u32 kBatch = 192;
    const u32 kBatchIndices = kBatch / 4 * 6;
    HostGfxVertex sBatchVertices[kBatch];
    TVec2f sBatchUv0[kBatch], sBatchUv1[kBatch];
    u16 sBatchIndices[kBatchIndices];
    u32 sBatchCount, sBatchIndexCount;
    u32 sStatBatches, sStatQuads, sStatCulled;  // for the periodic log (takeStats)
    // CPU time for the periodic log (logFlushReasons): the whole particle draws (beginDraw to their
    // last flush), the GX vertices made from display lists and immediate vertices, and the batches
    // drawn. The rest of the whole is the JPA draw code itself.
    u64 sTicksWhole, sTicksVertices, sTicksBatches, sSessionStart, sSessionEnd;
    // The batches' time split (drawBatchFor): this file's part up to the first hand-off to
    // TDDraw (sHandoffTick, markHandoff), hostGfxDraw's part and of it the recording for the
    // render worker. The rest is TDDraw's own (texture lookups, coordinates, direct state). Also
    // the host draws the batches made and the batches drawn as a rippled grid.
    u64 sTicksSetup, sTicksHost, sTicksRecord, sHandoffTick;
    u32 sStatHostDraws, sStatRippled;

    void markHandoff() {
        if (sHandoffTick == 0) {
            sHandoffTick = hostGetTick();
        }
    }
    // The blending, depth and alpha test the direct state has (setShapeState, setAlphaCompare),
    // valid from beginDraw.
    bool sShapeStateKnown, sAlphaKnown;
    u8 sShapeState[6], sAppliedFunc, sAppliedRef;
    u32 sAppliedHigh;
    JUTTexture* sBatchTextures[4];  // the textures loaded when the batch began

    // The primitive between begin and end, and its vertices still waiting for a triangle.
    GXPrimitive sPrimitive;
    Vertex sPending[4];
    u32 sPendingCount, sStripCount;

    u32 packColor(GXColor color) {
        return (static_cast< u32 >(color.r) << 24) | (static_cast< u32 >(color.g) << 16) | (static_cast< u32 >(color.b) << 8) | color.a;
    }

    bool readsSource(const ParticleStage3DS& stage, u8 source) {
        for (u32 i = 0; i < 3; i++) {
            if (stage.colorSrc[i] == source || stage.alphaSrc[i] == source) {
                return true;
            }
        }
        return false;
    }

    // ##############################################################################################
    // # Indirect textures by a grid                                                                #
    // #                                                                                            #
    // # GX moves each pixel's texture coordinate 0 by the value of the indirect texture; the PICA  #
    // # cannot read one texture by another. A particle's quad becomes a grid of kRippleCells x     #
    // # kRippleCells cells instead: at each grid point the CPU reads the indirect texture (a       #
    // # particle texture as the file has it, in GX's tiles) and moves coordinate 0 as GX would,    #
    // # and the GPU interpolates between the points. The launch stars' ripple                       #
    // # (SuperSpinDriverShootLightInd00: the screen capture moved by up to 32 texels by            #
    // # mr_ind_ripple00) showed nothing with the mean displacement, nor would the blend of two     #
    // # samples, at most 3 texels apart (a tester, Nov 2026). Past kRippleBudget grid vertices in  #
    // # a frame, batches keep the blend of two samples or the mean (drawBatch).                    #
    // ##############################################################################################
    // A quad small on screen gets fewer cells (rippleCells): a launch star far away does not
    // need 289 points, and more stars fit in the budget. The last kRippleReserve points are
    // left to batches that move the screen capture, so with three launch stars in view the
    // ripple of a launch still shows (offline renders against the Wii's, Dec 2026).
    const u32 kRippleCells = 16;  // mr_ind_ripple00 has about 5 rings across: 3 points a ring
    const u32 kRippleMinCells = 4;
    const f32 kRippleCellPixels = 6.0f;  // 16 cells at 128 pixels matched the Wii, 8 did not
    const u32 kRipplePoints = (kRippleCells + 1) * (kRippleCells + 1);
    const u32 kRippleIndices = kRippleCells * kRippleCells * 6;
    const u32 kRippleBudget = 6144;  // grid vertices a frame (21 quads; the transient vertices are 24576)
    const u32 kRippleReserve = 4 * kRipplePoints;  // the launch ripple's 4 quads at most
    HostGfxVertex sRippleVertices[kRipplePoints];
    TVec2f sRippleUv0[kRipplePoints], sRippleUv1[kRipplePoints];
    u16 sRippleIndices[kRippleIndices];
    u32 sRippleCount, sRippleIndexCount;
    unsigned long sRippleFrame;
    u32 sRippleUsed;

    // The formats GX reads here as the file has them: intensity, intensity and alpha.
    bool isRippleFormat(const ResTIMG* timg) {
        return timg != nullptr && timg->mWidth != 0 && timg->mHeight != 0 && timg->mImageDataOffset != 0 &&
               (timg->mFormat == GX_TF_I4 || timg->mFormat == GX_TF_I8 || timg->mFormat == GX_TF_IA4 || timg->mFormat == GX_TF_IA8);
    }

    // A texel coordinate inside the texture by its wrap mode. Most are inside already or 1 texel
    // out, which needs none of the ARM11's slow divisions.
    s32 wrapTexel(s32 x, s32 size, u8 mode) {
        if (x >= 0 && x < size) {
            return x;
        }
        if (mode == GX_REPEAT && x >= -size && x < 2 * size) {
            return x < 0 ? x + size : x - size;
        }
        if (mode == GX_REPEAT) {
            return ((x % size) + size) % size;
        }
        if (mode == GX_MIRROR) {
            const s32 m = ((x % (2 * size)) + 2 * size) % (2 * size);
            return m < size ? m : 2 * size - 1 - m;
        }
        return x < 0 ? 0 : x >= size ? size - 1 : x;
    }

    // A texel's alpha and intensity from GX's tiles: I4 in 8x8 blocks, I8 and IA4 in 8x4, IA8 in
    // 4x4 (alpha byte first); the I formats have their intensity as alpha too.
    void readTexel(const ResTIMG* timg, const u8* image, s32 x, s32 y, f32& a, f32& i) {
        const u32 width = timg->mWidth;
        u32 offset;
        switch (timg->mFormat) {
        case GX_TF_I4:
            offset = ((y / 8) * ((width + 7) / 8) + x / 8) * 32 + (y % 8) * 4 + (x % 8) / 2;
            a = i = static_cast< f32 >(((x & 1) != 0 ? image[offset] & 0xF : image[offset] >> 4) * 17);
            break;
        case GX_TF_I8:
            offset = ((y / 4) * ((width + 7) / 8) + x / 8) * 32 + (y % 4) * 8 + x % 8;
            a = i = static_cast< f32 >(image[offset]);
            break;
        case GX_TF_IA4:
            offset = ((y / 4) * ((width + 7) / 8) + x / 8) * 32 + (y % 4) * 8 + x % 8;
            a = static_cast< f32 >((image[offset] >> 4) * 17);
            i = static_cast< f32 >((image[offset] & 0xF) * 17);
            break;
        default:  // GX_TF_IA8
            offset = ((y / 4) * ((width + 3) / 4) + x / 4) * 32 + ((y % 4) * 4 + x % 4) * 2;
            a = static_cast< f32 >(image[offset]);
            i = static_cast< f32 >(image[offset + 1]);
            break;
        }
    }

    // The indirect texture read at coordinate 1 (bilinear): its alpha and its intensity.
    struct Indirect {
        f32 a, i;
    };
    Indirect readIndirect(const TVec2f& uv1, const ResTIMG* indirect) {
        const u8* image = reinterpret_cast< const u8* >(indirect) + indirect->mImageDataOffset;
        const s32 w = indirect->mWidth, h = indirect->mHeight;
        const f32 fx = uv1.x * w - 0.5f, fy = uv1.y * h - 0.5f;
        const f32 x0f = floorf(fx), y0f = floorf(fy);
        const f32 ax = fx - x0f, ay = fy - y0f;
        const s32 x0 = static_cast< s32 >(x0f), y0 = static_cast< s32 >(y0f);
        Indirect sum = {0.0f, 0.0f};
        for (u32 k = 0; k < 4; k++) {
            const s32 x = wrapTexel(x0 + static_cast< s32 >(k & 1), w, indirect->mWrapS);
            const s32 y = wrapTexel(y0 + static_cast< s32 >(k >> 1), h, indirect->mWrapT);
            const f32 weight = ((k & 1) != 0 ? ax : 1.0f - ax) * ((k >> 1) != 0 ? ay : 1.0f - ay);
            f32 ta, ti;
            readTexel(indirect, image, x, y, ta, ti);
            sum.a += weight * ta;
            sum.i += weight * ti;
        }
        return sum;
    }

    // An indirect texture's texels out of their tiles, alpha and intensity: a grid reads 4 for each
    // of up to 289 points, and finding their place in the tiles cost more than the texel. Trusted
    // as long as the grids below.
    const u32 kTexelMost = 64 * 64;
    struct IndirectTexels {
        const ResTIMG* texture;
        unsigned long frame;
        u8 values[kTexelMost][2];
    };
    IndirectTexels sIndirectTexels[4];
    u32 sNextIndirectTexels;

    // Null for a texture too large for a place.
    const u8 (*indirectTexels(const ResTIMG* texture))[2] {
        const u32 w = texture->mWidth, h = texture->mHeight;
        if (w * h > kTexelMost) {
            return nullptr;
        }
        const unsigned long frame = hostGfxFrameId();
        for (IndirectTexels& t : sIndirectTexels) {
            if (t.texture == texture && frame - t.frame <= 2) {
                t.frame = frame;
                return t.values;
            }
        }
        IndirectTexels& t = sIndirectTexels[sNextIndirectTexels++ % 4];
        t.texture = texture;
        t.frame = frame;
        const u8* image = reinterpret_cast< const u8* >(texture) + texture->mImageDataOffset;
        for (u32 y = 0; y < h; y++) {
            for (u32 x = 0; x < w; x++) {
                f32 a, i;
                readTexel(texture, image, x, y, a, i);
                t.values[y * w + x][0] = static_cast< u8 >(a);
                t.values[y * w + x][1] = static_cast< u8 >(i);
            }
        }
        return t.values;
    }

    // readIndirect from those texels.
    Indirect readTexels(f32 s, f32 t, const ResTIMG* indirect, const u8 (*texels)[2]) {
        const s32 w = indirect->mWidth, h = indirect->mHeight;
        const f32 fx = s * w - 0.5f, fy = t * h - 0.5f;
        s32 x0 = static_cast< s32 >(fx), y0 = static_cast< s32 >(fy);
        f32 ax = fx - x0, ay = fy - y0;
        if (ax < 0.0f) {
            ax += 1.0f, x0--;
        }
        if (ay < 0.0f) {
            ay += 1.0f, y0--;
        }
        const s32 xa = wrapTexel(x0, w, indirect->mWrapS), xb = wrapTexel(x0 + 1, w, indirect->mWrapS);
        const s32 ya = wrapTexel(y0, h, indirect->mWrapT) * w, yb = wrapTexel(y0 + 1, h, indirect->mWrapT) * w;
        const u8 *p = texels[ya + xa], *q = texels[ya + xb], *r = texels[yb + xa], *o = texels[yb + xb];
        const f32 wq = ax * (1.0f - ay), wr = (1.0f - ax) * ay, wo = ax * ay, wp = 1.0f - ax - ay + wo;
        return {wp * p[0] + wq * q[0] + wr * r[0] + wo * o[0], wp * p[1] + wq * q[1] + wr * r[1] + wo * o[1]};
    }

    // What a grid reads from its indirect texture, kept: the quads of an effect read the same
    // points again and again (Honeyhive's water, 1000 points a picture). Only what the last
    // frames used is trusted, as another scene can have another texture at the same address.
    struct IndirectGrid {
        const ResTIMG* texture;
        u32 cells;
        TVec2f corners[4];
        unsigned long frame;
        Indirect values[kRipplePoints];
    };
    const u32 kIndirectGrids = 8;
    IndirectGrid sIndirectGrids[kIndirectGrids];
    u32 sNextIndirectGrid;

    const Indirect* findIndirectGrid(const ResTIMG* texture, u32 cells, const TVec2f* corners) {
        const unsigned long frame = hostGfxFrameId();
        for (IndirectGrid& grid : sIndirectGrids) {
            if (grid.texture == texture && grid.cells == cells && frame - grid.frame <= 2 &&
                memcmp(grid.corners, corners, sizeof(grid.corners)) == 0) {
                grid.frame = frame;
                return grid.values;
            }
        }
        IndirectGrid& grid = sIndirectGrids[sNextIndirectGrid++ % kIndirectGrids];
        grid.texture = texture;
        grid.cells = cells;
        memcpy(grid.corners, corners, sizeof(grid.corners));
        grid.frame = frame;
        Indirect* out = grid.values;
        const u8(*texels)[2] = indirectTexels(texture);
        if (texels != nullptr) {
            const f32 step = 1.0f / cells;
            const TVec2f* c = corners;
            for (u32 row = 0; row <= cells; row++) {
                const f32 v = row * step;
                const f32 s0 = c[0].x + (c[3].x - c[0].x) * v, t0 = c[0].y + (c[3].y - c[0].y) * v;
                const f32 ds = c[1].x + (c[2].x - c[1].x) * v - s0, dt = c[1].y + (c[2].y - c[1].y) * v - t0;
                for (u32 col = 0; col <= cells; col++) {
                    const f32 u = col * step;
                    *out++ = readTexels(s0 + ds * u, t0 + dt * u, texture, texels);
                }
            }
            return grid.values;
        }
        for (u32 row = 0; row <= cells; row++) {
            const f32 v = static_cast< f32 >(row) / cells;
            for (u32 col = 0; col <= cells; col++) {
                const f32 u = static_cast< f32 >(col) / cells;
                const f32 wa = (1.0f - u) * (1.0f - v), wb = u * (1.0f - v);
                const f32 wc = u * v, wd = (1.0f - u) * v;
                const TVec2f* c = corners;
                const TVec2f at(wa * c[0].x + wb * c[1].x + wc * c[2].x + wd * c[3].x,
                                wa * c[0].y + wb * c[1].y + wc * c[2].y + wd * c[3].y);
                *out++ = readIndirect(at, texture);
            }
        }
        return grid.values;
    }

    // Coordinate 0 moved as GX moves it: the indirect texture's (S, T, U) as GX_ITF_8 takes them
    // (alpha, blue, green: alpha, intensity, intensity) less 128 (GX_ITB_STU), through the
    // matrix, in texels of texture 0 (JPAResource::setPTev).
    TVec2f rippled(const TVec2f& uv0, const Indirect& read, f32 width, f32 height) {
        const f32 s = read.a - 128.0f, t = read.i - 128.0f;
        const f32 ds = sIndirectMtx[0] * s + (sIndirectMtx[1] + sIndirectMtx[2]) * t;
        const f32 dt = sIndirectMtx[3] * s + (sIndirectMtx[4] + sIndirectMtx[5]) * t;
        return TVec2f(uv0.x + ds / width, uv0.y + dt / height);
    }

    // The cells a side of the grid of the quad a, b, c, d (clip space): about one a
    // kRippleCellPixels on screen, from kRippleMinCells to kRippleCells. The 200 pixels a unit
    // are the top screen's longer half side, more cells than needed along the shorter one.
    u32 rippleCells(const HostGfxVertex* c) {
        f32 sx[4], sy[4];
        for (u32 k = 0; k < 4; k++) {
            if (c[k].w <= 0.0f) {
                return kRippleCells;
            }
            sx[k] = c[k].x / c[k].w;
            sy[k] = c[k].y / c[k].w;
        }
        f32 longest = 0.0f;
        for (u32 k = 0; k < 4; k++) {
            const f32 dx = sx[(k + 1) & 3] - sx[k], dy = sy[(k + 1) & 3] - sy[k];
            const f32 side = 200.0f * sqrtf(dx * dx + dy * dy);
            longest = side > longest ? side : longest;
        }
        const f32 cells = ceilf(longest / kRippleCellPixels);
        if (cells >= kRippleCells) {
            return kRippleCells;
        }
        return cells <= kRippleMinCells ? kRippleMinCells : static_cast< u32 >(cells);
    }

    // Whether this batch's quads and triangles fit in this frame's grid vertices; counts them.
    // Only a batch that moves the screen capture (priority) may use the reserve.
    bool takeRippleBudget(u32 indexCount, bool priority) {
        const unsigned long frame = hostGfxFrameId();
        if (frame != sRippleFrame) {
            sRippleFrame = frame;
            sRippleUsed = 0;
        }
        u32 needed = 0;
        for (u32 i = 0; i < indexCount;) {
            const u16* q = &sBatchIndices[i];
            if (i + 6 <= indexCount && q[1] == q[0] + 1 && q[2] == q[0] + 2 && q[3] == q[0] && q[4] == q[0] + 2 && q[5] == q[0] + 3) {
                const u32 cells = rippleCells(&sBatchVertices[q[0]]);
                needed += (cells + 1) * (cells + 1);
                i += 6;
            } else {
                needed += 3;
                i += 3;
            }
        }
        if (sRippleUsed + needed > (priority ? kRippleBudget : kRippleBudget - kRippleReserve)) {
            return false;
        }
        sRippleUsed += needed;
        return true;
    }

    // The indices of a grid of cells x cells, kept for each size.
    const u16* gridIndices(u32 cells) {
        static u16 sGrids[8976];  // 4 to 16 cells: the sum of 6 n n
        static bool sMade[kRippleCells + 1];
        u32 at = 0;
        for (u32 n = kRippleMinCells; n < cells; n++) {
            at += 6 * n * n;
        }
        u16* const grid = sGrids + at;
        if (!sMade[cells]) {
            sMade[cells] = true;
            u16* out = grid;
            for (u32 row = 0; row < cells; row++) {
                for (u32 col = 0; col < cells; col++) {
                    const u16 p = static_cast< u16 >(row * (cells + 1) + col);
                    const u16 below = static_cast< u16 >(p + cells + 1);
                    *out++ = p, *out++ = p + 1, *out++ = below + 1;
                    *out++ = p, *out++ = below + 1, *out++ = below;
                }
            }
        }
        return grid;
    }

    // A texture's coordinate mapping (rvl3DSMapJUTTextureCoord: straight, or a screen capture's on
    // its side) as (at, ds, dt) for u and for v: asked once a batch, not for every point.
    struct CoordMap {
        f32 u[3], v[3];
        explicit CoordMap(const JUTTexture* texture) {
            f32 us, vs, ut, vt;
            rvl3DSMapJUTTextureCoord(texture, 0.0f, 0.0f, u[0], v[0]);
            rvl3DSMapJUTTextureCoord(texture, 1.0f, 0.0f, us, vs);
            rvl3DSMapJUTTextureCoord(texture, 0.0f, 1.0f, ut, vt);
            u[1] = us - u[0], v[1] = vs - v[0];
            u[2] = ut - u[0], v[2] = vt - v[0];
        }
        void put(f32 s, f32 t, f32* out) const {
            out[0] = u[0] + u[1] * s + u[2] * t;
            out[1] = v[0] + v[1] * s + v[2] * t;
        }
    };

    // A quad's grid straight into the frame's vertices: every value goes evenly from side to side,
    // so each row steps between its 2 ends. False when a corner needs the CPU's clip test. A grid
    // inside its 4 corners is on screen where they are, so its points need no test of their own.
    bool drawRippleQuad(const HostGfxVertex* c, const TVec2f* c0, const TVec2f* c1, const ResTIMG* indirect, f32 width, f32 height,
                        const CoordMap& first, const CoordMap* second, const HostGfxState& state) {
        for (u32 k = 0; k < 4; k++) {
            if (hostClipOutcode(&c[k].x) != 0) {
                return false;
            }
        }
        const u32 cells = rippleCells(c);
        const Indirect* read = findIndirectGrid(indirect, cells, c1);
        HostGfxModelVertex* o;
        const unsigned long at = hostGfxArenaAlloc((cells + 1) * (cells + 1), HOST_GFX_ARENA_FRAME, &o);
        if (at != HOST_GFX_NO_ARENA) {
            const f32 ds[2] = {sIndirectMtx[0] / width, (sIndirectMtx[1] + sIndirectMtx[2]) / width};
            const f32 dt[2] = {sIndirectMtx[3] / height, (sIndirectMtx[4] + sIndirectMtx[5]) / height};
            // x, y, z, w, then coordinates 0 and 1, of each corner
            f32 p[4][8];
            for (u32 k = 0; k < 4; k++) {
                p[k][0] = c[k].y, p[k][1] = -c[k].x, p[k][2] = c[k].z, p[k][3] = c[k].w;  // turned (putPretransformed)
                p[k][4] = c0[k].x, p[k][5] = c0[k].y, p[k][6] = c1[k].x, p[k][7] = c1[k].y;
            }
            const f32 step = 1.0f / cells;
            for (u32 row = 0; row <= cells; row++) {
                const f32 v = row * step;
                f32 from[8], by[8];
                for (u32 e = 0; e < 8; e++) {
                    from[e] = p[0][e] + (p[3][e] - p[0][e]) * v;
                    by[e] = p[1][e] + (p[2][e] - p[1][e]) * v - from[e];
                }
                for (u32 col = 0; col <= cells; col++, o++, read++) {
                    const f32 u = col * step;
                    o->x = from[0] + by[0] * u;
                    o->y = from[1] + by[1] * u;
                    o->z = from[2] + by[2] * u;
                    o->nx = from[3] + by[3] * u;
                    memcpy(o->rgba, c[0].rgba, 4);
                    const f32 s = read->a - 128.0f, t = read->i - 128.0f;
                    first.put(from[4] + by[4] * u + ds[0] * s + ds[1] * t, from[5] + by[5] * u + dt[0] * s + dt[1] * t, o->tex[0]);
                    o->tex[0][2] = c[0].q0;
                    if (second != nullptr) {
                        second->put(from[6] + by[6] * u, from[7] + by[7] * u, o->tex[1]);
                    } else {
                        o->tex[1][0] = o->tex[1][1] = 0.0f;
                    }
                    o->tex[2][0] = o->tex[2][1] = 0.0f;
                }
            }
        }
        hostGfxDrawFilled(at, gridIndices(cells), cells * cells * 6, HOST_GFX_TRIANGLES, &state);
        return true;
    }

    // The batch drawn with coordinate 0 moved per grid point: each quad (two triangles a, b, c
    // and a, c, d: quad()) as a grid, any other triangle by its corners.
    void drawRippledBatch(u32 indexCount, const ResTIMG* indirect, JUTTexture* texture, JUTTexture* second, u32 constant, const HostGfxStage* stages,
                          u32 stageCount, u8 bufferAlpha) {
        const f32 width = static_cast< f32 >(texture->getWidth()), height = static_cast< f32 >(texture->getHeight());
        sRippleCount = sRippleIndexCount = 0;
        HostGfxState state;
        TDDraw::makeParticleState(state, texture, second, constant, stages, stageCount, bufferAlpha);
        const CoordMap firstMap(texture), secondMap(second);
        const auto flush = [&]() {
            if (sRippleIndexCount != 0) {
                markHandoff();
                TDDraw::drawParticleTriangles(sRippleVertices, sRippleUv0, second != nullptr ? sRippleUv1 : nullptr, sRippleCount, sRippleIndices,
                                              sRippleIndexCount, texture, second, constant, stages, stageCount, bufferAlpha);
            }
            sRippleCount = sRippleIndexCount = 0;
        };
        for (u32 i = 0; i < indexCount;) {
            const u16* q = &sBatchIndices[i];
            if (i + 6 <= indexCount && q[1] == q[0] + 1 && q[2] == q[0] + 2 && q[3] == q[0] && q[4] == q[0] + 2 && q[5] == q[0] + 3) {
                flush();
                const HostGfxVertex* c = &sBatchVertices[q[0]];
                const TVec2f* c0 = &sBatchUv0[q[0]];
                const TVec2f* c1 = &sBatchUv1[q[0]];
                markHandoff();
                if (drawRippleQuad(c, c0, c1, indirect, width, height, firstMap, second != nullptr ? &secondMap : nullptr, state)) {
                    i += 6;
                    continue;
                }
                const u32 cells = rippleCells(c);
                const Indirect* read = findIndirectGrid(indirect, cells, c1);
                for (u32 row = 0; row <= cells; row++) {
                    const f32 v = static_cast< f32 >(row) / cells;
                    for (u32 col = 0; col <= cells; col++) {
                        const f32 u = static_cast< f32 >(col) / cells;
                        // Weights of a, b, c, d: a to b along u, d to c along u, then a-b to d-c along v.
                        const f32 wa = (1.0f - u) * (1.0f - v), wb = u * (1.0f - v), wc = u * v, wd = (1.0f - u) * v;
                        HostGfxVertex& out = sRippleVertices[sRippleCount];
                        out = c[0];
                        out.x = wa * c[0].x + wb * c[1].x + wc * c[2].x + wd * c[3].x;
                        out.y = wa * c[0].y + wb * c[1].y + wc * c[2].y + wd * c[3].y;
                        out.z = wa * c[0].z + wb * c[1].z + wc * c[2].z + wd * c[3].z;
                        out.w = wa * c[0].w + wb * c[1].w + wc * c[2].w + wd * c[3].w;
                        const TVec2f uv0(wa * c0[0].x + wb * c0[1].x + wc * c0[2].x + wd * c0[3].x, wa * c0[0].y + wb * c0[1].y + wc * c0[2].y + wd * c0[3].y);
                        const TVec2f uv1(wa * c1[0].x + wb * c1[1].x + wc * c1[2].x + wd * c1[3].x, wa * c1[0].y + wb * c1[1].y + wc * c1[2].y + wd * c1[3].y);
                        sRippleUv1[sRippleCount] = uv1;
                        sRippleUv0[sRippleCount] = rippled(uv0, *read++, width, height);
                        sRippleCount++;
                    }
                }
                for (u32 row = 0; row < cells; row++) {
                    for (u32 col = 0; col < cells; col++) {
                        const u16 p = static_cast< u16 >(row * (cells + 1) + col);
                        const u16 below = static_cast< u16 >(p + cells + 1);
                        const u16 cell[6] = {p, static_cast< u16 >(p + 1), static_cast< u16 >(below + 1), p, static_cast< u16 >(below + 1), below};
                        for (u32 k = 0; k < 6; k++) {
                            sRippleIndices[sRippleIndexCount++] = cell[k];
                        }
                    }
                }
                flush();
                i += 6;
            } else {
                if (sRippleCount + 3 > kRipplePoints || sRippleIndexCount + 3 > kRippleIndices) {
                    flush();
                }
                for (u32 k = 0; k < 3; k++) {
                    const u16 index = q[k];
                    sRippleVertices[sRippleCount] = sBatchVertices[index];
                    sRippleUv1[sRippleCount] = sBatchUv1[index];
                    sRippleUv0[sRippleCount] =
                        rippled(sBatchUv0[index], readIndirect(sBatchUv1[index], indirect), width, height);
                    sRippleIndices[sRippleIndexCount++] = static_cast< u16 >(sRippleCount++);
                }
                i += 3;
            }
        }
        flush();
    }

    // ##############################################################################################
    // # Drawing a batch                                                                            #
    // #                                                                                            #
    // # The combiner stages for the batch's colour and alpha modes (and the second texture's       #
    // # stage), the textures, the blending, depth and alpha test, then one draw of all its         #
    // # triangles. A batch that would sample a texture not loaded for it is dropped, as GX would   #
    // # draw garbage.                                                                              #
    // ##############################################################################################
    void drawBatch() {
        if (sBatchCount == 0) {
            return;
        }
        const u32 count = sBatchCount, indexCount = sBatchIndexCount;
        sBatchCount = sBatchIndexCount = 0;
        sStatBatches++;
        JUTTexture* texture = sBatchTextures[sTextureMap & 1];
        JUTTexture* second = sSecond ? sBatchTextures[3] : nullptr;
        const u32 mode = sColorMode < 6 ? sColorMode : 1;
        // The screen capture is RGB565 on the Wii, so its alpha is 1. Here it is a copy of the frame
        // buffer, alpha 0 under most of the scene, and the alpha test dropped the whole effect (the
        // shock waves of AstroCore and ShockWaveGenerator): its alpha is not read (alpha mode 1).
        const bool capture = texture != nullptr && texture->getTexInfo() == MR::getScreenResTIMG();
        const ParticleStage3DS* table[2] = {&kParticleColorStages[mode][capture ? 1 : sAlphaMode & 1], &kParticleSecondStage};
        u32 stageCount = second != nullptr ? 2 : 1;
        if (texture == nullptr && readsSource(*table[0], 0x03)) {
            return;  // GX would sample a texture loaded for something else
        }
        HostGfxStage stages[6] = {};
        for (u32 i = 0; i < stageCount; i++) {
            for (u32 k = 0; k < 3; k++) {
                stages[i].colorSrc[k] = table[i]->colorSrc[k];
                stages[i].alphaSrc[k] = table[i]->alphaSrc[k];
            }
            stages[i].colorFunc = table[i]->colorFunc;
            stages[i].alphaFunc = table[i]->alphaFunc;
        }
        u32 constant = kParticleConstantWhite[mode] ? 0xFFFFFFFFu : packColor(sEnv);
        // GX indirect texturing, which the PICA lacks (RvlDistortion): the first texture displaced by
        // the value of the distortion as the blend of two samples, as native_submit.cpp does. With a
        // second texture or the alpha range's stages, no units or stages left: the displacement of
        // the middle of the values.
        JUTTexture* distortion = sIndirect && texture != nullptr && texture->getWidth() != 0 && texture->getHeight() != 0 ? sBatchTextures[2] : nullptr;
        // The grid of moved coordinates when the indirect texture can be read here and the frame
        // has grid vertices left (drawRippledBatch); else the blend or the mean below.
        const ResTIMG* rippleTexture = distortion != nullptr && isRippleFormat(distortion->getTexInfo()) && readsSource(*table[0], 0x03) &&
                                               takeRippleBudget(indexCount, capture)
                                           ? distortion->getTexInfo()
                                           : nullptr;
        if (rippleTexture != nullptr) {
            distortion = nullptr;
        }
        RvlDistortion plan = {};
        if (distortion != nullptr && distortion->getTexInfo() != nullptr) {
            rvlDistortionPlan(distortion->getTexInfo(), sIndirectRows[0], sIndirectRows[1], texture->getWidth(), texture->getHeight(), 0, 2, 0, plan);
            if (second != nullptr || sAlphaHigh != 255 || !readsSource(*table[0], 0x03)) {
                for (u32 i = 0; i < count; i++) {
                    sBatchUv0[i].x += plan.mean[0];
                    sBatchUv0[i].y += plan.mean[1];
                }
                distortion = nullptr;
            }
        } else {
            distortion = nullptr;
        }
        if (distortion != nullptr) {
            HostGfxStage distorted[3] = {};
            distorted[0].colorSrc[0] = 5;     // GPU_TEXTURE2
            distorted[0].colorSrc[1] = 0x0E;  // GPU_CONSTANT
            distorted[0].colorFunc = 5;       // GPU_SUBTRACT
            distorted[0].colorScale = plan.scale;
            distorted[0].constant = plan.low * 0x01010101u;
            distorted[1].colorSrc[0] = 4;     // GPU_TEXTURE1
            distorted[1].colorSrc[1] = 3;     // GPU_TEXTURE0
            distorted[1].colorSrc[2] = 0x0F;  // GPU_PREVIOUS
            distorted[1].colorFunc = 4;       // GPU_INTERPOLATE
            distorted[1].alphaSrc[0] = 3;
            distorted[2] = stages[0];
            for (u32 k = 0; k < 3; k++) {
                distorted[2].colorSrc[k] = distorted[2].colorSrc[k] == 3 ? 0x0F : distorted[2].colorSrc[k];
                distorted[2].alphaSrc[k] = distorted[2].alphaSrc[k] == 3 ? 0x0F : distorted[2].alphaSrc[k];
            }
            const f32 halfStep[2] = {0.5f * plan.step[0], 0.5f * plan.step[1]};
            markHandoff();
            TDDraw::drawParticleDistortedTriangles(sBatchVertices, sBatchUv0, sBatchUv1, count, sBatchIndices, indexCount, texture, distortion,
                                                   plan.mean, halfStep, constant, distorted, 3);
            return;
        }
        u8 bufferAlpha = 0;
        if (sAlphaHigh < 255) {
            // The alpha test passes A >= low; the upper end is made in the combiners, which keep the
            // colour: a step, (A - high) * 4, * 8, * 8, saturates to 255 for A > high and 0 below,
            // and the last combiner takes it off A (the buffer keeps A from the particle's last
            // stage): A where A <= high, 0 above. The particle combiners never read the constant's
            // alpha, which holds high.
            const u32 last = stageCount - 1;
            for (u32 i = stageCount; i < stageCount + 4; i++) {
                HostGfxStage& h = stages[i];
                h.colorSrc[0] = h.colorSrc[1] = h.colorSrc[2] = 0x0F;  // GPU_PREVIOUS
                h.colorFunc = 0;  // GPU_REPLACE
                h.alphaSrc[0] = h.alphaSrc[1] = h.alphaSrc[2] = 0x0F;
                h.alphaScale = 2;  // GPU_TEVSCALE_4
            }
            stages[stageCount].alphaSrc[1] = 0x0E;  // GPU_CONSTANT
            stages[stageCount].alphaFunc = 5;  // GPU_SUBTRACT: PREVIOUS - high
            stages[stageCount + 1].alphaFunc = 2;  // GPU_ADD: PREVIOUS + PREVIOUS
            stages[stageCount + 2].alphaFunc = 2;
            HostGfxStage& out = stages[stageCount + 3];
            out.alphaSrc[0] = 0x0D;  // GPU_PREVIOUS_BUFFER: A
            out.alphaFunc = 5;  // A - step
            out.alphaScale = 0;
            bufferAlpha = static_cast< u8 >(1u << last);
            constant = (constant & 0xFFFFFF00u) | sAlphaHigh;
            stageCount += 4;
        }
        if (rippleTexture != nullptr) {
            sStatRippled++;
            drawRippledBatch(indexCount, rippleTexture, texture, second, constant, stages, stageCount, bufferAlpha);
            return;
        }
        markHandoff();
        TDDraw::drawParticleTriangles(sBatchVertices, sBatchUv0, second != nullptr ? sBatchUv1 : nullptr, count, sBatchIndices, indexCount, texture,
                                      second, constant, stages, stageCount, bufferAlpha);
    }

    // Why batches were drawn (the periodic log, takeStats): a full batch, other textures, another
    // array or texture map, second or indirect texture, indirect matrix, env colour, modes, alpha
    // test, blending or depth, the end of the particles.
    enum { FLUSH_FULL, FLUSH_TEXTURE, FLUSH_ARRAYS, FLUSH_EXTEX, FLUSH_INDIRECT, FLUSH_ENV, FLUSH_MODES, FLUSH_ALPHA, FLUSH_SHAPE, FLUSH_END, FLUSH_REASONS };
    u32 sFlushReasons[FLUSH_REASONS];

    void drawBatchFor(u32 reason) {
        if (sBatchCount != 0) {
            sFlushReasons[reason]++;
            unsigned long calls0, calls1;
            unsigned long long host0, host1, record0, record1;
            hostGfxDirectTotals(&calls0, &host0, &record0);
            sHandoffTick = 0;
            const u64 start = hostGetTick();
            drawBatch();
            const u64 now = hostGetTick();
            sTicksBatches += now - start;
            sTicksSetup += (sHandoffTick != 0 ? sHandoffTick : now) - start;
            hostGfxDirectTotals(&calls1, &host1, &record1);
            sTicksHost += host1 - host0;
            sTicksRecord += record1 - record0;
            sStatHostDraws += calls1 - calls0;
        }
    }

    // Room for vertices and indices in the batch, with the textures loaded now.
    void prepareBatch(u32 vertices, u32 indices) {
        JUTTexture* const* loaded = JPAResourceManager::sLoadedTexture;
        if (sBatchCount + vertices > kBatch || sBatchIndexCount + indices > kBatchIndices ||
            (sBatchCount != 0 && (loaded[0] != sBatchTextures[0] || loaded[1] != sBatchTextures[1] || loaded[2] != sBatchTextures[2] ||
                                  loaded[3] != sBatchTextures[3]))) {
            drawBatchFor(sBatchCount + vertices > kBatch || sBatchIndexCount + indices > kBatchIndices ? FLUSH_FULL : FLUSH_TEXTURE);
        }
        if (sBatchCount == 0) {
            for (u32 i = 0; i < 4; i++) {
                sBatchTextures[i] = loaded[i];
            }
        }
    }

    void addVertex(const Vertex& v, const HostGfxVertex& clip) {
        sBatchVertices[sBatchCount] = clip;
        sBatchUv0[sBatchCount] = v.uv0;
        sBatchUv1[sBatchCount] = v.uv1;
        sBatchCount++;
    }

    void triangle(const Vertex& a, const Vertex& b, const Vertex& c) {
        prepareBatch(3, 3);
        const u32 color = packColor(sPrm);
        const Vertex* v[3] = {&a, &b, &c};
        for (u32 i = 0; i < 3; i++) {
            HostGfxVertex clip;
            TDDraw::particleVertexToClip(v[i]->position, clip, color);
            sBatchIndices[sBatchIndexCount++] = static_cast< u16 >(sBatchCount);
            addVertex(*v[i], clip);
        }
    }

    // The triangles (a, b, c) and (a, c, d). Beyond one side of the screen, all four corners beyond
    // the same side, the GPU would draw nothing of it.
    void quad(const Vertex* v) {
        const u32 color = packColor(sPrm);
        HostGfxVertex clip[4];
        u32 outside = 15;
        for (u32 i = 0; i < 4; i++) {
            TDDraw::particleVertexToClip(v[i].position, clip[i], color);
            const f32 w = clip[i].w;
            outside &= (clip[i].x > w ? 1u : 0u) | (clip[i].x < -w ? 2u : 0u) | (clip[i].y > w ? 4u : 0u) | (clip[i].y < -w ? 8u : 0u);
        }
        if (outside != 0) {
            sStatCulled++;
            return;
        }
        prepareBatch(4, 6);  // after the test: a dropped quad does not end the batch
        sStatQuads++;
        const u16 first = static_cast< u16 >(sBatchCount);
        for (u32 i = 0; i < 4; i++) {
            addVertex(v[i], clip[i]);
        }
        static const u8 kQuad[6] = {0, 1, 2, 0, 2, 3};
        for (u32 i = 0; i < 6; i++) {
            sBatchIndices[sBatchIndexCount++] = static_cast< u16 >(first + kQuad[i]);
        }
    }

    // ##############################################################################################
    // # GX's vertices and primitives, rebuilt                                                      #
    // #                                                                                            #
    // # makeVertex is what GX's transform unit does to one vertex; points and lines (which the     #
    // # PICA does not draw) become camera-facing squares and bands of their size on screen; add    #
    // # turns the incoming vertices of quads, strips and fans into triangles.                      #
    // ##############################################################################################
    // GX's vertex: the position through GX_PNMTX0, coordinate 0 through the texture coordinate
    // generation (GX_TG_TEX0 with (s, t, 1, 1), or GX_TG_POS with the model-space position).
    Vertex makeVertex(f32 x, f32 y, f32 z, f32 s, f32 t) {
        Vertex v;
        const TVec3f model(x, y, z);
        PSMTXMultVec(sPosMtx, &model, &v.position);
        v.uv1 = TVec2f(s, t);
        if (sTexGen == JPA3DS::TEXGEN_MATRIX) {
            v.uv0 = TVec2f(sTexMtx[0][0] * s + sTexMtx[0][1] * t + sTexMtx[0][2] + sTexMtx[0][3],
                           sTexMtx[1][0] * s + sTexMtx[1][1] * t + sTexMtx[1][2] + sTexMtx[1][3]);
        } else if (sTexGen == JPA3DS::TEXGEN_POSITION) {
            const f32 ps = sTexMtx[0][0] * x + sTexMtx[0][1] * y + sTexMtx[0][2] * z + sTexMtx[0][3];
            const f32 pt = sTexMtx[1][0] * x + sTexMtx[1][1] * y + sTexMtx[1][2] * z + sTexMtx[1][3];
            const f32 q = sTexMtx[2][0] * x + sTexMtx[2][1] * y + sTexMtx[2][2] * z + sTexMtx[2][3];
            // Divided at the vertex: exact when q is the same at every vertex (a billboard facing
            // the camera of a projection from it); the GPU has no projective coordinate here.
            v.uv0 = q != 0.0f ? TVec2f(ps / q, pt / q) : TVec2f(0.0f, 0.0f);
        } else {
            v.uv0 = TVec2f(s, t);
        }
        return v;
    }

    // GX_POINTS: a square of the point size (pixels / 6) facing the camera, its coordinates
    // offset from 0 to 1 across it (GXEnableTexOffsets, GX_TO_ONE).
    void point(const Vertex& v) {
        const f32 half = 0.5f * (sPointSize / 6.0f) * TDDraw::directViewUnitsPerPixel(v.position);
        Vertex c[4] = {v, v, v, v};
        const f32 dx[4] = {-half, half, half, -half}, dy[4] = {half, half, -half, -half};
        const f32 ds[4] = {0.0f, 1.0f, 1.0f, 0.0f}, dt[4] = {0.0f, 0.0f, 1.0f, 1.0f};
        for (u32 i = 0; i < 4; i++) {
            c[i].position.x += dx[i];
            c[i].position.y += dy[i];
            c[i].uv0.x += ds[i];
            c[i].uv0.y += dt[i];
            c[i].uv1.x += ds[i];
            c[i].uv1.y += dt[i];
        }
        quad(c);
    }

    // GX_LINES: a band of the line width (pixels / 6) across the line on the screen, its s offset
    // from 0 to 1 across it (GX_TO_ONE).
    void line(const Vertex& a, const Vertex& b) {
        f32 dx = b.position.x - a.position.x, dy = b.position.y - a.position.y;
        const f32 length = sqrtf(dx * dx + dy * dy);
        if (length == 0.0f) {
            dx = 1.0f, dy = 0.0f;
        } else {
            dx /= length, dy /= length;
        }
        Vertex c[4] = {a, b, b, a};
        for (u32 i = 0; i < 4; i++) {
            const f32 half = 0.5f * (sLineWidth / 6.0f) * TDDraw::directViewUnitsPerPixel(c[i].position);
            const f32 side = i == 0 || i == 1 ? -1.0f : 1.0f;
            c[i].position.x += -dy * half * side;
            c[i].position.y += dx * half * side;
            const f32 offset = side > 0.0f ? 1.0f : 0.0f;
            c[i].uv0.x += offset;
            c[i].uv1.x += offset;
        }
        quad(c);
    }

    void add(const Vertex& v) {
        switch (sPrimitive) {
        case GX_POINTS:
            point(v);
            break;
        case GX_LINES:
            sPending[sPendingCount++] = v;
            if (sPendingCount == 2) {
                line(sPending[0], sPending[1]);
                sPendingCount = 0;
            }
            break;
        case GX_TRIANGLESTRIP:
            if (sStripCount >= 2) {
                // GX alternates the winding; particles are drawn without culling.
                triangle(sPending[0], sPending[1], v);
            }
            sPending[0] = sPending[1];
            sPending[1] = v;
            sStripCount++;
            break;
        case GX_QUADS:
            sPending[sPendingCount++] = v;
            if (sPendingCount == 4) {
                quad(sPending);
                sPendingCount = 0;
            }
            break;
        default:
            break;
        }
    }

    // ##############################################################################################
    // # The alpha test                                                                             #
    // #                                                                                            #
    // # GX tests alpha with two comparisons and a logic operation; the PICA has one comparison.    #
    // # computeAlphaTest finds the one comparison that passes the same values, and for a range     #
    // # inside 0-255 also the highest value, which the combiners then cut off.                     #
    // ##############################################################################################
    // GX comparison of an alpha value (GXCompare).
    bool compare(GXCompare comp, u32 a, u32 ref) {
        switch (comp) {
        case GX_NEVER:
            return false;
        case GX_LESS:
            return a < ref;
        case GX_EQUAL:
            return a == ref;
        case GX_LEQUAL:
            return a <= ref;
        case GX_GREATER:
            return a > ref;
        case GX_NEQUAL:
            return a != ref;
        case GX_GEQUAL:
            return a >= ref;
        default:
            return true;
        }
    }
    // What setAlphaCompare applies for GX's two comparisons: the PICA test and the highest alpha
    // passing (sAlphaHigh).
    void computeAlphaTest(GXCompare comp0, u8 ref0, GXAlphaOp op, GXCompare comp1, u8 ref1, u8& outFunc, u8& outRef, u32& outHigh) {
        enum { NEVER = 0, ALWAYS = 1, EQUAL = 2, NOTEQUAL = 3, LEQUAL = 5, GEQUAL = 7 };
        u32 count = 0, first = 256, last = 0, missing = 0;
        for (u32 a = 0; a < 256; a++) {
            const bool x = compare(comp0, a, ref0), y = compare(comp1, a, ref1);
            bool pass;
            switch (op) {
            case GX_AOP_AND:
                pass = x && y;
                break;
            case GX_AOP_OR:
                pass = x || y;
                break;
            case GX_AOP_XOR:
                pass = x != y;
                break;
            default:
                pass = x == y;
                break;
            }
            if (pass) {
                count++;
                first = first < a ? first : a;
                last = a;
            } else {
                missing = a;
            }
        }
        u8 func = GEQUAL, ref = static_cast< u8 >(first);
        u32 high = 255;
        if (count == 0) {
            func = NEVER, ref = 0;
        } else if (count == 256) {
            func = ALWAYS, ref = 0;
        } else if (count == last - first + 1 && last == 255) {
            func = GEQUAL;
        } else if (count == last - first + 1 && first == 0) {
            func = LEQUAL, ref = static_cast< u8 >(last);
        } else if (count == 1) {
            func = EQUAL;
        } else if (count == 255) {
            func = NOTEQUAL, ref = static_cast< u8 >(missing);
        } else if (count == last - first + 1) {
            high = last;  // first > 0, last < 255
        }
        outFunc = func, outRef = ref, outHigh = high;
    }
}  // namespace

namespace JPA3DS {
    // ##############################################################################################
    // # The interface for the JPA code (JPADraw3DS.hpp)                                            #
    // #                                                                                            #
    // # Called from the 3DS branches of the JPA draws in place of their GX calls. A change of the  #
    // # batch's texture, mode or state draws the batch first; the reason is counted for the log.   #
    // ##############################################################################################
    void setArrays(const u8* pPositions, const u8* pTexCoords, u32 textureMap) {
        if (textureMap != sTextureMap) {
            drawBatchFor(FLUSH_ARRAYS);
        }
        sPositions = pPositions;
        sTexCoords = pTexCoords;
        sTextureMap = textureMap;
    }

    void setExTex(bool second, bool indirect) {
        if (second != sSecond || indirect != sIndirect) {
            drawBatchFor(FLUSH_EXTEX);
        }
        sSecond = second;
        sIndirect = indirect;
    }

    void setIndirect(const f32* pMatrix, s8 exponent) {
        drawBatchFor(FLUSH_INDIRECT);
        sIndirectRows[0] = ldexpf(pMatrix[0] + pMatrix[1] + pMatrix[2], exponent);
        sIndirectRows[1] = ldexpf(pMatrix[3] + pMatrix[4] + pMatrix[5], exponent);
        for (u32 i = 0; i < 6; i++) {
            sIndirectMtx[i] = ldexpf(pMatrix[i], exponent);
        }
    }

    void setTexGen(u32 mode) {
        sTexGen = mode;
    }

    void loadTexMtx(const Mtx matrix) {
        PSMTXCopy(matrix, sTexMtx);
    }

    void loadPosMtx(const Mtx matrix) {
        PSMTXCopy(matrix, sPosMtx);
    }

    void setTevColor(GXTevRegID id, GXColor color) {
        if (id == GX_TEVREG0) {
            sPrm = color;
        } else if (id == GX_TEVREG1) {
            // No combiner reads its alpha, and children that take their parent's colour have in
            // it what the memory had before (JPABaseParticle::init_c): that must not end a batch.
            color.a = 0xFF;
            if (packColor(color) != packColor(sEnv)) {
                drawBatchFor(FLUSH_ENV);
            }
            sEnv = color;
        }
    }

    void setModes(u32 colorMode, u32 alphaMode) {
        if (colorMode != sColorMode || alphaMode != sAlphaMode) {
            drawBatchFor(FLUSH_MODES);
        }
        sColorMode = colorMode;
        sAlphaMode = alphaMode;
    }

    // The one PICA comparison passing the alpha values the two GX ones do (checked offline for
    // all 256 values): the values passing make no comparison or all of them, the
    // values from one up, up to one, one or all but one. A range inside 0-255 takes its lower
    // bound here and its upper one in the combiners (flush, sAlphaHigh).
    void setAlphaCompare(GXCompare comp0, u8 ref0, GXAlphaOp op, GXCompare comp1, u8 ref1) {
        // The same as the last emitter's, nearly always: the 256 comparisons below once.
        static bool sKnown;
        static GXCompare sComp0, sComp1;
        static GXAlphaOp sOp;
        static u8 sRef0, sRef1, sFunc, sRef;
        static u32 sHigh;
        if (!(sKnown && comp0 == sComp0 && ref0 == sRef0 && op == sOp && comp1 == sComp1 && ref1 == sRef1)) {
            computeAlphaTest(comp0, ref0, op, comp1, ref1, sFunc, sRef, sHigh);
            sKnown = true;
            sComp0 = comp0, sRef0 = ref0, sOp = op, sComp1 = comp1, sRef1 = ref1;
        }
        // The kept triangles were made for the test applied: drawn first only when it changes.
        if (sAlphaKnown && sFunc == sAppliedFunc && sRef == sAppliedRef && sHigh == sAppliedHigh) {
            return;
        }
        drawBatchFor(FLUSH_ALPHA);
        sAlphaHigh = sHigh;
        sAppliedFunc = sFunc, sAppliedRef = sRef, sAppliedHigh = sHigh;
        sAlphaKnown = true;
        TDDraw::setDirectAlphaTest(sFunc, sRef);
    }

    void takeSides();  // "A display list's quad wholly off screen"

    void beginDraw() {
        sShapeStateKnown = sAlphaKnown = false;
        takeSides();
        sTicksWhole += sSessionEnd - sSessionStart;
        sSessionStart = sSessionEnd = hostGetTick();
    }

    void setShapeState(u8 equation, u8 source, u8 destination, bool zEnable, u8 zTest, bool zUpdate) {
        const u8 state[6] = {equation, source, destination, zEnable, zTest, zUpdate};
        if (sShapeStateKnown && memcmp(state, sShapeState, sizeof(state)) == 0) {
            return;
        }
        drawBatchFor(FLUSH_SHAPE);
        memcpy(sShapeState, state, sizeof(state));
        sShapeStateKnown = true;
        TDDraw::setDirectBlendState(equation, source, destination);
        TDDraw::setDirectDepthMode(zEnable, zTest, zUpdate);
    }

    void takeStats(u32& batches, u32& quads, u32& culled) {
        batches = sStatBatches, quads = sStatQuads, culled = sStatCulled;
        sStatBatches = sStatQuads = sStatCulled = 0;
    }

    void logFlushReasons() {
        hostLog("Particle draws by reason: full %lu, textures %lu, arrays %lu, second texture %lu, indirect %lu, env %lu, modes %lu, "
                "alpha test %lu, blend/depth %lu, end %lu\n",
                static_cast< unsigned long >(sFlushReasons[FLUSH_FULL]), static_cast< unsigned long >(sFlushReasons[FLUSH_TEXTURE]),
                static_cast< unsigned long >(sFlushReasons[FLUSH_ARRAYS]), static_cast< unsigned long >(sFlushReasons[FLUSH_EXTEX]),
                static_cast< unsigned long >(sFlushReasons[FLUSH_INDIRECT]), static_cast< unsigned long >(sFlushReasons[FLUSH_ENV]),
                static_cast< unsigned long >(sFlushReasons[FLUSH_MODES]), static_cast< unsigned long >(sFlushReasons[FLUSH_ALPHA]),
                static_cast< unsigned long >(sFlushReasons[FLUSH_SHAPE]), static_cast< unsigned long >(sFlushReasons[FLUSH_END]));
        memset(sFlushReasons, 0, sizeof(sFlushReasons));
        sTicksWhole += sSessionEnd - sSessionStart;
        sSessionStart = sSessionEnd;
        const u64 ms = hostGetTickFrequency() / 1000;
        hostLog("Particle draw CPU ms: whole %lu, vertices %lu, batches %lu, JPA code %lu\n", static_cast< unsigned long >(sTicksWhole / ms),
                static_cast< unsigned long >(sTicksVertices / ms), static_cast< unsigned long >(sTicksBatches / ms),
                static_cast< unsigned long >((sTicksWhole - sTicksVertices - sTicksBatches) / ms));
        const u64 texDraw = sTicksBatches - sTicksSetup - sTicksHost;
        hostLog("Particle batch CPU ms: setup %lu, TDDraw %lu, host clip and copy %lu, host record %lu; host draws %lu, rippled batches %lu\n",
                static_cast< unsigned long >(sTicksSetup / ms), static_cast< unsigned long >(texDraw / ms),
                static_cast< unsigned long >((sTicksHost - sTicksRecord) / ms), static_cast< unsigned long >(sTicksRecord / ms),
                static_cast< unsigned long >(sStatHostDraws), static_cast< unsigned long >(sStatRippled));
        sTicksWhole = sTicksVertices = sTicksBatches = 0;
        sTicksSetup = sTicksHost = sTicksRecord = 0;
        sStatHostDraws = sStatRippled = 0;
    }

    void setPointSize(f32 sixths) {
        sPointSize = sixths;
    }

    void setLineWidth(f32 sixths) {
        sLineWidth = sixths;
    }

    // ##############################################################################################
    // # Display lists and immediate vertices                                                       #
    // #                                                                                            #
    // # JPA's display lists of quads are read here, since GX never runs them on the 3DS; begin,    #
    // # vertex and end take the vertices the JPA code sends one by one, as GXBegin, GXPosition and #
    // # GXEnd would.                                                                               #
    // ##############################################################################################
    // ##############################################################################################
    // # A display list's quad wholly off screen                                                    #
    // #                                                                                            #
    // # A billboard's display list makes one quad around the position matrix's origin. When the    #
    // # sphere holding its corners lies beyond one side of the screen, all four corners are beyond #
    // # that side, so quad would drop it: the list is skipped before its vertices are made. The    #
    // # sides are the clip-space planes w - x, w + x, w - y and w + y as functions of the          #
    // # view-space position, taken from the projection once per particle draw (beginDraw). The     #
    // # title screen made about 2500 such quads a drawn frame (log of CIA 0.25.8).                 #
    // ##############################################################################################
    // The four sides: view-space coefficients x, y, z, the constant, and the length of (x, y, z).
    f32 sSides[4][5];

    void takeSides() {
        HostGfxVertex o, e[3];
        const TVec3f origin(0.0f, 0.0f, 0.0f), axes[3] = {TVec3f(1.0f, 0.0f, 0.0f), TVec3f(0.0f, 1.0f, 0.0f), TVec3f(0.0f, 0.0f, 1.0f)};
        TDDraw::particleVertexToClip(origin, o, 0);
        for (u32 k = 0; k < 3; k++) {
            TDDraw::particleVertexToClip(axes[k], e[k], 0);
        }
        for (u32 p = 0; p < 4; p++) {
            const f32 sign = (p & 1) ? 1.0f : -1.0f;  // w - x, w + x, w - y, w + y
            f32 length = 0.0f;
            for (u32 k = 0; k < 3; k++) {
                const f32 dw = e[k].w - o.w, dc = p < 2 ? e[k].x - o.x : e[k].y - o.y;
                sSides[p][k] = dw + sign * dc;
                length += sSides[p][k] * sSides[p][k];
            }
            sSides[p][3] = o.w + sign * (p < 2 ? o.x : o.y);
            sSides[p][4] = sqrtf(length);
        }
    }

    // Whether a sphere around (x, y, z) in view space lies wholly beyond one side.
    bool sphereOffScreen(f32 x, f32 y, f32 z, f32 radius) {
        for (u32 p = 0; p < 4; p++) {
            const f32* s = sSides[p];
            if (s[0] * x + s[1] * y + s[2] * z + s[3] < -radius * s[4]) {
                return true;
            }
        }
        return false;
    }

    void callDisplayList(const u8* pList) {
        if (sPositions == nullptr || sTexCoords == nullptr) {
            return;
        }
        // GX_QUADS (0x80, vertex format 0), a big-endian vertex count, then per vertex the
        // position and coordinate indices (GX_INDEX8: GX_S8 positions, GX_S8 coordinates).
        const u64 start = hostGetTick();
        const u64 batches = sTicksBatches;
        // How far the matrix stretches a position at most (the 3x3 part's Frobenius norm).
        f32 stretch = 0.0f;
        for (u32 r = 0; r < 3; r++) {
            stretch += sPosMtx[r][0] * sPosMtx[r][0] + sPosMtx[r][1] * sPosMtx[r][1] + sPosMtx[r][2] * sPosMtx[r][2];
        }
        stretch = sqrtf(stretch);
        u32 i = 0;
        while (i + 3 <= 32 && pList[i] == 0x80) {
            const u32 count = (static_cast< u32 >(pList[i + 1]) << 8) | pList[i + 2];
            i += 3;
            // Wholly off screen ("A display list's quad wholly off screen"): skipped, counted as
            // quad counts its own.
            s32 farthest = 0;
            u32 last = i;
            for (u32 k = 0; k < count && last + 2 <= 32; k++, last += 2) {
                const s8* p = reinterpret_cast< const s8* >(sPositions + pList[last] * 3);
                const s32 square = p[0] * p[0] + p[1] * p[1] + p[2] * p[2];
                farthest = square > farthest ? square : farthest;
            }
            if (count % 4 == 0 && sphereOffScreen(sPosMtx[0][3], sPosMtx[1][3], sPosMtx[2][3], sqrtf(static_cast< f32 >(farthest)) * stretch)) {
                sStatCulled += count / 4;
                i = last;
                continue;
            }
            begin(GX_QUADS);
            for (u32 k = 0; k < count && i + 2 <= 32; k++, i += 2) {
                const s8* p = reinterpret_cast< const s8* >(sPositions + pList[i] * 3);
                const s8* c = reinterpret_cast< const s8* >(sTexCoords + pList[i + 1] * 2);
                vertex(p[0], p[1], p[2], c[0], c[1]);
            }
            end();
        }
        // A batch drawn in between counts as batches only.
        sTicksVertices += hostGetTick() - start - (sTicksBatches - batches);
    }

    void begin(GXPrimitive primitive) {
        sPrimitive = primitive;
        sPendingCount = 0;
        sStripCount = 0;
    }

    void vertex(f32 x, f32 y, f32 z, f32 s, f32 t) {
        add(makeVertex(x, y, z, s, t));
    }

    void end() {
        sPendingCount = 0;
        sStripCount = 0;
    }

    void flush() {
        drawBatchFor(FLUSH_END);
        sSessionEnd = hostGetTick();
    }
}  // namespace JPA3DS
