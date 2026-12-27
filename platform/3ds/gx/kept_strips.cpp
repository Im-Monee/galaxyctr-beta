// ##############################################################################################
// # Strips that do not move                                                                    #
// #                                                                                            #
// # The Wii draws some shapes from a display list written once, such as the electric rails.    #
// # The port made their vertices again for every picture, 14000 of them in Bubble Blast        #
// # Galaxy, a third of the time of the game there. Now the strips of the first picture stay in #
// # the vertex arena as those of a model, and the GPU moves them with the view of the moment.  #
// # The pairs of vertices in the middle of a straight piece are left out.                      #
// # Test: tools/3ds/tests/draw, strips.cpp.                                                    #
// ##############################################################################################
#include "KeptStrips3DS.hpp"
#include "gx_state.h"
#include <cmath>
#include <cstdlib>

namespace {
    struct StripVertex {
        f32 pos[3];
        f32 s, t;
    };

    // The strips being made, one after the other, and the end of each.
    StripVertex* sMade;
    u32 sMadeCount, sMadeRoom;
    u32 sEnds[32];
    u32 sStripCount;
    bool sIsTooMuch;  // some did not fit

    // The kept ones, as one triangle list for each owner. They go with the arena.
    struct KeptStrips {
        const void* owner;
        u32 epoch;
        u32 first;
        const u16* indices;
        u32 indexCount;
        f32 sphere[1][4];
    };
    KeptStrips sKept[64];

    // The place of an owner, or a free one for it. Null when all are taken.
    KeptStrips* placeOf(const void* pOwner) {
        const u32 first = reinterpret_cast< u32 >(pOwner) * 2654435769u >> 26;
        KeptStrips* free = nullptr;
        for (u32 i = 0; i < 64; i++) {
            KeptStrips& place = sKept[(first + i) % 64];
            if (place.owner == pOwner && hostGfxArenaUse(place.first, place.epoch)) {
                return &place;
            }
            if (free == nullptr && !hostGfxArenaHolds(place.first, place.epoch)) {
                free = &place;
            }
            if (place.owner == nullptr) {
                break;
            }
        }
        return free;
    }

    // Whether pair c is on the line from pair a through pair b, where its s says. A rail is 60
    // units wide, so 1 unit does not show.
    bool isOnLine(const StripVertex* a, const StripVertex* b, const StripVertex* c) {
        for (u32 side = 0; side < 2; side++) {
            const f32 step = b[side].s - a[side].s;
            if (step == 0.0f || a[side].t != b[side].t || a[side].t != c[side].t) {
                return false;
            }
            const f32 ratio = (c[side].s - a[side].s) / step;
            for (u32 axis = 0; axis < 3; axis++) {
                const f32 from = a[side].pos[axis];
                const f32 there = from + (b[side].pos[axis] - from) * ratio;
                if (!(std::fabs(there - c[side].pos[axis]) <= 1.0f)) {
                    return false;
                }
            }
        }
        return true;
    }

    // Leaves out the pairs of vertices inside the straight pieces of a strip. Returns how many
    // vertices are left.
    u32 joinStraight(StripVertex* v, u32 count) {
        if (count < 6 || count % 2 != 0) {
            return count;
        }
        u32 kept = 1;  // pairs, at the front. The last one starts a piece
        StripVertex second[2] = {v[2], v[3]};  // the pair after it
        for (u32 pair = 2; pair < count / 2; pair++) {
            if (!isOnLine(&v[2 * (kept - 1)], second, &v[2 * pair])) {
                // The pair before this one ends the piece and starts the next.
                v[2 * kept] = v[2 * pair - 2];
                v[2 * kept + 1] = v[2 * pair - 1];
                kept++;
                second[0] = v[2 * pair];
                second[1] = v[2 * pair + 1];
            }
        }
        v[2 * kept] = v[count - 2];
        v[2 * kept + 1] = v[count - 1];
        return 2 * kept + 2;
    }

    void writeStrips(const KeptStrips& rKept, HostGfxModelVertex* pOut, u16* pIndices) {
        for (u32 i = 0; i < sMadeCount; i++) {
            const StripVertex& from = sMade[i];
            HostGfxModelVertex& to = pOut[i];
            to = HostGfxModelVertex();
            to.x = from.pos[0];
            to.y = from.pos[1];
            to.z = from.pos[2];
            to.nz = 1.0f;
            for (u32 unit = 0; unit < 3; unit++) {
                to.tex[unit][0] = from.s;
                to.tex[unit][1] = from.t;
                to.tex[unit][2] = 1.0f;
            }
        }
        const u32 base = rKept.first % 65536;  // indices count from the arena window
        for (u32 strip = 0, start = 0; strip < sStripCount; start = sEnds[strip++]) {
            for (u32 i = start; i + 2 < sEnds[strip]; i++) {
                const u32 odd = (i - start) & 1;  // every second triangle of a strip is turned
                *pIndices++ = static_cast< u16 >(base + i + odd);
                *pIndices++ = static_cast< u16 >(base + i + 1 - odd);
                *pIndices++ = static_cast< u16 >(base + i + 2);
            }
        }
    }

    void boundStrips(f32* pSphere) {
        f32 low[3], high[3];
        for (u32 axis = 0; axis < 3; axis++) {
            low[axis] = high[axis] = sMade[0].pos[axis];
            for (u32 i = 1; i < sMadeCount; i++) {
                low[axis] = std::fmin(low[axis], sMade[i].pos[axis]);
                high[axis] = std::fmax(high[axis], sMade[i].pos[axis]);
            }
            pSphere[axis] = 0.5f * (low[axis] + high[axis]);
        }
        pSphere[3] = 0.5f * std::sqrt((high[0] - low[0]) * (high[0] - low[0]) +
                                      (high[1] - low[1]) * (high[1] - low[1]) +
                                      (high[2] - low[2]) * (high[2] - low[2]));
    }
}  // namespace

void rvlAddStrip(const f32 (*pPositions)[3], const HostGfxVertex* pVertices, u32 count) {
    if (count < 3 || sIsTooMuch) {
        return;
    }
    if (sMadeCount + count > sMadeRoom) {
        sMadeRoom = 2 * (sMadeCount + count);
        void* more = std::realloc(sMade, sMadeRoom * sizeof(StripVertex));
        sIsTooMuch = more == nullptr;
        if (sIsTooMuch) {
            return;
        }
        sMade = static_cast< StripVertex* >(more);
    }
    if (sStripCount == ARRAY_SIZE(sEnds)) {
        sIsTooMuch = true;
        return;
    }
    StripVertex* v = &sMade[sMadeCount];
    for (u32 i = 0; i < count; i++) {
        const f32* pos = pPositions[i];
        v[i] = {{pos[0], pos[1], pos[2]}, pVertices[i].s0, pVertices[i].t0};
    }
    sMadeCount += joinStraight(v, count);
    sEnds[sStripCount++] = sMadeCount;
}

bool rvlKeepStrips(const void* pOwner) {
    const u32 indexCount = 3 * (sMadeCount - 2 * sStripCount);
    KeptStrips* place = sIsTooMuch || sMadeCount == 0 ? nullptr : placeOf(pOwner);
    u16* indices = nullptr;
    if (place != nullptr) {
        u8* vertices;
        const u32 first = hostGfxArenaAllocKept(sMadeCount, indexCount, 0, &vertices, &indices);
        if (first != HOST_GFX_NO_ARENA) {
            const u32 epoch = hostGfxArenaEpochOf(first);
            *place = {pOwner, epoch, first, indices, indexCount, {}};
            writeStrips(*place, reinterpret_cast< HostGfxModelVertex* >(vertices), indices);
            boundStrips(place->sphere[0]);
        }
    }
    std::free(sMade);
    sMade = nullptr;
    sMadeCount = sMadeRoom = sStripCount = 0;
    sIsTooMuch = false;
    return indices != nullptr;
}

bool rvlHasKeptStrips(const void* pOwner) {
    const KeptStrips* place = placeOf(pOwner);
    return place != nullptr && place->owner == pOwner &&
           hostGfxArenaHolds(place->first, place->epoch);
}

void rvlDrawKeptStrips(const void* pOwner, const RvlStripDraw& rDraw) {
    const KeptStrips& kept = *placeOf(pOwner);
    RvlNativeDraw d = RvlNativeDraw();
    d.state = &rDraw.state;
    for (u32 unit = 0; unit < 3; unit++) {
        if (rDraw.state.textures[unit] != nullptr) {
            d.unitCount = unit + 1;
        }
        if (rDraw.texMtx[unit] != nullptr) {
            d.gen[unit].generated = true;
            d.gen[unit].row = 5;  // the coordinate of the vertex
            d.gen[unit].stq = rDraw.projective[unit];
            d.gen[unit].matrix = rDraw.texMtx[unit][0];
        }
    }
    d.matColor[0] = rDraw.color;
    d.matrices[0] = rDraw.view;
    d.matrixCount = 1;
    d.first = kept.first;
    d.indices = kept.indices;
    d.indexCount = kept.indexCount;
    d.spheres = kept.sphere;
    d.slotMask = 1;
    rvlNativeDrawSubmit(d);
}
