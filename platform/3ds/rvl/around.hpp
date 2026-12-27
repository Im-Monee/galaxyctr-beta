// ##############################################################################################
// # What is around Mario, read from the triangles that collision.cpp keeps near him.           #
// # Used by mario_step.cpp. Every answer is either certain or "ask the game".                  #
// ##############################################################################################
#pragma once
#include <JSystem/JGeometry/TVec.hpp>

class CollisionParts;

struct TriangleNear {
    JGeometry::TVec3<f32> normal;  // in the world
    f32 plane;                     // where the plane is along the normal
    JGeometry::TVec3<f32> center;  // a ball that holds all of it
    f32 radius;
    CollisionParts* parts;  // for Triangle::fillData
    u32 index;
};
const u32 UNKNOWN_NEAR = 0xFFFFFFFF;
// How far behind it a triangle still touches: the shapes' 40, or 50 when asked with thickness.
const f32 BEHIND = 60.0f;

// Before the questions of a step: keeps the triangles around this place, that hold them all.
void rvlGatherAround(const JGeometry::TVec3<f32>& rCenter);

// The map's triangles a ball may touch, more than it touches, or UNKNOWN_NEAR.
u32 rvlTrianglesNear(const JGeometry::TVec3<f32>& rCenter, f32 radius, TriangleNear* pOut,
                     u32 maxCount);

// HitInfo::_88 as the game would write it for this ball, 0 when it does not touch.
u8 rvlTouch(const TriangleNear& rTriangle, const JGeometry::TVec3<f32>& rCenter, f32 radius);

// True when the line hits nothing of the map for sure.
bool rvlIsLineFree(const JGeometry::TVec3<f32>& rStart, const JGeometry::TVec3<f32>& rDir);

// True when no area of this kind is so near (searches.cpp).
bool rvlIsFarFromAreas(const char* pKind, const JGeometry::TVec3<f32>& rPos, f32 room);
