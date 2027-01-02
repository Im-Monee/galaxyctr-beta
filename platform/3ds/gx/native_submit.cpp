// ##############################################################################################
// # Submitting native draws, and the renderer's frame end                                      #
// #                                                                                            #
// # A native draw (gx_state.h, from native.cpp) becomes the shader's transform here: the       #
// # lighting channels and lights of the J3D material, the texture coordinate generations, the  #
// # model's position matrices and the camera projection, then it goes to the GPU through       #
// # host.h (shaders/gx.v.pica does the per-vertex work). No GX register is read: the GX        #
// # command interpreter is not part of the 3DS build (DETAILS.md, section 5).                  #
// #                                                                                            #
// # The second half of the file is the 3DS renderer's frame end (rvl3DSEndFrame, called from   #
// # MainLoopFramework::endRender): the counters and timings of the log.                        #
// ##############################################################################################
#include "gx_internal.h"
#include "gx_state.h"
#include "host.h"
#include "GXDelta3DS.hpp"
#include "GXToCitro3D.hpp"
#include "JPADraw3DS.hpp"
#include <Game/Map/LightDataHolder.hpp>
#include <Game/Util/CameraUtil.hpp>

#include <stddef.h>
#include <string.h>

RvlGXProfile gGXProfile;
bool gGXProfileNow;

namespace {

    // ##############################################################################################
    // # Lighting channels                                                                          #
    // #                                                                                            #
    // # GX lights a vertex in up to two colour channels, each with its material and ambient colour #
    // # (from a register or from the vertex) and a set of up to 8 lights. planChannel reads the    #
    // # channel's control word; setLightList gathers its lights from the actor's light info        #
    // # (ActorLightCtrl) in the form the shader takes. The shader holds 6 lights: a draw needing   #
    // # more is refused.                                                                           #
    // ##############################################################################################
    // One light of a lighting channel, as the shader takes it.
    struct LightTerm {
        f32 pos[3], dir[3];
        f32 angular[3], distance[3];  // attenuation coefficients
        f32 color[4];                 // 0..255
    };

    struct LightList {
        u32 count;
        u32 diffuse;
        bool attn;
        LightTerm lights[8];
    };

    // One lighting channel: material and ambient sources, the lights.
    struct ChannelPlan {
        bool colorLit, alphaLit;
        bool colorFromVertex, alphaFromVertex;        // material from the vertex colour
        bool ambColorFromVertex, ambAlphaFromVertex;  // ambient from the vertex colour
        u8 material[4], ambient[4];
        LightList colorLights, alphaLights;
    };

    // Lights the shader holds (five uniform rows each).
    const u32 kGpuLightSlots = 6;
    const f32 kTexIdentity[3][4] = {{1, 0, 0, 0}, {0, 1, 0, 0}, {0, 0, 1, 0}};

    void unpackColor(u32 rgba, u8* out) {
        out[0] = rgba >> 24;
        out[1] = rgba >> 16;
        out[2] = rgba >> 8;
        out[3] = rgba;
    }

    void setVec4(f32* out, f32 x, f32 y, f32 z, f32 w) {
        out[0] = x;
        out[1] = y;
        out[2] = z;
        out[3] = w;
    }

    // The channel of XF channel control words (0x100E-0x1011 layout), without lights.
    void planChannel(u32 colorCtrl, u32 alphaCtrl, const u8* material, const u8* ambient, ChannelPlan& p) {
        p.colorLit = (colorCtrl >> 1) & 1;
        p.alphaLit = (alphaCtrl >> 1) & 1;
        p.colorFromVertex = colorCtrl & 1;
        p.alphaFromVertex = alphaCtrl & 1;
        p.ambColorFromVertex = (colorCtrl >> 6) & 1;
        p.ambAlphaFromVertex = (alphaCtrl >> 6) & 1;
        for (u32 i = 0; i < 4; i++) {
            p.material[i] = material[i];
            p.ambient[i] = ambient[i];
        }
        p.colorLights.count = p.alphaLights.count = 0;
    }

    // The lights of an ActorLightInfo the control word enables (lights 0 and 1, and light 2's
    // alpha), in view space (view: the camera's view matrix), and GX_LIGHT4, the point light
    // (rvlNativePointLight, or null), with its distance attenuation. On the render worker: the
    // native job's copies (NativeJob).
    void setLightList(LightList& list, u32 control, const ActorLightInfo& info, bool alpha, const f32 (*view)[4],
                      const RvlNativePointLight* point) {
        // Only the lights used are cleared: the whole list is about 0.5 KB, twice a draw.
        list.count = 0;
        const u32 mask = ((control >> 2) & 0xF) | (((control >> 11) & 0xF) << 4);
        list.diffuse = (control >> 7) & 3;
        list.attn = true;
        for (u32 id = 0; id < 3; id++) {
            if ((mask & (1u << id)) == 0) {
                continue;
            }
            LightTerm& light = list.lights[list.count++];
            memset(&light, 0, sizeof(light));
            light.angular[0] = light.distance[0] = 1.0f;
            if (id < 2) {
                const LightInfo& source = id == 0 ? info.mInfo0 : info.mInfo1;
                const f32 p[3] = {source.mPos.x, source.mPos.y, source.mPos.z};
                for (u32 r = 0; r < 3; r++) {
                    light.pos[r] = source.mIsFollowCamera ? p[r] : view[r][0] * p[0] + view[r][1] * p[1] + view[r][2] * p[2] + view[r][3];
                }
                const u8* color = reinterpret_cast< const u8* >(&source.mColor);
                for (u32 c = 0; c < 4; c++) {
                    light.color[c] = color[c];
                }
            } else if (alpha) {
                light.color[3] = info.mAlpha2;
            }
        }
        if ((mask & (1u << 4)) != 0 && point != nullptr) {
            LightTerm& light = list.lights[list.count++];
            memset(&light, 0, sizeof(light));
            light.angular[0] = 1.0f;  // GX_SP_OFF
            for (u32 c = 0; c < 3; c++) {
                light.pos[c] = point->pos[c];
                light.distance[c] = point->k[c];
            }
            for (u32 c = 0; c < 4; c++) {
                light.color[c] = point->color[c];
            }
        }
    }

    // The lights setLightList gathers for a control word, counted without gathering them.
    u32 countLights(u32 control, const RvlNativePointLight* point) {
        const u32 mask = ((control >> 2) & 0xF) | (((control >> 11) & 0xF) << 4);
        return (mask & 1) + ((mask >> 1) & 1) + ((mask >> 2) & 1) + ((mask & (1u << 4)) != 0 && point != nullptr ? 1 : 0);
    }

    // rvlNativeSetViewport: a projection already folded with its viewport, and a scissor.

    // ##############################################################################################
    // # Projection and transform                                                                   #
    // #                                                                                            #
    // # The view-to-clip matrix (the camera's, or a viewport's, rvlNativeSetViewport) turned for   #
    // # the top screen's sideways frame buffer, then everything else of HostGfxTransform: the      #
    // # palette of position matrices, the texture matrices, colours and lights.                    #
    // ##############################################################################################
    bool sViewportSet;
    f32 sViewportProjection[4][4];
    u16 sViewportScissor[4];  // x0, y0, x1, y1

    // View space to the 3DS clip space: the camera projection (or rvlNativeSetViewport's), turned
    // for the top screen's portrait frame buffer (rows y, -x, z, w). It was made again 242 times a
    // loop and copied into every job. Now it is made when the projection changes, a few times a
    // picture, and the jobs point at it. A record is made again once the last job that has it has
    // run (sClipJobs).
    const u32 kClips = 16;
    f32 sClips[kClips][4][4];
    unsigned long sClipJobs[kClips];
    f32 sClipSource[4][4];
    u32 sClip, sClipSerial;
    bool sClipMade;

    const f32 (*viewToClip())[4] {
        const f32(*projection)[4] = sViewportSet ? sViewportProjection : *MR::getCameraProjectionMtx().toCMtx44();
        if (sClipMade && memcmp(sClipSource, projection, sizeof(sClipSource)) == 0) {
            return sClips[sClip];
        }
        memcpy(sClipSource, projection, sizeof(sClipSource));
        sClipMade = true;
        sClipSerial++;
        sClip = (sClip + 1) % kClips;
        hostGfxWaitForJob(sClipJobs[sClip]);
        sClipJobs[sClip] = 0;
        f32(*clip)[4] = sClips[sClip];
        for (u32 k = 0; k < 4; k++) {
            clip[0][k] = projection[1][k];
            clip[1][k] = -projection[0][k];
            clip[2][k] = projection[2][k];
            clip[3][k] = projection[3][k];
        }
        return clip;
    }

    // Fills t but its view-to-clip matrix and palette; false when the shader cannot hold the lights.
    bool buildTransform(const RvlNativeDraw& d, const ChannelPlan& c, HostGfxTransform& t) {
        if (c.colorLights.count + c.alphaLights.count > kGpuLightSlots) {
            gGXProfile.cpuLights++;
            return false;
        }

        const bool isBent = d.distort == RVL_DISTORT_MEAN && d.lens != 0.0f;
        t.unitCount = static_cast< u8 >(d.unitCount < 3 ? d.unitCount : 3);
        t.finalMask = 0;
        for (u32 u = 0; u < 3; u++) {
            f32(*m)[4] = &t.texmtx[u * 3];
            f32(*fin)[4] = &t.texfinal[u * 2];
            t.view[u] = 0;
            t.divide[u] = 0;
            t.vtxmtx[u] = 0;
            t.srtg[u] = 0.0f;
            if (u >= d.unitCount) {
                continue;  // its rows keep an earlier draw's values, and nothing reads them
            }

            const RvlNativeTexGen& g = d.gen[u];
            // GX_TG_SRTG: the lit colour's red and green, of the channel this pass rasterizes (the
            // shader has no other); its matrix rows stay zero below.
            t.srtg[u] = g.srtg >= 0 && static_cast< u32 >(g.srtg) == d.rasChannel ? 1.0f : 0.0f;
            // A deferred J3D texture matrix was applied while decoding the vertices: identity.
            const bool generated = g.direct || g.generated;
            const bool stq = !g.direct && g.stq;
            if ((d.ownUnits >> u & 1) != 0) {
                // The shader adds row 2's result to what it has of the vertex's own third row,
                // times row 0's x: nothing, there are 2.
                t.vtxmtx[u] = 1;
                setVec4(m[0], 0.0f, 0.0f, 0.0f, 0.0f);
                setVec4(m[1], 0.0f, 0.0f, 0.0f, 0.0f);
                setVec4(m[2], 0.0f, 0.0f, 0.0f, 1.0f);
            }
            const f32* x = g.direct ? &kTexIdentity[0][0] : g.matrix;
            if (g.view != 0 && !g.direct) {
                t.view[u] = 1;
                t.vtxmtx[u] = g.view == RvlNativeTexGen::VIEW_POSITION;
            }
            if (t.vtxmtx[u] && !t.view[u]) {
                if (stq) {  // the facets of a crystal (rvlNativeMoveFacets), copies have none
                    setVec4(m[2], x[8], x[9], x[10], x[11]);
                    t.divide[u] = 1;
                }
            } else if (generated) {
                setVec4(m[0], x[0], x[1], x[2], x[3]);
                setVec4(m[1], x[4], x[5], x[6], x[7]);
                if (stq) {
                    setVec4(m[2], x[8], x[9], x[10], x[11]);
                } else {
                    setVec4(m[2], 0.0f, 0.0f, 0.0f, 1.0f);
                }
                t.divide[u] = stq;
            } else {
                setVec4(m[0], 0.0f, 0.0f, 0.0f, 0.0f);
                setVec4(m[1], 0.0f, 0.0f, 0.0f, 0.0f);
                setVec4(m[2], 0.0f, 0.0f, 0.0f, 1.0f);
            }
            const bool captured = (d.captureMask & (1 << u)) != 0;
            f32 side = 0.0f;
            bool displaced = false;
            if (d.distort == RVL_DISTORT_ONE_DRAW && u < 2) {
                side = u == 0 ? -0.5f : 0.5f;
                displaced = true;
            } else if (d.distort != RVL_DISTORT_NONE && d.distort != RVL_DISTORT_ONE_DRAW && (d.distortUnits & (1 << u))) {
                side = d.distort == RVL_DISTORT_MEAN ? 0.0f : static_cast< f32 >(d.distortDraw) - 0.5f * static_cast< f32 >(d.distortSamples - 1);
                displaced = true;
            }
            if (!captured && !displaced) {
                continue;  // s and t as they are
            }
            t.finalMask |= 1 << u;
            if (captured) {
                // A screen capture is stored on its side (rvl3DSMapJUTTextureCoord).
                const f32* k = d.captureMap[u];
                setVec4(fin[0], 0.0f, k[1], k[0], 0.0f);
                setVec4(fin[1], k[3], 0.0f, k[2], 0.0f);
            } else {
                setVec4(fin[0], 1.0f, 0.0f, 0.0f, 0.0f);
                setVec4(fin[1], 0.0f, 1.0f, 0.0f, 0.0f);
            }
            if (displaced) {
                const u32 at = d.distort == RVL_DISTORT_ONE_DRAW ? 0 : u;
                f32 ds = d.distortMean[at][0] + side * d.distortStep[at][0];
                f32 dt = d.distortMean[at][1] + side * d.distortStep[at][1];
                if (isBent) {  // the vertices' colours add from 0 to lens
                    t.srtg[u] = d.lens;
                    ds = dt = -d.lens * 128.0f / 255.0f;
                }
                if (captured) {
                    fin[0][2] += d.captureMap[u][1] * dt;
                    fin[1][2] += d.captureMap[u][3] * ds;
                } else {
                    fin[0][2] += ds;
                    fin[1][2] += dt;
                }
            }
        }

        // Lighting: colours in 0..1, sources chosen with masks.
        const f32 k255 = 1.0f / 255.0f;
        setVec4(t.material, c.material[0] * k255, c.material[1] * k255, c.material[2] * k255, c.material[3] * k255);
        setVec4(t.ambient, c.ambient[0] * k255, c.ambient[1] * k255, c.ambient[2] * k255, c.ambient[3] * k255);
        f32 mc = c.colorFromVertex ? 1.0f : 0.0f, ma = c.alphaFromVertex ? 1.0f : 0.0f;
        setVec4(t.maskmat, mc, mc, mc, ma);
        mc = c.ambColorFromVertex ? 1.0f : 0.0f, ma = c.ambAlphaFromVertex ? 1.0f : 0.0f;
        setVec4(t.maskamb, mc, mc, mc, ma);
        mc = c.colorLit ? 1.0f : 0.0f, ma = c.alphaLit ? 1.0f : 0.0f;
        setVec4(t.masklit, mc, mc, mc, ma);
        if (isBent) {  // red and green are the lens', and these materials read no colour
            setVec4(t.maskmat, 1.0f, 1.0f, 1.0f, t.maskmat[3]);
            setVec4(t.masklit, 0.0f, 0.0f, 0.0f, t.masklit[3]);
        }
        t.lit = c.colorLit || c.alphaLit;

        // Each light of each list takes a slot: position, direction (w: 1 - k), angular
        // attenuation (w: lowest diffuse factor), distance attenuation (w: k), colour. The
        // diffuse factor is max(n.l * k + 1 - k, lowest).
        u32 slot = 0;
        for (u32 list = 0; list < 2; list++) {
            const LightList& lights = list == 0 ? c.colorLights : c.alphaLights;
            f32 k = lights.diffuse != 0 ? 1.0f : 0.0f;
            f32 lowest = lights.diffuse == 2 ? 0.0f : -1e10f;
            for (u32 i = 0; i < lights.count; i++, slot++) {
                const LightTerm& l = lights.lights[i];
                f32(*s)[4] = &t.lights[slot * 5];
                setVec4(s[0], l.pos[0], l.pos[1], l.pos[2], 0.0f);
                setVec4(s[1], l.dir[0], l.dir[1], l.dir[2], 1.0f - k);
                if (lights.attn) {
                    setVec4(s[2], l.angular[0], l.angular[1], l.angular[2], lowest);
                    setVec4(s[3], l.distance[0], l.distance[1], l.distance[2], k);
                } else {
                    setVec4(s[2], 1.0f, 0.0f, 0.0f, lowest);
                    setVec4(s[3], 1.0f, 0.0f, 0.0f, k);
                }
                if (list == 0) {
                    setVec4(s[4], l.color[0] * k255, l.color[1] * k255, l.color[2] * k255, 0.0f);
                } else {
                    setVec4(s[4], 0.0f, 0.0f, 0.0f, l.color[3] * k255);
                }
            }
        }
        t.lightCount = static_cast< u8 >(slot);
        return true;
    }

    // ##############################################################################################
    // # Indirect texturing stages                                                                  #
    // #                                                                                            #
    // # The combiner stages that blend the samples of an approximated indirect texture             #
    // # (RvlDistortion, gx_state.h), in one draw or in two.                                        #
    // ##############################################################################################
    // A displaced sample as a blend of two samples (RvlDistortion), the distortion texture's value
    // choosing between them. The material's own stages then take the result in place of its
    // texture, from the previous stage when only the first reads it, else from the combiner buffer
    // (setupDistortion checked them).
    void addDistortionStages(HostGfxState& st, const RvlNativeDraw& d) {
        const u32 kTexture0 = 3, kTexture1 = 4, kTexture2 = 5, kBuffer = 0x0D, kConstant = 0x0E, kPrevious = 0x0F;
        if (st.stageCount + 2 > HOST_GFX_STAGES) {
            return;
        }
        bool laterReads = false;
        for (u32 i = 1; i < st.stageCount; i++) {
            for (u32 k = 0; k < 3; k++) {
                laterReads |= st.stages[i].colorSrc[k] == kTexture0 || st.stages[i].alphaSrc[k] == kTexture0;
            }
        }
        const u32 result = laterReads ? kBuffer : kPrevious;
        for (u32 i = st.stageCount; i-- > 0;) {
            st.stages[i + 2] = st.stages[i];
            HostGfxStage& moved = st.stages[i + 2];
            for (u32 k = 0; k < 3; k++) {
                moved.colorSrc[k] = moved.colorSrc[k] == kTexture0 ? result : moved.colorSrc[k];
                moved.alphaSrc[k] = moved.alphaSrc[k] == kTexture0 ? result : moved.alphaSrc[k];
            }
        }
        if (laterReads) {
            st.bufferUpdateRgb = st.bufferUpdateAlpha = 1 << 1;
        }
        memset(&st.stages[0], 0, sizeof(st.stages[0]) * 2);
        HostGfxStage& choice = st.stages[0];
        choice.colorSrc[0] = kTexture2;
        choice.colorSrc[1] = kConstant;
        choice.colorFunc = 5;   // GPU_SUBTRACT
        choice.colorScale = d.distortScale;
        choice.constant = d.distortLow * 0x01010101u;
        HostGfxStage& blend = st.stages[1];
        blend.colorSrc[0] = kTexture1;
        blend.colorSrc[1] = kTexture0;
        blend.colorSrc[2] = kPrevious;
        blend.colorFunc = 4;  // GPU_INTERPOLATE
        blend.alphaSrc[0] = kTexture0;
        st.stageCount += 2;
    }

    // A next draw of RVL_DISTORT_TWO_DRAWS: over the pixels of the draw before, by the same choice as
    // addDistortionStages for that pair of samples, so that the result is their blend. The material replaces what
    // is behind it, so nothing reads its alpha: the last stage's alpha becomes the choice, with the
    // constant's alpha (setupDistortion checked that its colour does not read that).
    void setSecondDistortionDraw(HostGfxState& st, const RvlNativeDraw& d) {
        HostGfxStage& last = st.stages[st.stageCount - 1];
        last.alphaSrc[0] = 5;     // GPU_TEXTURE2
        last.alphaOp[0] = 2;      // GPU_TEVOP_A_SRC_R
        last.alphaSrc[1] = 0x0E;  // GPU_CONSTANT
        last.alphaOp[1] = 0;      // GPU_TEVOP_A_SRC_ALPHA
        last.alphaFunc = 5;       // GPU_SUBTRACT
        last.alphaScale = d.distortScale;
        const u32 low = d.distortLow + (d.distortDraw - 1) * 255 / (1u << d.distortScale);
        last.constant = (last.constant & 0x00FFFFFFu) | (low << 24);
        int logic;
        GXToCitro3D::blendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_SET, st.blendEquation, st.blendSrc, st.blendDst, logic);
        st.alphaTestFunc = 1;  // GPU_ALWAYS
        st.alphaRef = 0;
        st.depthFunc = 2;      // GPU_EQUAL
        st.writeMask = GXToCitro3D::WRITE_RGB;
    }

    // A draw of RVL_DISTORT_MASKED_DRAWS: a last stage multiplies the alpha by the distortion texture,
    // 0 or 1, or by what is left of it for the first draw.
    void addDistortionMask(HostGfxState& st, const RvlNativeDraw& d) {
        HostGfxStage& mask = st.stages[st.stageCount++];
        memset(&mask, 0, sizeof(mask));
        mask.colorSrc[0] = mask.alphaSrc[0] = 0x0F;     // GPU_PREVIOUS
        mask.alphaSrc[1] = 5;                           // GPU_TEXTURE2
        mask.alphaOp[1] = d.distortDraw != 0 ? 2 : 3;   // GPU_TEVOP_A_SRC_R, GPU_TEVOP_A_ONE_MINUS_SRC_R
        mask.alphaFunc = 1;                             // GPU_MODULATE
    }

    HostGfxState sState;
    // ##########################################################################################
    // # A projected coordinate moved to unit 0                                                 #
    // #                                                                                        #
    // # Only the PICA's unit 0 divides s/q, t/q per pixel; on units 1 and 2 the shader divides  #
    // # at the vertex, and native_clip.cpp cuts the triangles into a grid so that the result    #
    // # stays close. That cost up to 14 ms a drawn frame with Rosalina near the camera (her     #
    // # hair's reflection, RosettaHairMat_v: coordinate 1 from the normal, 3x4; CIA 0.22.2). A  #
    // # draw whose unit 0 is not projected swaps the two units instead: the vertex inputs (the  #
    // # loader's attribute order, gfx.c bindWindow), the coordinate matrices and flags, the     #
    // # textures and the combiners' texture sources. The GPU then divides per pixel, as GX     #
    // # does, and nothing is cut. With two projected units the one from the position moves.   #
    // ##########################################################################################
    const u8 kSourceTexture0 = 3;  // GPU_TEXTURE0; units 1 and 2 follow it
    u32 sSwappedDraws;

    template < typename T >
    void swapItems(T* a, T* b, u32 count) {
        for (u32 i = 0; i < count; i++) {
            T k = a[i];
            a[i] = b[i];
            b[i] = k;
        }
    }

    void swapProjectedUnit(const RvlNativeDraw& d, HostGfxTransform& t, HostGfxState& st) {
        t.inputSwap = 0;
        // A screen capture may move too: its rows are in texfinal, which moves with the unit, and
        // unit 0 applies them to (s, t, q), so they stay right after the per-pixel divide. All of
        // Rosalina's projections from the position are the capture her dissolve fades to (CIA
        // 0.22.4: refused here, her ~500 draws every 100 loops were still subdivided).
        // An approximated indirect texture as one mean offset (RVL_DISTORT_MEAN) may move too: the
        // offset is in texfinal, which moves with the unit. The black hole's ring (BlackHole.arc,
        // BKMat) samples WaterRingEnvRef at its screen position (texmtx 1, mode 9) on unit 1 next
        // to an indirect texture; divided at the vertices only, the landscape's green patches slid
        // along the ring as the camera moved (owner's report and Wii reference, 24 Nov 2026).
        // So may each sample's own draw (RVL_DISTORT_TWO_DRAWS), whose choice of a sample is a stage
        // like the others: Bowser's Dark Matter Plant's sky (KoopaVS2Sky.arc) had an edge along
        // the horizon, where a ring of its sphere ends. With both samples in 1 draw they are units
        // 0 and 1 and stay where they are.
        if (t.divide[0] || (t.vtxmtx[0] && !t.view[0]) || d.distort == RVL_DISTORT_ONE_DRAW) {
            return;
        }
        u32 unit = 0, projected = 0;
        for (u32 u = 1; u < 3; u++) {
            if (t.divide[u] && (t.view[u] || !t.vtxmtx[u])) {
                projected++;
                unit = u;
            }
        }
        if (projected == 2) {
            // Two projected units (Rosalina's hair, crown and wand: an environment map from the
            // normal on unit 1, a projection from the position on unit 2). The one from the
            // position goes to unit 0: its q is the depth, which changes along the whole model;
            // the normal's changes little between neighbouring vertices, and the grid cuts little
            // of it.
            unit = 0;
            for (u32 u = 1; u < 3 && unit == 0; u++) {
                if (d.gen[u].row == 0) {
                    unit = u;
                }
            }
        }
        if (unit == 0) {
            return;
        }
        swapItems(t.texmtx[0], t.texmtx[unit * 3], 12);
        const u32 both = t.finalMask & (1u | 1u << unit);
        if (both != 0) {
            swapItems(t.texfinal[0], t.texfinal[unit * 2], 8);
            t.finalMask = static_cast< u8 >((t.finalMask & ~(1u | 1u << unit)) |
                                            (both & 1u) << unit | both >> unit);
        }
        swapItems(&t.view[0], &t.view[unit], 1);
        swapItems(&t.divide[0], &t.divide[unit], 1);
        swapItems(&t.vtxmtx[0], &t.vtxmtx[unit], 1);
        swapItems(&t.srtg[0], &t.srtg[unit], 1);
        swapItems(&st.textures[0], &st.textures[unit], 1);
        const u8 a = kSourceTexture0, b = static_cast< u8 >(kSourceTexture0 + unit);
        for (u32 s = 0; s < st.stageCount && s < HOST_GFX_STAGES; s++) {
            for (u32 k = 0; k < 3; k++) {
                u8& c = st.stages[s].colorSrc[k];
                c = c == a ? b : c == b ? a : c;
                u8& al = st.stages[s].alphaSrc[k];
                al = al == a ? b : al == b ? a : al;
            }
        }
        t.inputSwap = static_cast< u8 >(unit);
        sSwappedDraws++;
    }

    // The render worker's (runJob): the transform being built and the last one, which trade
    // places when they differ (a copy is 1.5 KB a draw), and the last one's version.
    HostGfxTransform sTransforms[2];
    u32 sBuiltTransform;
    bool sPreviousTransformValid;
    u32 sPreviousTransformVersion;
    u32 sSerial = 0x80000000u;  // transform versions
    // Native draws sent, counted by the render worker only; core 0 takes differences
    // (rvl3DSEndFrame).
    volatile u32 sDrawsSent;
    u32 sFrameDrawsMark, sLogDrawsMark, sFrameDraws;
    u64 sVisibilityTicks;  // rvlNativeClipNeeded, since the last log
    // rvlNativeDrawSubmit's copies (core 0) and, on the worker, the lights and transform, since
    // the last log.
    u64 sPrepareTicks, sBuildTicks;
    // Also on core 0, since the last log: the sound mixed from rvlNativeDrawSubmit (its
    // rvlPollAudioInterrupts), the waits for a free job slot, and the hand over itself. Split out
    // for the CIA 0.25.5 log, where the hand over cost about 15 us a draw with its copies at 7.
    u64 sAudioPollTicks, sSlotWaitTicks, sHandoverTicks;
    // The parts of runJob after the visibility test, and the way each draw went to the GPU
    // (profile=1): every draw cost about the same on an Old 3DS whatever its size (CIA 0.25.30).
    u64 sLightTicks, sMatrixTicks, sCompareTicks;
    enum { PATH_CPU_CLIP, PATH_SUBDIVIDE, PATH_CELLS, PATH_WHOLE, PATH_COUNT };
    u64 sPathTicks[PATH_COUNT];
    u32 sPathCalls[PATH_COUNT];

    // The rows gfx.c uploadTransform sends are equal, and everything else: the palette rows the
    // vertices use, the rows of the units there are and five rows a light, not the whole 1.4 KB.
    // The Old 3DS has no L2 cache (3dbrew, Memory layout), and this compare took about 50 ms of
    // a festival block (CIA 0.25.34).
    bool sameTransform(const HostGfxTransform& a, const HostGfxTransform& b) {
        typedef HostGfxTransform T;
        const u8* pa = reinterpret_cast< const u8* >(&a);
        const u8* pb = reinterpret_cast< const u8* >(&b);
        if (a.paletteRows != b.paletteRows || a.lightCount != b.lightCount ||
            a.unitCount != b.unitCount || a.finalMask != b.finalMask) {
            return false;
        }
        const u32 paletteRows = a.paletteRows != 0 && a.paletteRows < 30 ? a.paletteRows : 30;
        // The palette first: two models differ there at once, and share the view-to-clip matrix.
        if (memcmp(a.palette, b.palette, paletteRows * sizeof(a.palette[0])) != 0 ||
            memcmp(a.texmtx, b.texmtx, a.unitCount * 3 * sizeof(a.texmtx[0])) != 0) {
            return false;
        }
        for (u32 u = 0; u < a.unitCount; u++) {
            if ((a.finalMask >> u & 1) != 0 &&
                memcmp(a.texfinal[u * 2], b.texfinal[u * 2], 2 * sizeof(a.texfinal[0])) != 0) {
                return false;
            }
        }
        return memcmp(pa, pb, offsetof(T, palette)) == 0 &&
               memcmp(pa + offsetof(T, material), pb + offsetof(T, material),
                      offsetof(T, lights) - offsetof(T, material)) == 0 &&
               memcmp(a.lights, b.lights, a.lightCount * 5 * sizeof(a.lights[0])) == 0 &&
               memcmp(pa + offsetof(T, lit), pb + offsetof(T, lit),
                      sizeof(T) - offsetof(T, lit)) == 0;
    }

    // ##########################################################################################
    // # A native draw handed over                                                              #
    // #                                                                                        #
    // # The draw and copies of everything it points at that the game changes once              #
    // # rvlNativeDrawSubmit returns: the pixel state (with the distortion stages and the       #
    // # scissor), the position and texture matrices, the bounding spheres, the actor's lights, #
    // # the point light and the camera's view matrix. The view-to-clip matrix (viewToClip), the #
    // # indices, vertices and runs (chunks) stay pointers: these change only when the arena is  #
    // # emptied, at a frame start once the worker is idle, or when the runs grow (native.cpp   #
    // # waits for the worker then). kJobs places, each reused once the job that had it has run #
    // # (hostGfxWaitForJob).                                                                   #
    // ##########################################################################################
    struct NativeJob {
        RvlNativeDraw d;
        HostGfxState state;
        f32 matrices[10][3][4];
        f32 genMatrices[3][12];
        f32 spheres[10][4];
        alignas(ActorLightInfo) u8 actorLight[sizeof(ActorLightInfo)];
        RvlNativePointLight point;
        bool hasPoint;
        f32 view[3][4];
        const f32 (*clip)[4];
    };
    // More than most of a picture's draws (the Comet Observatory has 220 to 290). With 128 the
    // core 0 of an Old 3DS ran 4 of 10 of them itself for lack of places, while the worker had
    // time left in the rest of the loop (CIA 0.25.61).
    const u32 kJobs = 256;
    NativeJob sJobs[kJobs];
    unsigned long sJobNumbers[kJobs];
    u32 sNextJob;
    static_assert(sizeof(TPos3f) == sizeof(f32) * 12, "the camera view matrix is copied as 3x4 floats");

    // ##########################################################################################
    // # Working a draw out, on the render worker                                               #
    // #                                                                                        #
    // # The draw is culled when every slot's bounding sphere is outside the view               #
    // # (native_clip.cpp decides). Otherwise its lighting channel and lights are planned and   #
    // # its transform built; then it is clipped on the CPU when a sphere may reach behind the  #
    // # near plane or past the guard band, subdivided when a projected texture needs it, or    #
    // # sent as it is. A transform equal to the previous draw's keeps its version, so host.h   #
    // # does not compare it again. The draw calls run on the worker at once (gfx.c, native     #
    // # jobs).                                                                                 #
    // ##########################################################################################
    void runJob(void* arg) {
        NativeJob& job = *static_cast< NativeJob* >(arg);
        const RvlNativeDraw& d = job.d;
        u64 start = gGXProfileOn ? hostGetTick() : 0;
        // The view-to-clip matrix and the palette first: draws wholly outside the view (or too
        // small, native_clip.cpp) are dropped before their lights and material are built.
        HostGfxTransform& t = sTransforms[sBuiltTransform];
        const HostGfxTransform& previous = sTransforms[sBuiltTransform ^ 1];
        // Cleared: what neither this function nor buildTransform fills. The palette rows and
        // lights past the draw's own keep an earlier draw's values, and nothing reads them.
        t.srtg[3] = 0.0f;
        memset(&t.lit, 0, sizeof(t) - offsetof(HostGfxTransform, lit));
        memcpy(t.clip, job.clip, sizeof(t.clip));
        const u32 matrices = d.matrixCount < 10 ? d.matrixCount : 10;
        for (u32 m = 0; m < matrices; m++) {
            const f32(*rows)[4] = d.matrices[m];
            for (u32 r = 0; r < 3; r++) {
                setVec4(t.palette[m * 3 + r], rows[r][0], rows[r][1], rows[r][2], rows[r][3]);
            }
        }
        if (matrices == 0) {
            memset(t.palette, 0, 3 * sizeof(t.palette[0]));
        }
        // Only the rows the draw's vertices use are compared and sent (gfx.c uploadTransform).
        t.paletteRows = static_cast< u8 >(matrices != 0 ? matrices * 3 : 3);
        if (d.ownUnits != 0) {
            // No vertex reads the rows between, but they are compared and sent.
            memset(t.palette[t.paletteRows], 0,
                   (d.ownRow - t.paletteRows) * sizeof(t.palette[0]));
            memcpy(t.palette[d.ownRow], d.ownRows, d.ownRowCount * sizeof(t.palette[0]));
            t.paletteRows = static_cast< u8 >(d.ownRow + d.ownRowCount);
        }

        // Draws that may reach behind the camera or far off screen are clipped first
        // (native_clip.cpp): the GPU clips only against near and far, and such triangles stall it.
        // Draws wholly outside the view are not sent at all.
        const int clip = d.inView ? NATIVE_CLIP_NONE : rvlNativeClipNeeded(d, t);
        if (gGXProfileOn) {
            sVisibilityTicks += hostGetTick() - start;
        }
        if (clip == NATIVE_CLIP_CULL) {
            return;
        }

        const u64 buildStart = gGXProfileOn ? hostGetTick() : 0;
        const u32 ch = d.rasChannel & 1;
        u8 material[4], ambient[4];
        unpackColor(d.matColor[ch], material);
        unpackColor(d.ambColor[ch], ambient);
        if (d.actorLight != nullptr && ch == 0 && !d.ownAmbient) {
            memcpy(ambient, &d.actorLight->mColor, sizeof(ambient));
        }
        ChannelPlan c;
        planChannel(d.colorCtrl[ch], d.alphaCtrl[ch], material, ambient, c);
        if (d.actorLight != nullptr) {
            const RvlNativePointLight* point = job.hasPoint ? &job.point : nullptr;
            setLightList(c.colorLights, d.colorCtrl[ch], *d.actorLight, false, job.view, point);
            setLightList(c.alphaLights, d.alphaCtrl[ch], *d.actorLight, true, job.view, point);
        }
        const u64 lightEnd = gGXProfileOn ? hostGetTick() : 0;
        if (gGXProfileOn) {
            sLightTicks += lightEnd - buildStart;
        }
        if (!buildTransform(d, c, t)) {
            return;  // counted by core 0 already (countLights): not reached
        }
        t.nrmpalette = d.normals && t.lit;
        t.nrmcofactor = t.nrmpalette;
        // The CPU clipper reads the vertices' inputs in their own order: only GPU draws swap.
        if (clip != NATIVE_CLIP_CPU) {
            swapProjectedUnit(d, t, job.state);
        }

        const u64 matrixEnd = gGXProfileOn ? hostGetTick() : 0;
        if (gGXProfileOn) {
            sMatrixTicks += matrixEnd - lightEnd;
        }
        u32 version;
        if (sPreviousTransformValid && sameTransform(t, previous)) {
            version = sPreviousTransformVersion;
        } else {
            version = sSerial++;
            sBuiltTransform ^= 1;
            sPreviousTransformVersion = version;
            sPreviousTransformValid = true;
        }
        start = gGXProfileOn ? hostGetTick() : 0;
        if (gGXProfileOn) {
            sBuildTicks += start - buildStart;
            sCompareTicks += start - matrixEnd;
        }
        // Groups of 64 triangles or more: the roof of the house on Good Egg's first planet, a dome
        // and a ring of the Observatory were missing for a picture now and then on a New 3DS XL,
        // with their draws in the list. The pause star did the same until its whole state was sent
        // again (gfx.c beginDraw). With that the roof stays too: over 70 times past the edge of the
        // screen, where it was gone 4 times in one short walk. The ring is too rare to be sure, and
        // the cause is not known.
        if (d.indexCount >= 64 * 3 && !OLD3DS_LIGHT_MODE()) {
            hostGfxSendWholeState();
        }
        bool submitted = false;
        int path = PATH_WHOLE;
        if (clip == NATIVE_CLIP_CPU) {
            path = PATH_CPU_CLIP;
            submitted = rvlNativeClipSubmit(d, &job.state, t, version);
        } else if (rvlNativeSubdivideNeeded(t)) {
            path = PATH_SUBDIVIDE;
            submitted = rvlNativeSubdivideSubmit(d, &job.state, t, version);
        } else if (!OLD3DS_LIGHT_MODE() &&
                   rvlNativeRunCullSubmit(d, &job.state, t, version, &submitted)) {
            // Cells only off the Old 3DS: testing and copying them cost its CPU about 5 ms
            // a drawn frame (CIA 0.25.42), while its GPU, idle most of the frame, drops
            // the triangles off screen itself.
            path = PATH_CELLS;
        } else {
            submitted = hostGfxDrawNativeIndexed(d.first, d.indices, d.indexCount, &job.state, &t, version) != 0;
        }
        if (gGXProfileOn) {
            const u64 taken = hostGetTick() - start;
            gGXProfile.host += taken;
            sPathTicks[path] += taken;
            sPathCalls[path]++;
        }
        if (submitted) {
            sDrawsSent = sDrawsSent + 1;
        }
    }

}  // namespace

// ##############################################################################################
// # Submitting a draw                                                                          #
// #                                                                                            #
// # Core 0 decides what native.cpp needs at once (whether the draw is refused: too many lights #
// # for the shader, a dropped frame, the frame's native budget spent) and hands the draw over  #
// # with its copies (NativeJob); the render worker works it out and draws it (runJob). Plan:   #
// # _workspace/plans/velocita_piu_core.md, stage A. A draw the worker then drops (no room for  #
// # its clipped vertices) is lost, not drawn another way: the log counts it.                   #
// ##############################################################################################
const f32 (*rvlNativeViewToClip(u32* pSerial))[4] {
    const f32(*clip)[4] = viewToClip();
    *pSerial = sClipSerial;
    return clip;
}

// os_thread.cpp: the audio interrupts alone, so the sound goes on through long frames.
extern "C" void rvlPollAudioInterrupts();

bool rvlNativeDrawSubmit(const RvlNativeDraw& d) {
    // Before this draw touches the renderer's state: JAudio's threads mix the next sound if the
    // output asks for it (a frame here took up to 100 ms in the full Comet Observatory).
    const u64 audioStart = gGXProfileOn ? hostGetTick() : 0;
    rvlPollAudioInterrupts();
    const u64 prepareStart = gGXProfileOn ? hostGetTick() : 0;
    if (gGXProfileOn) {
        sAudioPollTicks += prepareStart - audioStart;
    }
    const RvlNativePointLight* point = rvlNativePointLight();
    if (d.actorLight != nullptr) {
        const u32 ch = d.rasChannel & 1;
        if (countLights(d.colorCtrl[ch], point) + countLights(d.alphaCtrl[ch], point) > kGpuLightSlots) {
            gGXProfile.cpuLights++;
            return false;
        }
    }

    const u32 slot = sNextJob;
    sNextJob = (slot + 1) % kJobs;
    const u64 waitStart = gGXProfileOn ? hostGetTick() : 0;
    hostGfxWaitForJob(sJobNumbers[slot]);
    if (gGXProfileOn) {
        const u64 waited = hostGetTick() - waitStart;
        sSlotWaitTicks += waited;
        sPrepareTicks -= waited;  // added back whole below: the copies alone
    }
    sJobNumbers[slot] = 0;
    NativeJob& job = sJobs[slot];
    // The captures' mappings and the displacements come last in it: few draws have them.
    const bool rare = d.captureMask != 0 || d.distort != RVL_DISTORT_NONE;
    memcpy(&job.d, &d, rare ? sizeof(d) : offsetof(RvlNativeDraw, captureMap));
    job.d.state = &job.state;
    HostGfxState& st = job.state;
    // Without the combiner stages that it does not use: nothing reads them.
    const u32 stages = d.state->stageCount < HOST_GFX_STAGES ? d.state->stageCount : HOST_GFX_STAGES;
    memcpy(&st, d.state, offsetof(HostGfxState, stages) + stages * sizeof(HostGfxStage));
    memcpy(st.scissor, d.state->scissor, sizeof(st) - offsetof(HostGfxState, scissor));
    if (d.distort == RVL_DISTORT_ONE_DRAW) {
        addDistortionStages(st, d);
    } else if (d.distort == RVL_DISTORT_TWO_DRAWS && d.distortDraw != 0) {
        setSecondDistortionDraw(st, d);
    } else if (d.distort == RVL_DISTORT_MASKED_DRAWS) {
        addDistortionMask(st, d);
    }
    st.scissor[0] = sViewportSet ? sViewportScissor[0] : 0;
    st.scissor[1] = sViewportSet ? sViewportScissor[1] : 0;
    st.scissor[2] = sViewportSet ? sViewportScissor[2] : 640;
    st.scissor[3] = sViewportSet ? sViewportScissor[3] : 456;
    job.clip = viewToClip();
    const u32 matrices = d.matrixCount < 10 ? d.matrixCount : 10;
    for (u32 m = 0; m < matrices; m++) {
        memcpy(job.matrices[m], d.matrices[m], sizeof(job.matrices[m]));
        job.d.matrices[m] = job.matrices[m];
    }
    if (d.ownUnits != 0) {
        // Behind the position matrices, as in the palette: 30 rows hold both.
        f32(*rows)[4] = &job.matrices[0][0] + d.ownRow;
        memcpy(rows, d.ownRows, d.ownRowCount * sizeof(rows[0]));
        job.d.ownRows = rows;
    }
    for (u32 u = 0; u < 3; u++) {
        if (d.gen[u].matrix != nullptr && d.gen[u].generated && !d.gen[u].direct) {
            // Rows s and t, and q with stq (buildTransform reads no more).
            memcpy(job.genMatrices[u], d.gen[u].matrix, (d.gen[u].stq ? 12 : 8) * sizeof(f32));
            job.d.gen[u].matrix = job.genMatrices[u];
        }
    }
    if (d.spheres != nullptr) {
        for (u32 s = 0; s < 10; s++) {
            if (d.slotMask & (1u << s)) {
                memcpy(job.spheres[s], d.spheres[s], sizeof(job.spheres[s]));
            }
        }
        job.d.spheres = job.spheres;
    }
    if (d.actorLight != nullptr) {
        memcpy(job.actorLight, d.actorLight, sizeof(job.actorLight));
        job.d.actorLight = reinterpret_cast< const ActorLightInfo* >(job.actorLight);
        memcpy(job.view, &MR::getCameraViewMtx(), sizeof(job.view));
        job.hasPoint = point != nullptr;
        if (point != nullptr) {
            job.point = *point;
        }
    }
    const u64 handoverStart = gGXProfileOn ? hostGetTick() : 0;
    if (gGXProfileOn) {
        sPrepareTicks += handoverStart - prepareStart;
    }
    sJobNumbers[slot] = hostGfxRunNativeJob(runJob, &job);
    sClipJobs[sClip] = sJobNumbers[slot] != 0 ? sJobNumbers[slot] : sClipJobs[sClip];
    if (gGXProfileOn) {
        sHandoverTicks += hostGetTick() - handoverStart;
    }
    return sJobNumbers[slot] != 0;
}

// ##############################################################################################
// # Viewports                                                                                  #
// #                                                                                            #
// # A draw into part of the frame buffer (GXSetViewport in the game's 3DS branches) folds the  #
// # viewport into the projection (gx_delta.cpp, rvlViewportProjection) and keeps its scissor.  #
// ##############################################################################################
f32 rvlNativeProjectionScaleY() {
    if (sViewportSet) {
        return 0.0f;
    }
    return viewToClip()[0][1];
}

void rvlNativeSetViewport(const f32 (*pProjection)[4], const f32* pViewport, const u16* pScissor) {
    sViewportSet = pProjection != nullptr;
    if (!sViewportSet) {
        return;
    }
    if (pViewport != nullptr) {
        rvlViewportProjection(sViewportProjection, pProjection, pViewport[0], pViewport[1], pViewport[2], pViewport[3]);
    } else {
        memcpy(sViewportProjection, pProjection, sizeof(sViewportProjection));
    }
    sViewportScissor[0] = pScissor != nullptr ? pScissor[0] : 0;
    sViewportScissor[1] = pScissor != nullptr ? pScissor[1] : 0;
    sViewportScissor[2] = pScissor != nullptr ? pScissor[0] + pScissor[2] : 640;
    sViewportScissor[3] = pScissor != nullptr ? pScissor[1] + pScissor[3] : 456;
}

// ##############################################################################################
// # Frame phases and categories                                                                #
// #                                                                                            #
// # Timings for the log, mostly with debug.txt profile=1 or in a showcase build: the game      #
// # frame's phases (GameSystem::frameLoop marks them), the scene's categories                  #
// # (SceneFunction.cpp), and the costliest objects, timed one frame in eight (timing every     #
// # object cost about a millisecond a frame).                                                  #
// ##############################################################################################
namespace {
    volatile int sDebugFramePhase;

    // Game frame phases (GameSystem::frameLoop marks them): wall ticks of each.
    const int kFramePhases = 6;
    u64 sPhaseTicks[kFramePhases], sPhaseStart;
    u64 sLongestDrawTicks;

    // Scene category timing (profile=1; CategoryList in SceneFunction.cpp): time per kind
    // (movement, calcAnim, draw, drawOpa, drawXlu, entry) and type, inclusive of nested calls.
    // Kind "sys" times parts of the update outside the categories (SceneExecutor.cpp,
    // GameSystem.cpp), inclusive of the categories they run.
    const int kCategoryKinds = 7, kCategoryTypes = 128;
    u64 sCategoryTicks[kCategoryKinds][kCategoryTypes];
    u32 sSysCalls[kCategoryTypes];  // calls of each "sys" type, for the Mario physics line

    // Each kind's total and the sixteen costliest categories since the last log.
    void logCategories(u64 ms) {
        static const char* const kKinds[kCategoryKinds] = {"move", "anim", "draw", "opa", "xlu", "entry", "sys"};
        hostLog("Game category totals ms:");
        for (int k = 0; k < kCategoryKinds; k++) {
            u64 total = 0;
            for (int t = 0; t < kCategoryTypes; t++) {
                total += sCategoryTicks[k][t];
            }
            hostLog(" %s=%lu", kKinds[k], static_cast< u32 >(total / ms));
        }
        hostLog("%s", "\n");
        // Mario's parts (SysTimer3DS.hpp), always: in the list below they fall past its end.
        static const int kMarioParts[] = {34, 57, 33, 50, 51, 52, 53, 54, 30, 59, 60, 31, 32, 61, 62, 63, 55, 56, 58};
        // os_thread.cpp rvlInterruptsEnabled, on the game thread: handlers, then the woken threads.
        // The handlers by kind (66-70, dispatchInterrupts).
        hostLog("Interrupts ms: handlers %lu (alarms %lu, retrace %lu, disc %lu, audio output %lu, DSP %lu), woken threads %lu\n",
                static_cast< u32 >(sCategoryTicks[6][64] / ms), static_cast< u32 >(sCategoryTicks[6][66] / ms),
                static_cast< u32 >(sCategoryTicks[6][67] / ms), static_cast< u32 >(sCategoryTicks[6][68] / ms),
                static_cast< u32 >(sCategoryTicks[6][69] / ms), static_cast< u32 >(sCategoryTicks[6][70] / ms),
                static_cast< u32 >(sCategoryTicks[6][65] / ms));
        // The audio output's work by part (71-75, SysTimer3DS.hpp).
        hostLog("Audio ms: tracks %lu, ME notes %lu, streams %lu, output queue %lu, DSP mails %lu\n",
                static_cast< u32 >(sCategoryTicks[6][71] / ms), static_cast< u32 >(sCategoryTicks[6][72] / ms),
                static_cast< u32 >(sCategoryTicks[6][73] / ms), static_cast< u32 >(sCategoryTicks[6][74] / ms),
                static_cast< u32 >(sCategoryTicks[6][75] / ms));
        hostLog("Mario parts ms:");
        for (int t : kMarioParts) {
            hostLog(" %d=%lu", t, static_cast< u32 >(sCategoryTicks[6][t] / ms));
        }
        hostLog("%s", "\n");
        // Mario's physics in finer parts, and the collision searches of every actor, as ms/calls
        // (SysTimer3DS.hpp: 35-39, 76-83). Each call also pays two reads of the system tick.
        static const int kPhysics[] = {35, 36, 37, 38, 39, 81, 82, 83};
        hostLog("Mario physics ms/calls:");
        for (int t : kPhysics) {
            hostLog(" %d=%lu/%lu", t, static_cast< u32 >(sCategoryTicks[6][t] / ms),
                    static_cast< u32 >(sSysCalls[t]));
        }
        hostLog("%s", "\n");
        hostLog("Game categories ms:");
        for (int n = 0; n < 26; n++) {
            int bestK = -1, bestT = 0;
            for (int k = 0; k < kCategoryKinds; k++) {
                for (int t = 0; t < kCategoryTypes; t++) {
                    if (sCategoryTicks[k][t] != 0 && (bestK < 0 || sCategoryTicks[k][t] > sCategoryTicks[bestK][bestT])) {
                        bestK = k;
                        bestT = t;
                    }
                }
            }
            if (bestK < 0) {
                break;
            }
            hostLog(" %s:%d=%lu", kKinds[bestK], bestT, static_cast< u32 >(sCategoryTicks[bestK][bestT] / ms));
            sCategoryTicks[bestK][bestT] = 0;
        }
        hostLog("%s", "\n");
        memset(sCategoryTicks, 0, sizeof(sCategoryTicks));
        memset(sSysCalls, 0, sizeof(sSysCalls));
    }
}  // namespace

extern "C" void rvlGXDebugSetFramePhase(int phase) {
    sDebugFramePhase = phase;
    hostDebugTrace("frame phase", phase, 0, 0);
}

extern "C" int rvlGXDebugGetFramePhase(void) {
    return sDebugFramePhase;
}

// ##############################################################################################
// # Long draw phases, one by one                                                               #
// #                                                                                            #
// # The CIA 0.25.9 log showed single draw phases of 450-1900 ms in the middle of levels (the   #
// # picture stops, the sound goes on), with no card reads or texture decodes in their blocks.  #
// # The periodic totals cannot tell which category made one frame long: the category times are #
// # copied when a draw phase begins (phase 0) and, when it ends past kLongDrawMs, the four     #
// # categories that grew most in it are logged at once, with the frame's time.                 #
// ##############################################################################################
namespace {
    const u32 kLongDrawMs = 200;
    const int kLongDrawReports = 64;
    int sLongDrawReports;
    u64 sCategoryAtDraw[kCategoryKinds][kCategoryTypes];

    void logLongDraw(u64 ticks) {
        static const char* const kKinds[kCategoryKinds] = {"move", "anim", "draw", "opa", "xlu", "entry", "sys"};
        const u64 ms = (hostGetTickFrequency() / 1000);
        hostLog("Long draw phase: %lu ms, grew most:", static_cast< u32 >(ticks / ms));
        bool used[kCategoryKinds][kCategoryTypes] = {};
        for (int n = 0; n < 4; n++) {
            int bestK = -1, bestT = 0;
            u64 best = 0;
            for (int k = 0; k < kCategoryKinds; k++) {
                for (int t = 0; t < kCategoryTypes; t++) {
                    const u64 grew = sCategoryTicks[k][t] - sCategoryAtDraw[k][t];
                    if (!used[k][t] && grew > best) {
                        best = grew;
                        bestK = k;
                        bestT = t;
                    }
                }
            }
            if (bestK < 0) {
                break;
            }
            used[bestK][bestT] = true;
            hostLog(" %s:%d=%lu", kKinds[bestK], bestT, static_cast< u32 >(best / ms));
        }
        hostLog("%s", "\n");
    }
}  // namespace

extern "C" void rvlGXFramePhase(int phase) {
    u64 now = hostGetTick();
    if (phase > 0 && phase < kFramePhases) {
        sPhaseTicks[phase] += now - sPhaseStart;
        if (phase == 1 && now - sPhaseStart > sLongestDrawTicks) {
            sLongestDrawTicks = now - sPhaseStart;
        }
        if (phase == 1 && sLongDrawReports < kLongDrawReports && now - sPhaseStart > kLongDrawMs * (hostGetTickFrequency() / 1000)) {
            sLongDrawReports++;
            logLongDraw(now - sPhaseStart);
        }
    } else if (phase == 0 && gGXProfileOn && sLongDrawReports < kLongDrawReports) {
        // The times below only change with the profile on.
        memcpy(sCategoryAtDraw, sCategoryTicks, sizeof(sCategoryTicks));
    }
    sPhaseStart = now;
}

namespace {
    // The category running now (packed kind << 8 | type, -1 for none), for the object timing.
    int sCurrentCategory = -1;

    // Object timing (profile=1; NameObjCategoryList::execute): time per category and object
    // name, inclusive, so the costliest objects of a category show up in the log.
    struct ObjectTime {
        const char* name;  // the key only: the object may be gone by the log
        // A copy for the log: printing the name itself crashed after the prologue book's objects
        // were freed (Luma dump, Old 3DS, CIA 0.25.27, strlen of 0xFF3C3C3C).
        char text[16];
        int category;
        u64 ticks;
    };
    // 1024: with 256 the full Comet Observatory left 327 objects out of the table (CIA 0.23.3).
    const int kObjectTimes = 1024;
    // ##############################################################################################
    // # Which frames are timed                                                                     #
    // #                                                                                            #
    // # Timing every object of every frame cost the game about a millisecond a frame (two system   #
    // # tick reads per object, about a thousand objects): one loop in seven is timed, and the time #
    // # is scaled back. Seven shares no factor with the pacing's one drawn loop in two, three or   #
    // # four. With eight, while one loop in four was drawn, every timed loop was a drawn one or    #
    // # none was: drawing objects showed twice their time or none (log of CIA 0.25.4, the 3D       #
    // # particles at 432 ms per 100 loops with all the draw categories together at 300).           #
    // ##############################################################################################
    const u32 kObjectSampleFrames = 7;
    u32 sObjectSampleFrame;
    ObjectTime sObjectTimes[kObjectTimes];
    u32 sObjectTimesLost;

    // The twelve costliest objects since the last log; names compare by pointer (objects of one
    // class share their name string, as the game's own tables do).
    void logObjects(u64 ms) {
        hostLog("Game objects ms:");
        for (int n = 0; n < 24; n++) {
            int best = -1;
            for (int i = 0; i < kObjectTimes; i++) {
                if (sObjectTimes[i].ticks != 0 && (best < 0 || sObjectTimes[i].ticks > sObjectTimes[best].ticks)) {
                    best = i;
                }
            }
            if (best < 0) {
                break;
            }
            const ObjectTime& time = sObjectTimes[best];
            static const char* const kKinds[kCategoryKinds] = {"move", "anim", "draw", "opa", "xlu", "entry", "sys"};
            // Objects are timed one frame in kObjectSampleFrames: the time is scaled back.
            hostLog(" %s:%d %s=%lu", kKinds[time.category >> 8], time.category & 0xFF,
                    time.text[0] != 0 ? time.text : "?",
                    static_cast< u32 >(time.ticks * kObjectSampleFrames / ms));
            sObjectTimes[best].ticks = 0;
        }
        if (sObjectTimesLost != 0) {
            hostLog(" (%lu not counted, table full)", sObjectTimesLost);
        }
        hostLog("%s", "\n");
        memset(sObjectTimes, 0, sizeof(sObjectTimes));
        sObjectTimesLost = 0;
    }
}  // namespace

extern "C" void rvlGXCategoryMark(int kind, int type, unsigned long long* pMark) {
    if (gGXProfileOn) {
        pMark[0] = hostGetTick();
        pMark[1] = static_cast< unsigned long long >(static_cast< long long >(sCurrentCategory));
        sCurrentCategory = (kind << 8) | (type & 0xFF);
    }
}

extern "C" void rvlGXCategoryEnd(int kind, int type, const unsigned long long* pMark) {
    if (gGXProfileOn && kind >= 0 && kind < kCategoryKinds && type >= 0 && type < kCategoryTypes) {
        sCategoryTicks[kind][type] += hostGetTick() - pMark[0];
        sSysCalls[type] += kind == 6 ? 1 : 0;
        sCurrentCategory = static_cast< int >(static_cast< long long >(pMark[1]));
    }
}

extern "C" bool rvlGXObjectProfileOn(void) {
    return gGXProfileOn && sCurrentCategory >= 0 && sObjectSampleFrame % kObjectSampleFrames == 0;
}

extern "C" unsigned long long rvlGXObjectMark(void) {
    return hostGetTick();
}

extern "C" void rvlGXObjectEnd(const char* pName, unsigned long long start) {
    const u64 ticks = hostGetTick() - start;
    const int category = sCurrentCategory;
    u32 slot = ((reinterpret_cast< uintptr_t >(pName) >> 2) ^ static_cast< u32 >(category) * 0x9E3779B1u) % kObjectTimes;
    for (int probe = 0; probe < 32; probe++, slot = (slot + 1) % kObjectTimes) {
        ObjectTime& time = sObjectTimes[slot];
        if (time.ticks == 0 && time.name == nullptr) {
            time.name = pName;
            time.category = category;
            strncpy(time.text, pName != nullptr ? pName : "", sizeof(time.text) - 1);
            time.text[sizeof(time.text) - 1] = 0;
        }
        if (time.name == pName && time.category == category) {
            time.ticks += ticks;
            return;
        }
    }
    sObjectTimesLost++;
}

// ##############################################################################################
// # The renderer's frame end                                                                   #
// #                                                                                            #
// # Ages the native renderer's caches, counts the frame, and every 100 frames (or 5 seconds)   #
// # writes the profile lines of the log: draws, particles, clipping, subdivision, phase and    #
// # category timings.                                                                          #
// ##############################################################################################
// The 3DS frame end (MainLoopFramework::endRender, before hostGfxEndFrame).
void rvl3DSEndFrame() {
    static u32 sFrameCount, sLastLogFrame;
    static u64 sLastLogTick;
    sFrameCount++;
    sObjectSampleFrame++;
    rvlNativeEndFrame();
    hostDebugFrameDrawn();
    // The render worker counts the draws it sends (runJob): a few of this frame's may still be
    // on their way and count in the next one.
    const u32 drawsSent = sDrawsSent;
    sFrameDraws = drawsSent - sFrameDrawsMark;
    sFrameDrawsMark = drawsSent;
    if (sFrameDraws >= 100) {
        hostDebugTevSeen();  // a scene with models is up (debug.txt capture=tev / shot=tev)
    }
    u64 now = hostGetTick();
    u64 ms = hostGetTickFrequency() / 1000;
    // Every 100 frames, or every 5 seconds in slow scenes. The "GX frame" line keeps the form
    // tools read (draws are native draws; nothing is spent in GX any more).
    if (sFrameCount % 100 == 1 || now - sLastLogTick >= ms * 5000) {
        hostLog("GX frame %lu: %lu draws, 0 vertices, %lu ms since last log (%lu frames), 0 ms in GX, %lu ms waiting for the GPU\n", sFrameCount,
                sFrameDraws, static_cast< u32 >((now - sLastLogTick) / ms), sFrameCount - sLastLogFrame,
                static_cast< u32 >(hostGfxTakeGpuWait() / ms));
        float gpuAverage, gpuMax;
        hostGfxTakeGpuTime(&gpuAverage, &gpuMax);
        hostLog("GPU time from frame end to finish: %lu.%lu ms average, %lu.%lu ms longest\n", static_cast< u32 >(gpuAverage),
                static_cast< u32 >(gpuAverage * 10.0f) % 10, static_cast< u32 >(gpuMax), static_cast< u32 >(gpuMax * 10.0f) % 10);
        gGXProfile.nativeDraws = drawsSent - sLogDrawsMark;
        sLogDrawsMark = drawsSent;
        hostLog("Native draws: %lu since last log\n", gGXProfile.nativeDraws);
        unsigned long submitCalls, submitVectors, submitBinds;
        unsigned long long stateTicks, drawTicks;
        hostGfxTakeSubmitStats(&submitCalls, &stateTicks, &drawTicks, &submitVectors, &submitBinds);
        if (gGXProfileOn) {
            hostLog("Native submit detail: %lu calls, state and uniforms %lu ms (%lu vectors, %lu texture binds), "
                    "C3D_DrawElements %lu ms, visibility test %lu ms, before it %lu ms, lights and transform %lu ms\n",
                    submitCalls, static_cast< u32 >(stateTicks / ms), submitVectors, submitBinds, static_cast< u32 >(drawTicks / ms),
                    static_cast< u32 >(sVisibilityTicks / ms), static_cast< u32 >(sPrepareTicks / ms), static_cast< u32 >(sBuildTicks / ms));
            hostLog("Native hand over ms: sound mixed %lu, copies %lu, waits for a job slot %lu, hand over %lu\n", static_cast< u32 >(sAudioPollTicks / ms),
                    static_cast< u32 >(sPrepareTicks / ms), static_cast< u32 >(sSlotWaitTicks / ms), static_cast< u32 >(sHandoverTicks / ms));
            hostLog("Native lights and transform ms: lights %lu, matrices %lu, compare %lu\n",
                    static_cast< u32 >(sLightTicks / ms), static_cast< u32 >(sMatrixTicks / ms),
                    static_cast< u32 >(sCompareTicks / ms));
            static const char* const kPathNames[PATH_COUNT] = {"CPU clip", "subdivided", "cells",
                                                               "whole"};
            hostLog("Native draw ways ms (draws):");
            for (u32 i = 0; i < PATH_COUNT; i++) {
                hostLog(" %s %lu (%lu)%s", kPathNames[i], static_cast< u32 >(sPathTicks[i] / ms),
                        sPathCalls[i], i + 1 < PATH_COUNT ? "," : "\n");
                sPathTicks[i] = 0;
                sPathCalls[i] = 0;
            }
            hostGfxLogDrawParts();
        }
        sLightTicks = sMatrixTicks = sCompareTicks = 0;
        sVisibilityTicks = sPrepareTicks = sBuildTicks = 0;
        sAudioPollTicks = sSlotWaitTicks = sHandoverTicks = 0;
        u32 particleBatches, particleQuads, particleCulled;
        JPA3DS::takeStats(particleBatches, particleQuads, particleCulled);
        hostLog("Particles: %lu draws, %lu quads drawn, %lu off screen\n", static_cast< unsigned long >(particleBatches),
                static_cast< unsigned long >(particleQuads), static_cast< unsigned long >(particleCulled));
        JPA3DS::logFlushReasons();
        u32 clipDraws, clipTriangles, clipInvalid, clipInvalidMatrixDraws, clipCulled;
        u64 clipTicks;
        rvlNativeClipTakeStats(clipDraws, clipTriangles, clipInvalid, clipInvalidMatrixDraws, clipCulled, clipTicks);
        if (clipDraws != 0 || clipCulled != 0 || clipInvalidMatrixDraws != 0) {
            hostLog("Native clip: %lu draws culled outside the view, %lu tested triangle by triangle (%lu ms), %lu triangles clipped, "
                    "%lu dropped for NaN or infinite vertices (%lu draws dropped whole for their matrices)\n",
                    clipCulled, clipDraws, static_cast< u32 >(clipTicks / ms), clipTriangles, clipInvalid, clipInvalidMatrixDraws);
        }
        sLastLogFrame = sFrameCount;
        hostLog("Longest draw phase: %lu ms\n", static_cast< u32 >(sLongestDrawTicks / ms));
        sLongestDrawTicks = 0;
        hostLog("Frame phases ms: draw %lu, endRender %lu, update %lu, calcAnim %lu, endFrame+wait %lu\n",
                static_cast< u32 >(sPhaseTicks[1] / ms), static_cast< u32 >(sPhaseTicks[2] / ms), static_cast< u32 >(sPhaseTicks[3] / ms),
                static_cast< u32 >(sPhaseTicks[4] / ms), static_cast< u32 >(sPhaseTicks[5] / ms));
        hostGfxLogPacing();
        if (gGXProfileOn) {
            logCategories(ms);
            logObjects(ms);
            hostLog("Native submit: %lu ms, %lu draws refused for their lights, %lu with a projected unit moved to unit 0\n",
                    static_cast< u32 >(gGXProfile.host / ms), gGXProfile.cpuLights, static_cast< unsigned long >(sSwappedDraws));
            sSwappedDraws = 0;
            if (hostDebugNative()) {
                rvlNativeLogFrame();
            }
        }
        for (int i = 0; i < kFramePhases; i++) {
            sPhaseTicks[i] = 0;
        }
        gGXProfile = RvlGXProfile();
        sLastLogTick = now;
        // The timers cost about a dozen system calls a draw, about 12% of the speed on an Old
        // 3DS (CIA 0.25.42 to 0.25.44): on for one log in 12. The pacing lines of the others
        // show the game without them.
        static u32 sLogCount;
        sLogCount++;
        gGXProfileNow = hostDebugProfile() != 0 && sLogCount % 12 == 0;
        hostGfxSetProfile(gGXProfileOn);
    }
}
