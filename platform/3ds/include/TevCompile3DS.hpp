#pragma once

// ##############################################################################################
// # A TEV configuration as data                                                                #
// #                                                                                            #
// # The values of GXSetTevOrder, GXSetTevColorIn/Op, GXSetTevAlphaIn/Op,                       #
// # GXSetTevKColorSel/KAlphaSel, GXSetTevSwapMode(Table), GXSetTevColorS10 and GXSetTevKColor, #
// # compiled into 3DS texture combiner stages by platform/3ds/gx/tev_compile.cpp, with the     #
// # rules and approximations of tev_terms.h. For draws that set their TEV without GX (nw4r     #
// # layout materials, native.cpp).                                                             #
// ##############################################################################################

#include "host.h"
#include <revolution/types.h>

struct RvlTevStageDesc {
    u8 texCoord;  // GXTexCoordID
    u8 texMap;    // GXTexMapID, 0xFF: none
    u8 channel;   // GXChannelID, 0xFF: none
    u8 colorIn[4], colorOp, colorBias, colorScale, colorOut;  // GXTevColorArg a-d, GXTevOp, ...
    u8 alphaIn[4], alphaOp, alphaBias, alphaScale, alphaOut;
    u8 kcsel, kasel;     // GXTevKColorSel, GXTevKAlphaSel
    u8 rasSwap, texSwap;  // GXTevSwapSel
};

// Aligned to words for rvlTevCompileCached, which compares 2 of them: 4 bytes at a time, not 1.
struct alignas(4) RvlTevDesc {
    u8 stageCount;
    RvlTevStageDesc stages[16];
    u8 swapTables[4][4];  // GXTevColorChan per r, g, b, a
    alignas(4) s16 registers[4][4];  // GX_TEVPREV, GX_TEVREG0-2 as RGBA (signed, GXColorS10)
    u8 konst[4][4];       // GX_KCOLOR0-3 as RGBA
};

struct RvlTevProgram {
    u8 stageCount;
    u8 unitCount;      // texture units used: unit u samples unitMap[u] with unitCoord[u]
    u8 unitMap[3], unitCoord[3];
    u8 rasChannel;     // 0: COLOR0A0, 1: COLOR1A1
    bool inexact;      // an approximation was needed (see tev_terms.h)
    HostGfxStage stages[HOST_GFX_STAGES];
};

// The default swap tables (GXSetTevSwapModeTable at GX initialisation).
void rvlTevDefaultSwapTables(RvlTevDesc& rDesc);

// False when no texture unit or combiner stage was available for part of the TEV; the program
// then holds the stages that fitted.
bool rvlTevCompile(const RvlTevDesc& rDesc, RvlTevProgram& rProgram);

// As rvlTevCompile, reusing the program last compiled for pKey (a layout material) when the
// description is the same; single-threaded callers only (the layouts' draw).
bool rvlTevCompileCached(const RvlTevDesc& rDesc, RvlTevProgram& rProgram, const void* pKey);
