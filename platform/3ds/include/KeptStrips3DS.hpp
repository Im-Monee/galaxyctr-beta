#pragma once

#include "host.h"
#include <revolution/types.h>

// ##############################################################################################
// # Strips that do not move                                                                    #
// #                                                                                            #
// # Kept in the vertex arena under the address of the object they belong to, and drawn by the  #
// # GPU from there (platform/3ds/gx/kept_strips.cpp). The strips come from the GXBegin code of #
// # the game, through TDDraw::startKeptStrips (src/Game/Util/DirectDraw.cpp).                  #
// ##############################################################################################
// Adds a strip to the ones being made: its positions, and the s0 and t0 of its vertices.
void rvlAddStrip(const f32 (*pPositions)[3], const HostGfxVertex* pVertices, u32 count);
// Keeps the strips made since the last call for this owner. False when there is no room.
bool rvlKeepStrips(const void* pOwner);

// How they are drawn: as DirectDraw draws the strips of the moment.
struct RvlStripDraw {
    HostGfxState state;
    const f32 (*view)[4];       // the position matrix
    u32 color;                  // 0xRRGGBBAA, of every vertex
    const f32 (*texMtx[3])[4];  // of each texture unit, for (s, t, 1, 1). Null: it reads (0, 0)
    bool projective[3];
};
bool rvlHasKeptStrips(const void* pOwner);
void rvlDrawKeptStrips(const void* pOwner, const RvlStripDraw& rDraw);
