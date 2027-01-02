#include "Game/Map/OceanRingPipeOutside.hpp"
#include "Game/Map/OceanRingPipe.hpp"
#include "Game/Scene/SceneFunction.hpp"
#include "Game/Util/CameraUtil.hpp"
#include "Game/Util/LiveActorUtil.hpp"
#include "Game/Util/MathUtil.hpp"
#include "Game/Util/MtxUtil.hpp"
#include "Game/Util/ObjUtil.hpp"
#include "Game/Util/SchedulerUtil.hpp"
#include <JSystem/JKernel/JKRHeap.hpp>
#include <JSystem/JUtility/JUTTexture.hpp>
// 3DS: WaterRender3DS.hpp, water drawn through Citro3D.
#ifdef __3DS__
#include "WaterRender3DS.hpp"
#endif

namespace {
    const f32 sTexRateU = 0.08f;
    const f32 sTexRateV = 1.0f;
    const f32 sTexSpeedU = -0.004f;
    const f32 sIndirectScale = 0.15f;
    const f32 sEnvMapScale = 0.6f;

    static GXColor sTevReg0 = {0x14, 0x65, 0xFF, 0xB9};
};  // namespace

OceanRingPipeOutside::OceanRingPipeOutside(const OceanRingPipe* pPipe)
    : LiveActor("オーシャンリングの外側"), mRingPipe(pPipe), mTexU(0.0f), mWaterPipeIndirectTex(nullptr), mWaterPipeHighLightTex(nullptr),
      mDispListLength(0), mDispList(nullptr) {
}

void OceanRingPipeOutside::init(const JMapInfoIter& rIter) {
    MR::connectToScene(this, MR::MovementType_None, MR::CalcAnimType_None, MR::DrawBufferType_None, MR::DrawType_OceanRingPipeOutside);
    // Wii only: GX state, display lists and material setup; the 3DS draws this through Citro3D
    // (DETAILS.md, section 5).
#ifndef __3DS__
    initDisplayList();
#endif
    MR::invalidateClipping(this);
    mWaterPipeIndirectTex = new JUTTexture(MR::loadTexFromArc("OceanRing.arc", "WaterPipeIndirect.bti"), 0);
    mWaterPipeHighLightTex = new JUTTexture(MR::loadTexFromArc("OceanRing.arc", "WaterPipeHighLight.bti"), 0);
    makeActorAppeared();
}

void OceanRingPipeOutside::movement() {
    mTexU = MR::repeat(mTexU + ::sTexSpeedU, 0.0f, 1.0f);
}

// Wii only: GX state, display lists and material setup; the 3DS draws this through Citro3D
// (DETAILS.md, section 5).
#ifndef __3DS__
void OceanRingPipeOutside::initDisplayList() {
    MR::ProhibitSchedulerAndInterrupts prohibit(false);

    u32 x = (mRingPipe->_9C - 1) * (24 * mRingPipe->_98 + 3);
    u32 length = 0x20 * ((x >> 5) + 2);
    mDispList = new (0x20) u8[length];
    DCInvalidateRange(mDispList, length);
    GDLObj obj;
    GDInitGDLObj(&obj, mDispList, length);
    __GDCurrentDL = &obj;
    sendGD();
    GDPadCurr32();
    mDispListLength = obj.ptr - obj.start;
    DCStoreRange(mDispList, length);
}
#endif

void OceanRingPipeOutside::draw() const {
    if (!MR::isValidDraw(mRingPipe))
        return;

#ifdef __3DS__
    // ##########################################################################################
    // # The outside of the pipe in loadMaterial's colours                                      #
    // #                                                                                        #
    // # The Wii adds the highlight (an environment map from the normals) to the strong blue    #
    // # sTevReg0, then a white rim where the alpha channel, lit by the camera's light 2, is    #
    // # low (the faces turned away from the camera). This branch multiplied the indirect       #
    // # texture by the highlight, a dark grey. Loopdeeloop's water shows the screen behind it, #
    // # this pipe, so its track stayed grey instead of azure (owner, CIA 0.22.0 to 0.22.12).   #
    // # The rim is worked out at the vertices: the alpha channel as clamp(1.4 cos) (light 2's  #
    // # alpha about 0.7 of a normal twice unit length, as GX reads these s16 normals with 14   #
    // # fraction bits), then (A0 (1 - alpha) - 0.5) * 2, clamped, as stage 0's alpha.          #
    // #                                                                                        #
    // # The waves: the Wii moves the highlight's coordinates at each pixel by the indirect     #
    // # texture, (value - 128) * sIndirectScale texels both ways. The PICA cannot, so the      #
    // # highlight is read twice, moved 12 values backwards and forwards (their deviation from  #
    // # 128 is 10), and the two mixed by the texture's value. 12 is the nearest to the Wii on  #
    // # the two textures: error 14 of 255, 20 without waves, 31 with the texture's extremes.   #
    // ##########################################################################################
    void* highlight = rvl3DSGetJUTTexture(mWaterPipeHighLightTex);
    const f32 wave = 12.0f * ::sIndirectScale;  // texels
    const f32 waveS = wave / mWaterPipeHighLightTex->getWidth(), waveT = wave / mWaterPipeHighLightTex->getHeight();
    const TPos3f& view = MR::getCameraViewMtx();
    const f32 a0 = ::sTevReg0.a / 255.0f;
    HostGfxState state = WaterRender3DS::makeState(rvl3DSGetJUTTexture(mWaterPipeIndirectTex), highlight, highlight, false, true);
    state.cull = mRingPipe->_90 ? 1 : 0;  // GX_CULL_BACK (GPU_CULL_FRONT_CCW) or none
    state.stageCount = 5;
    std::memset(state.stages, 0, sizeof(state.stages));
    HostGfxStage& value = state.stages[0];  // the indirect texture's value over 116, times 4
    value.colorSrc[0] = 0x03;
    value.colorSrc[1] = 0x0E;
    value.colorFunc = 5;   // subtract
    value.colorScale = 2;  // times 4
    value.alphaSrc[0] = 0x0E;
    value.constant = 0xFF747474ul;
    HostGfxStage& weight = state.stages[1];  // times 255 / (24 * 4): 1 at 140
    weight.colorSrc[0] = 0x0F;
    weight.colorSrc[1] = 0x0E;
    weight.colorFunc = 1;   // modulate
    weight.colorScale = 2;  // times 4
    weight.alphaSrc[0] = 0x0F;
    weight.constant = 0xFFAAAAAAul;
    HostGfxStage& mixed = state.stages[2];
    mixed.colorSrc[0] = 0x05;  // the highlight moved forwards
    mixed.colorSrc[1] = 0x04;  // and backwards
    mixed.colorSrc[2] = 0x0F;  // the value
    mixed.colorFunc = 4;  // interpolate
    mixed.alphaSrc[0] = 0x0F;
    HostGfxStage& colour = state.stages[3];
    colour.colorSrc[0] = 0x0F;  // the highlight
    colour.colorSrc[1] = 0x0E;  // sTevReg0
    colour.colorFunc = 2;       // add
    colour.alphaSrc[0] = 0x0E;
    colour.alphaFunc = 0;
    colour.constant = 0xFF000000ul | (static_cast< unsigned long >(::sTevReg0.b) << 16) | (static_cast< unsigned long >(::sTevReg0.g) << 8) |
                      ::sTevReg0.r;
    HostGfxStage& rim = state.stages[4];
    rim.colorSrc[0] = 0x0F;  // previous
    rim.colorSrc[1] = 0x00;  // the rim, in the vertex colour
    rim.colorFunc = 2;       // add
    rim.alphaSrc[0] = 0x0F;
    rim.alphaFunc = 0;
    for (s32 i = 0; i < mRingPipe->_9C - 1; i++) {
        HostGfxVertex vertices[mRingPipe->_98 * 2];
        for (s32 j = 0; j < mRingPipe->_98; j++) {
            s32 base = j * mRingPipe->_9C + i;
            s32 indices[2] = {base + 1, base};
            for (s32 k = 0; k < 2; k++) {
                s32 index = indices[k];
                const TVec3f& position = mRingPipe->_A0[index];
                const TVec3s& stored = mRingPipe->_A4[index];
                const TVec3f normal(stored.x / 16384.0f, stored.y / 16384.0f, stored.z / 16384.0f);
                // Texture matrix 0x21: the view's rotation times sEnvMapScale times qMtx2, of the
                // normal with w = 1.
                const TVec3f q((0.5f * normal.x + 0.5f) * ::sEnvMapScale, (0.5f - 0.5f * normal.y) * ::sEnvMapScale, normal.z * ::sEnvMapScale);
                const f32 envS = view.mMtx[0][0] * q.x + view.mMtx[0][1] * q.y + view.mMtx[0][2] * q.z;
                const f32 envT = view.mMtx[1][0] * q.x + view.mMtx[1][1] * q.y + view.mMtx[1][2] * q.z;
                HostGfxVertex& vertex = vertices[j * 2 + k];
                vertex = WaterRender3DS::makeVertex(position, j * ::sTexRateU + mTexU, (i + 1 - k) * ::sTexRateV,
                                                    envS - waveS, envT - waveT, envS + waveS, envT + waveT);
                // The rim: light 2 sits at the camera, so its cosine is the view-space normal
                // against the direction to the camera.
                TVec3f viewNormal, viewPosition;
                view.mult(position, viewPosition);
                viewNormal.set(view.mMtx[0][0] * normal.x + view.mMtx[0][1] * normal.y + view.mMtx[0][2] * normal.z,
                               view.mMtx[1][0] * normal.x + view.mMtx[1][1] * normal.y + view.mMtx[1][2] * normal.z,
                               view.mMtx[2][0] * normal.x + view.mMtx[2][1] * normal.y + view.mMtx[2][2] * normal.z);
                const f32 distance = viewPosition.length();
                const f32 cosine = distance > 0.0f ? -viewNormal.dot(viewPosition) / distance : 0.0f;
                const f32 lit = MR::clamp(0.7f * cosine, 0.0f, 1.0f);
                const f32 white = MR::clamp((a0 * (1.0f - lit) - 0.5f) * 2.0f, 0.0f, 1.0f);
                const u8 level = static_cast< u8 >(white * 255.0f);
                vertex.rgba[0] = vertex.rgba[1] = vertex.rgba[2] = level;
            }
        }
        WaterRender3DS::draw(vertices, mRingPipe->_98 * 2, nullptr, mRingPipe->_98 * 2, HOST_GFX_STRIP, state);
    }
#else
    loadMaterial();
    GXCallDisplayList(mDispList, mDispListLength);
    GXSetTevDirect(GX_TEVSTAGE0);
#endif
}

const GXColor sFogCol = {0xFF, 0xFF, 0xFF, 0xFF};
// Wii only: GX state, display lists and material setup; the 3DS draws this through Citro3D
// (DETAILS.md, section 5).
#ifndef __3DS__

void OceanRingPipeOutside::loadMaterial() const {
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_NRM, GX_NRM_XYZ, GX_S16, 0x10);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_POS_XYZ, GX_F32, 0);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_INDEX16);
    GXSetVtxDesc(GX_VA_NRM, GX_INDEX16);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GXSetArray(GX_VA_POS, mRingPipe->_A0, 12);
    GXSetArray(GX_VA_NRM, mRingPipe->_A4, 6);
    GXLoadPosMtxImm(MR::getCameraViewMtx(), 0);
    GXLoadNrmMtxImm(MR::getCameraViewMtx(), 0);
    GXSetCurrentMtx(0);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0, GX_FALSE, GX_SRC_REG, GX_SRC_REG, 0, GX_DF_NONE, GX_AF_NONE);
    GXSetChanCtrl(GX_ALPHA0, GX_TRUE, GX_SRC_REG, GX_SRC_REG, 4, GX_DF_CLAMP, GX_AF_NONE);
    GXSetNumTexGens(2);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, 0x1E, 0, 0x7D);
    GXSetTexCoordGen2(GX_TEXCOORD1, GX_TG_MTX2x4, GX_TG_NRM, 0x21, 0, 0x7D);

    TPos3f mtx;
    mtx.identity();
    mtx.mMtx[0][2] = mTexU;
    mtx.mMtx[1][2] = 0.0f;
    GXLoadTexMtxImm(mtx.toMtxPtr(), 0x1E, GX_MTX2x4);

    TPos3f mtx2;
    mtx2.identity();
    mtx2.set(MR::getCameraViewMtx());
    mtx2.zeroTrans();

    TPos3f scaleMtx;
    scaleMtx.identity();
    scaleMtx.scale(::sEnvMapScale);

    static Mtx qMtx2 = {0.5f, 0.0f, 0.0f, 0.5f, 0.0f, -0.5f, 0.0f, 0.5f, 0.0f, 0.0f, 1.0f, 0.0f};

    MR::multMtx(mtx2, scaleMtx, mtx2);
    MR::multMtx(mtx2, qMtx2, mtx2);
    GXLoadTexMtxImm(mtx2, 0x21, GX_MTX2x4);

    mWaterPipeIndirectTex->load(GX_TEXMAP0);
    mWaterPipeHighLightTex->load(GX_TEXMAP1);
    GXSetNumIndStages(1);
    GXSetIndTexOrder(GX_INDTEXSTAGE0, GX_TEXCOORD0, GX_TEXMAP0);
    GXSetTevIndWarp(GX_TEVSTAGE0, GX_INDTEXSTAGE0, 1, 0, GX_ITM_0);
    Mtx23 new_mtx;
    new_mtx[0][0] = ::sIndirectScale;
    new_mtx[0][1] = 0.0f;
    new_mtx[0][2] = 0.0f;
    new_mtx[1][0] = 0.0f;
    new_mtx[1][1] = ::sIndirectScale;
    new_mtx[1][2] = 0.0f;
    GXSetIndTexMtx(GX_ITM_0, new_mtx, 0);

    GXSetTevColor(GX_TEVREG0, ::sTevReg0);

    GXSetNumTevStages(2);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD1, GX_TEXMAP1, GX_COLOR0A0);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_TEXC, GX_CC_ZERO, GX_CC_ZERO, GX_CC_C0);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_A0, GX_CA_ZERO, GX_CA_RASA, GX_CA_ZERO);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_SUBHALF, GX_CS_SCALE_2, GX_TRUE, GX_TEVPREV);

    GXSetTevOrder(GX_TEVSTAGE1, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
    GXSetTevColorIn(GX_TEVSTAGE1, GX_CC_CPREV, GX_CC_ZERO, GX_CC_ZERO, GX_CC_APREV);
    GXSetTevColorOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE1, GX_CA_KONST, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO);
    GXSetTevAlphaOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_FALSE, GX_TEVPREV);

    GXSetBlendMode(GX_BM_NONE, GX_BL_ONE, GX_BL_ZERO, GX_LO_NOOP);
    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_OR, GX_ALWAYS, 0);
    GXSetZMode(1, GX_LEQUAL, 1);
    GXSetZCompLoc(1);
    if (mRingPipe->_90) {
        GXSetCullMode(GX_CULL_BACK);
    } else {
        GXSetCullMode(GX_CULL_NONE);
    }

    GXSetClipMode(GX_CLIP_ENABLE);
    GXSetFog(GX_FOG_NONE, 0.0f, 0.0f, MR::getNearZ(), MR::getFarZ(), sFogCol);
}

void OceanRingPipeOutside::sendGD() const {
    u8 something = 0x98;
    s32 vv;
    s32 v;
    f32 f29;
    f32 f28;
    f29 = 1.0f;
    f28 = 0.0f;

    for (s32 i = 0; i < mRingPipe->_9C - 1; i++) {
        f32 f27 = 0.0f;
        vv = mRingPipe->_98;
        GDWrite_u8(something);
        GDWrite_u16((u16)(vv << 1));
        for (s32 j = 0; j < mRingPipe->_98; j++) {
            v = j * mRingPipe->_9C;
            u16 cl2 = i + v + 1;
            u16 cl = i + v;
            GDWrite_u16(cl2);
            GDWrite_u16(cl2);
            GDWrite_f32(f27);
            GDWrite_f32(f29);

            GDWrite_u16(cl);
            GDWrite_u16(cl);
            GDWrite_f32(f27);
            GDWrite_f32(f28);

            f27 += ::sTexRateU;
        }
        f28 = f29;
        f29 += ::sTexRateV;
    }
}
#endif

OceanRingPipeOutside::~OceanRingPipeOutside() {
}
