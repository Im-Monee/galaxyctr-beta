// ##############################################################################################
// # What touches the ground and the walls                                                      #
// #                                                                                            #
// # Mario, each rabbit and each enemy look several times a step for the triangles near them    #
// # (src/Game/Map/KCollision.cpp). The more of them move, the more this takes of the ARM11,    #
// # which waits for every number read from memory and for every comparison of floats. The      #
// # linker puts the functions below in the place of the game's (tools/3ds/configure.py, "rule  #
// # link"). They find the same triangles, in the same order, with the same numbers.            #
// # Test: -DCOLLISION_CHECK runs the game's own functions too and stops at any difference.     #
// ##############################################################################################
#include "Game/Map/CollisionCategorizedKeeper.hpp"
#include "Game/Map/CollisionDirector.hpp"
#include "Game/Map/CollisionParts.hpp"
#include "Game/Map/HitInfo.hpp"
#include "Game/Map/KCollision.hpp"
#include "Game/Util/CollisionPartsFilter.hpp"
#include "Game/Util/TriangleFilter.hpp"
#include "Game/Util/MapUtil.hpp"
#include "Game/Util/MathUtil.hpp"
#include "around.hpp"
#include <SysTimer3DS.hpp>
#include <cstddef>
#include <cstring>
#ifdef COLLISION_CHECK
#include "host.h"
#endif

typedef KC_PrismData* Prism;

bool gMarioAsks;       // Mario's step is on (mario_step.cpp)
bool gMovedPartsOnly;  // he wants only the pieces of the ground that moved

extern "C" {
u32 __real__ZN16KCollisionServer11checkSphereEP4FxyzffmPP12KC_PrismDataPfPh(
    KCollisionServer*, Fxyz*, f32, f32, u32, Prism*, f32*, u8*);
u32 __real__ZN16KCollisionServer24checkSphereWithThicknessEP4FxyzffmPP12KC_PrismDataPfPhf(
    KCollisionServer*, Fxyz*, f32, f32, u32, Prism*, f32*, u8*, f32);
Prism __real__ZNK16KCollisionServer10checkArrowERKN9JGeometry5TVec3IfEES4_PfPhPmPP12KC_PrismDatam(
    const KCollisionServer*, const TVec3f&, const TVec3f&, f32*, u8*, u32*, Prism*, u32);
void __real__ZN8Triangle8fillDataEP14CollisionPartsmP9HitSensor(Triangle*, CollisionParts*, u32,
                                                                 HitSensor*);
bool __real__ZN16KCollisionServer26calcFarthestVertexDistanceEv(KCollisionServer*);
}

// ##############################################################################################
// # The triangles near a sphere                                                                #
// #                                                                                            #
// # A block of the octree lists the triangles that cross it, so a large one is in several of   #
// # the blocks around the sphere. The game tried it in each. A triangle already tried in this  #
// # search is now left out: it would be refused again, or is already among the found ones.     #
// # A triangle's 4 distances are measured once, for the refusal of those outside one of its 3  #
// # sides or behind it and for the rest of the game's test (hitSphere).                        #
// #                                                                                            #
// # Good Egg Galaxy's rolling rocks are 224 units wide: a search of theirs goes through about  #
// # 65 blocks with 390 triangles, and beside them it was 19% of all the work of core 0 (PC     #
// # test, Dec 2026).                                                                           #
// ##############################################################################################
namespace {
    inline f32 dot(const Fxyz& rA, const TVec3f& rB) {
        return rA.x * rB.x + rA.y * rB.y + rA.z * rB.z;
    }

    // From a sphere's centre to a triangle: its plane, then the planes of its 3 sides.
    struct Distances {
        f32 face, side[3];
    };

    inline bool isOutside(const KCLFile* pFile, const KC_PrismData* pPrism, const Fxyz& rCenter,
                          f32 radius, Distances* pTo) {
        const TVec3f& corner = pFile->mPos[pPrism->mPositionIndex];
        Fxyz from;
        from.x = rCenter.x - corner.x;
        from.y = rCenter.y - corner.y;
        from.z = rCenter.z - corner.z;
        const TVec3f* normals = pFile->mNorms;
        return (pTo->side[0] = dot(from, normals[pPrism->mEdgeIndices[0]])) >= radius ||
               (pTo->side[1] = dot(from, normals[pPrism->mEdgeIndices[1]])) >= radius ||
               (pTo->side[2] = dot(from, normals[pPrism->mEdgeIndices[2]]) - pPrism->mHeight) >=
                   radius ||
               radius - (pTo->face = dot(from, normals[pPrism->mNormalIndex])) < 0.0f;
    }

    // The rest of KCollisionServer::KCHitSphere or KCHitSphereWithThickness (isThick), with its
    // numbers in its order. The flag says what is touched: 1 the face, 2 to 4 a side, 5 to 7 the
    // corner of 2 sides. A thick triangle may also be touched from behind.
    inline bool hitSphere(const KCLFile* pFile, const KC_PrismData* pPrism, f32 radius,
                          f32 threshold, bool isThick, const Distances& rTo, f32* pDist,
                          u8* pFlag) {
        const f32* const side = rTo.side;
        // The farthest side, and the farther of the other 2.
        const u32 larger = side[0] > side[1] ? 0 : 1, a = side[larger] > side[2] ? larger : 2;
        if (side[a] <= 0.0f) {
            *pDist = radius - rTo.face;
            *pFlag = 1;
            return !(threshold < *pDist);
        }
        const u32 next = (a + 1) % 3, previous = (a + 2) % 3;
        const u32 b = side[next] > side[previous] ? next : previous;
        const TVec3f& normalA = pFile->mNorms[pPrism->mEdgeIndices[a]];
        const TVec3f& normalB = pFile->mNorms[pPrism->mEdgeIndices[b]];
        const f32 nn = normalA.x * normalB.x + normalA.y * normalB.y + normalA.z * normalB.z;
        f32 squared;
        if (nn * side[a] > side[b]) {
            if (!isThick && side[a] > rTo.face) {
                return false;
            }
            squared = side[a] * side[a];
            *pFlag = a + 2;
        } else {
            // The game takes the 2 sides of a corner as (0, 1), (1, 2) or (2, 0).
            const bool isTurned = b != next;
            const u32 first = isTurned ? b : a, second = isTurned ? a : b;
            const TVec3f& n0 = isTurned ? normalB : normalA;
            const TVec3f& n1 = isTurned ? normalA : normalB;
            const f32 t = (nn * side[second] - side[first]) / (nn * nn - 1.0f);
            const f32 s = side[second] - t * nn;
            Fxyz to;
            to.x = t * n0.x + s * n1.x;
            to.y = t * n0.y + s * n1.y;
            to.z = t * n0.z + s * n1.z;
            squared = to.x * to.x + to.y * to.y + to.z * to.z;
            const f32 distance = MR::sqrt(squared);
            if ((!isThick && distance > rTo.face) || distance >= radius) {
                return false;
            }
            *pFlag = first + 5;
        }
        const f32 reach = MR::sqrt(radius * radius - squared);
        if (isThick && rTo.face + reach < 0.0f) {
            return false;
        }
        *pDist = reach - rTo.face;
        return !(*pDist < 0.0f || threshold < *pDist);
    }

    // KCollisionServer::KCHitArrow without the flags.
    inline bool isHit(const KCLFile* pFile, const KC_PrismData* pPrism, const TVec3f& rOrigin,
                      const TVec3f& rDir, f32* pDist) {
        const TVec3f& corner = pFile->mPos[pPrism->mPositionIndex];
        const TVec3f* normals = pFile->mNorms;
        const TVec3f& face = normals[pPrism->mNormalIndex];
        Fxyz from;
        from.x = rOrigin.x - corner.x;
        from.y = rOrigin.y - corner.y;
        from.z = rOrigin.z - corner.z;
        const f32 above = dot(from, face);
        if (above <= 0.0f) {
            return false;
        }
        const f32 down = face.x * rDir.x + face.y * rDir.y + face.z * rDir.z;
        if (0.0f < above + down) {
            return false;
        }
        const f32 t = above / -down;
        Fxyz hit;
        hit.x = rDir.x * t + from.x;
        hit.y = rDir.y * t + from.y;
        hit.z = rDir.z * t + from.z;
        if (0.01f < dot(hit, normals[pPrism->mEdgeIndices[0]]) ||
            0.01f < dot(hit, normals[pPrism->mEdgeIndices[1]]) ||
            0.01f + pPrism->mHeight < dot(hit, normals[pPrism->mEdgeIndices[2]])) {
            return false;
        }
        *pDist = t;
        return true;
    }

    // KCollisionServer::searchBlock: the list of the block a point is in, and its size.
    inline const u16* blockAt(const KCLFile* pFile, u32 x, u32 y, u32 z, s32* pShift) {
        const u8* tree = static_cast< const u8* >(pFile->mOctree);
        s32 shift = pFile->mBlockWidthShift;
        const s32 xyShift = pFile->mBlockXYShift, xShift = pFile->mBlockXShift;
        s32 offset = 0;
        if (xyShift != -1 || xShift != -1) {
            offset = ((z >> shift) << xyShift | (y >> shift) << xShift | x >> shift) * 4;
        }
        while ((offset = *reinterpret_cast< const s32* >(tree + offset)) >= 0) {
            tree += offset;
            shift--;
            offset = ((z >> shift & 1) << 2 | (y >> shift & 1) << 1 | (x >> shift & 1)) * 4;
        }
        *pShift = shift;
        return reinterpret_cast< const u16* >(tree + (offset & 0x7FFFFFFF));
    }

    u32 sShapes;  // grows at every new shape and at every change of one

    // ##########################################################################################
    // # The triangles around Mario                                                             #
    // #                                                                                        #
    // # Mario asks about 25 times a step what touches a ball, a line or a point close to him,  #
    // # and most of the time only the ground is there. Here the triangles of a whole ball      #
    // # around him are kept, in the shape's own space, until a question goes out of it: about  #
    // # 7 steps while he runs. Each has a ball around it and its plane, 32 bytes. When these   #
    // # refuse them all nothing is touched.                                                    #
    // ##########################################################################################
    struct AroundTriangle {
        Fxyz center;
        f32 radius;
        Fxyz normal;
        f32 height;
    };
    struct Around {
        const KCollisionServer* server;
        const KCLFile* file;
        u32 shapes, count;
        Fxyz center;
        f32 radius;
        f32 nearRadius;  // of the ball of this step, 0: none
        u32 nearCount;
        AroundTriangle triangles[128];
        u16 numbers[128];
        u8 near[128];  // which of the triangles reach into it
        Fxyz nearCenter;
    } sAround[6] __attribute__((aligned(32)));
    u32 sNextAround;
    // SPARE: more than any rounding.
    // WIDEST: a wider ball is not asked here.
    const f32 AROUND = 260.0f, WIDEST = 130.0f, SPARE = 1.0f;

    inline f32 squaredTo(const Fxyz& rA, const Fxyz& rB) {
        const f32 x = rA.x - rB.x, y = rA.y - rB.y, z = rA.z - rB.z;
        return x * x + y * y + z * z;
    }

    inline bool hasBall(const Around& rAround, const Fxyz& rCenter, f32 radius) {
        const f32 left = rAround.radius - radius;
        return left > 0.0f && squaredTo(rAround.center, rCenter) <= left * left;
    }

    // How much farther than its radius a ball may be from the triangle and still touch it. The
    // game tries only one of the 2 corners of a side, and goes on past the other when it is
    // sharp: by the side's distance times this.
    f32 beyondCorner(const KCLFile* pFile, const KC_PrismData* pPrism) {
        const TVec3f* sides[3];
        for (u32 i = 0; i < 3; i++) {
            sides[i] = &pFile->mNorms[pPrism->mEdgeIndices[i]];
        }
        f32 most = 0.0f;
        for (u32 a = 0; a < 3; a++) {
            for (u32 i = 1; i < 3; i++) {
                const f32 tried = sides[a]->dot(*sides[(a + i) % 3]);
                const f32 other = sides[a]->dot(*sides[(a + 3 - i) % 3]);
                if (tried > other) {
                    const f32 sine = other * other < 0.9999f ? MR::sqrt(1.0f - other * other)
                                                             : 0.01f;
                    const f32 past = (tried - other) / sine;
                    most = past > most ? past : most;
                }
            }
        }
        return MR::sqrt(1.0f + most * most) - 1.0f;
    }

    __attribute__((noinline)) void gather(KCollisionServer* pServer, const Fxyz& rCenter,
                                          f32 radius, f32 scale, Around* pAround) {
        const KCLFile* const file = pServer->mFile;
        pAround->server = pServer;
        pAround->file = file;
        pAround->shapes = sShapes;
        pAround->center = rCenter;
        pAround->radius = radius;
        pAround->count = 0;
        pAround->nearRadius = 0.0f;
#ifdef COLLISION_CHECK
        static f32 sLast;
        if (sLast != file->mThickness) {
            sLast = file->mThickness;
            hostLog("collision thickness %g", sLast);
        }
#endif
        const f32 reach = radius + SPARE;
        TVec3f high, low;
        high.x = rCenter.x + reach;
        high.y = rCenter.y + reach;
        high.z = rCenter.z + reach;
        low.x = rCenter.x - reach;
        low.y = rCenter.y - reach;
        low.z = rCenter.z - reach;
        KCollisionServer::V3u from, to;
        if (!pServer->outCheck(&low, &high, &from, &to)) {
            return;
        }
        u16 tried[256] = {};
        s32 stepX, stepY, stepZ;
        for (u32 z = from.z; z <= to.z; z += stepZ) {
            stepZ = 1000000;
            for (u32 y = from.y; y <= to.y; y += stepY) {
                stepY = 1000000;
                for (u32 x = from.x; x <= to.x; x += stepX) {
                    s32 shift;
                    const u16* list = blockAt(file, x, y, z, &shift);
                    const s32 size = 1 << shift, mask = size - 1;
                    const s32 leftY = size - (y & mask), leftZ = size - (z & mask);
                    stepX = size - (x & mask);
                    stepZ = leftZ < stepZ ? leftZ : stepZ;
                    stepY = leftY < stepY ? leftY : stepY;
                    while (*++list != 0) {
                        const u32 number = *list;
                        if (tried[number % 256] == number) {
                            continue;
                        }
                        tried[number % 256] = number;
                        const Prism prism = &file->mPrisms[number];
                        Distances distances;
                        if (prism->mHeight <= 0.0f ||
                            isOutside(file, prism, rCenter, reach, &distances)) {
                            continue;
                        }
                        u32 same = 0;
                        while (same < pAround->count && pAround->numbers[same] != number) {
                            same++;
                        }
                        if (same < pAround->count) {
                            continue;
                        }
                        if (same == ARRAY_SIZE(pAround->triangles)) {
                            pAround->radius = 0.0f;  // too many: no question is inside
                            return;
                        }
                        const TVec3f points[3] = {pServer->getPos(prism, 0),
                                                  pServer->getPos(prism, 1),
                                                  pServer->getPos(prism, 2)};
                        AroundTriangle& triangle = pAround->triangles[same];
                        const f32 third = 1.0f / 3.0f;
                        triangle.center.x = (points[0].x + points[1].x + points[2].x) * third;
                        triangle.center.y = (points[0].y + points[1].y + points[2].y) * third;
                        triangle.center.z = (points[0].z + points[1].z + points[2].z) * third;
                        f32 squared = 0.0f;
                        for (const TVec3f& point : points) {
                            const f32 x = point.x - triangle.center.x;
                            const f32 y = point.y - triangle.center.y;
                            const f32 z = point.z - triangle.center.z;
                            const f32 now = x * x + y * y + z * z;
                            squared = now > squared ? now : squared;
                        }
                        const TVec3f& normal = file->mNorms[prism->mNormalIndex];
                        triangle.radius = MR::sqrt(squared) + SPARE +
                                          beyondCorner(file, prism) * WIDEST * scale;
                        triangle.normal.x = normal.x;
                        triangle.normal.y = normal.y;
                        triangle.normal.z = normal.z;
                        triangle.height = dot(triangle.normal, points[0]);
                        pAround->numbers[same] = number;
                        pAround->count++;
                    }
                }
            }
        }
    }

    // The kept triangles that hold this ball, or nullptr.
    inline const Around* findAround(KCollisionServer* pServer, const Fxyz& rCenter, f32 radius,
                                    f32 scale) {
        Around* mine = nullptr;
        for (Around& around : sAround) {
            if (around.server == pServer) {
                mine = &around;
                break;
            }
        }
        if (mine != nullptr && mine->shapes == sShapes && mine->file == pServer->mFile &&
            hasBall(*mine, rCenter, radius)) {
            return mine;
        }
        if (!gMarioAsks || radius > 0.72f * AROUND * scale) {
            return nullptr;
        }
        if (mine == nullptr) {
            mine = &sAround[sNextAround++ % ARRAY_SIZE(sAround)];
        } else if (mine->radius == 0.0f && mine->shapes == sShapes &&
                   squaredTo(mine->center, rCenter) < 100.0f * 100.0f) {
            return nullptr;  // still among too many
        }
        gather(pServer, rCenter, AROUND * scale, scale, mine);
        return hasBall(*mine, rCenter, radius) ? mine : nullptr;
    }

    // The triangles to try for a ball: the ones of this step when it is inside, or all of them.
    struct Kept {
        const u8* list;
        u32 count;

        Kept() : list(nullptr), count(0) {}
        Kept(const Around& rAround, const Fxyz& rCenter, f32 radius) {
            const f32 left = rAround.nearRadius - radius;
            const bool isNear =
                left > 0.0f && squaredTo(rAround.nearCenter, rCenter) <= left * left;
            list = isNear ? rAround.near : nullptr;
            count = isNear ? rAround.nearCount : rAround.count;
        }
        u32 operator[](u32 i) const { return list != nullptr ? list[i] : i; }
    };

    void listStep(Around* pAround, const Fxyz& rCenter, f32 radius) {
        u32 found = 0;
        for (u32 i = 0; i < pAround->count; i++) {
            const f32 reach = pAround->triangles[i].radius + radius;
            if (squaredTo(pAround->triangles[i].center, rCenter) <= reach * reach) {
                pAround->near[found++] = i;
            }
        }
        pAround->nearCount = found;
        pAround->nearCenter = rCenter;
        pAround->nearRadius = radius;
    }

    // The same for a line, that hits a triangle only from its front to its back.
    inline bool isFar(const AroundTriangle& rTriangle, const Fxyz& rMiddle, f32 half,
                      const TVec3f& rOrigin, const TVec3f& rDir) {
        const f32 from = dot(rTriangle.normal, rOrigin) - rTriangle.height;
        const f32 reach = rTriangle.radius + half;
        return from < -SPARE || from + dot(rTriangle.normal, rDir) > SPARE ||
               squaredTo(rTriangle.center, rMiddle) > reach * reach;
    }

    // Whether the ball is so far from the triangle that no test could say yes.
    inline bool isFar(const AroundTriangle& rTriangle, const Fxyz& rCenter, f32 radius,
                      f32 behind) {
        const f32 height = rTriangle.normal.x * rCenter.x + rTriangle.normal.y * rCenter.y +
                           rTriangle.normal.z * rCenter.z - rTriangle.height;
        const f32 reach = rTriangle.radius + (behind > radius ? behind : radius);
        return height > radius + SPARE || height < -behind - SPARE ||
               squaredTo(rTriangle.center, rCenter) > reach * reach;
    }

    u32 search(KCollisionServer* pServer, Fxyz* pCenter, f32 radius, f32 threshold, bool isThick,
               u32 maxCount, Prism* pOut, f32* pDists, u8* pFlags, f32 scale) {
        // What the kept triangles say. The game's lists below say in which order, and leave out
        // one that is not in the blocks of this ball.
        u16 numbers[32];
        f32 dists[ARRAY_SIZE(numbers)];
        u8 flags[ARRAY_SIZE(numbers)];
        u32 known = 0;
        const Around* around =
            radius <= WIDEST * scale ? findAround(pServer, *pCenter, radius, scale) : nullptr;
        const f32 deepest = threshold > radius ? threshold : radius;
        const Kept kept = around != nullptr ? Kept(*around, *pCenter, deepest) : Kept();
        for (u32 k = 0; around != nullptr && k < kept.count; k++) {
            const u32 i = kept[k];
            Distances to;
            if (isFar(around->triangles[i], *pCenter, radius, threshold)) {
                continue;
            }
            const Prism prism = &around->file->mPrisms[around->numbers[i]];
            if (isOutside(around->file, prism, *pCenter, radius, &to) ||
                !hitSphere(around->file, prism, radius, threshold, isThick, to, &dists[known],
                           &flags[known])) {
                continue;
            }
            numbers[known++] = around->numbers[i];
            if (known == ARRAY_SIZE(numbers) || known == maxCount) {
                around = nullptr;  // too many
            }
        }
        if (around != nullptr && known == 0) {
            return 0;
        }
        TVec3f high, low;
        high.x = pCenter->x + radius;
        high.y = pCenter->y + radius;
        high.z = pCenter->z + radius;
        low.x = pCenter->x - radius;
        low.y = pCenter->y - radius;
        low.z = pCenter->z - radius;
        KCollisionServer::V3u from, to;
        if (!pServer->outCheck(&low, &high, &from, &to) || maxCount == 0) {
            return 0;
        }

        const KCLFile* const file = pServer->mFile;
        // By the last bits of its number, more of them for a wide sphere. 0 is no triangle.
        u16 tried[256];
        const u32 triedMask = radius > 150.0f ? 255 : 63;
        if (around == nullptr) {
            memset(tried, 0, (triedMask + 1) * sizeof(tried[0]));
        }
        const u16 *last = nullptr, *widest = nullptr;  // lists of the row before
        u32 found = 0;
        s32 stepX, stepY, stepZ;
        for (u32 z = from.z; z <= to.z; z += stepZ) {
            stepZ = 1000000;
            for (u32 y = from.y; y <= to.y; y += stepY) {
                stepY = 1000000;
                s32 longest = 0;
                for (u32 x = from.x; x <= to.x; x += stepX) {
                    s32 shift;
                    const u16* list = blockAt(file, x, y, z, &shift);
                    const s32 size = 1 << shift, mask = size - 1;
                    const s32 leftY = size - (y & mask), leftZ = size - (z & mask);
                    stepX = size - (x & mask);
                    stepZ = leftZ < stepZ ? leftZ : stepZ;
                    stepY = leftY < stepY ? leftY : stepY;
                    if (leftY > longest && list[1] != 0) {
                        longest = leftY;
                        widest = list;
                    }
                    if (list == last) {
                        continue;
                    }
                    while (*++list != 0) {
                        const u32 number = *list;
                        if (around != nullptr) {
                            for (u32 i = 0; i < known; i++) {
                                if (numbers[i] == number) {
                                    numbers[i] = 0;
                                    pOut[found] = &file->mPrisms[number];
                                    pDists[found] = dists[i];
                                    pFlags[found] = flags[i];
                                    if (++found == known) {
                                        return found;
                                    }
                                }
                            }
                            continue;
                        }
                        if (tried[number & triedMask] == number) {
                            continue;
                        }
                        tried[number & triedMask] = number;
                        Prism prism = &file->mPrisms[number];
                        __builtin_prefetch(&file->mPrisms[list[1]]);
                        Distances to;
                        if (prism->mHeight <= 0.0f ||
                            isOutside(file, prism, *pCenter, radius, &to)) {
                            continue;
                        }
                        u32 same = 0;
                        while (same < found && pOut[same] != prism) {
                            same++;
                        }
                        if (same == found && hitSphere(file, prism, radius, threshold, isThick,
                                                       to, &pDists[found], &pFlags[found])) {
                            pOut[found++] = prism;
                            if (found == maxCount) {
                                return found;
                            }
                        }
                    }
                }
                last = widest;
            }
        }
        return found;
    }

#ifdef COLLISION_CHECK
    void compare(bool isSame, const char* pWhat) {
        if (!isSame) {
            hostFatal("collision: %s", pWhat);
        }
    }
#endif
}  // namespace

extern "C" u32 __wrap__ZN16KCollisionServer11checkSphereEP4FxyzffmPP12KC_PrismDataPfPh(
    KCollisionServer* pServer, Fxyz* pCenter, f32 radius, f32 param, u32 maxCount, Prism* pOut,
    f32* pDists, u8* pFlags) {
    const u32 found = search(pServer, pCenter, radius, pServer->mFile->mThickness * param,
                             false, maxCount, pOut, pDists, pFlags, param);
#ifdef COLLISION_CHECK
    Prism prisms[256];
    f32 dists[256];
    u8 flags[256];
    compare(maxCount <= 256, "more than 256");
    compare(__real__ZN16KCollisionServer11checkSphereEP4FxyzffmPP12KC_PrismDataPfPh(
                pServer, pCenter, radius, param, maxCount, prisms, dists, flags) == found,
            "another number of triangles");
    compare(memcmp(prisms, pOut, found * 4) == 0 && memcmp(dists, pDists, found * 4) == 0 &&
                memcmp(flags, pFlags, found) == 0,
            "other triangles");
#endif
    return found;
}

extern "C" u32
__wrap__ZN16KCollisionServer24checkSphereWithThicknessEP4FxyzffmPP12KC_PrismDataPfPhf(
    KCollisionServer* pServer, Fxyz* pCenter, f32 radius, f32 param, u32 maxCount, Prism* pOut,
    f32* pDists, u8* pFlags, f32 thickness) {
    const u32 found = search(pServer, pCenter, radius, thickness * param, true, maxCount, pOut,
                             pDists, pFlags, param);
#ifdef COLLISION_CHECK
    Prism prisms[256];
    f32 dists[256];
    u8 flags[256];
    compare(maxCount <= 256, "more than 256 (thick)");
    compare(__real__ZN16KCollisionServer24checkSphereWithThicknessEP4FxyzffmPP12KC_PrismDataPfPhf(
                pServer, pCenter, radius, param, maxCount, prisms, dists, flags, thickness) ==
                found,
            "another number of triangles (thick)");
    compare(memcmp(prisms, pOut, found * 4) == 0 && memcmp(dists, pDists, found * 4) == 0 &&
                memcmp(flags, pFlags, found) == 0,
            "other triangles (thick)");
#endif
    return found;
}

// The triangle a point is under, by less than the shape's thickness.
extern "C" Prism __real__ZN16KCollisionServer10checkPointEP4FxyzfPf(KCollisionServer*, Fxyz*, f32,
                                                                    f32*);
extern "C" Prism __wrap__ZN16KCollisionServer10checkPointEP4FxyzfPf(KCollisionServer* pServer,
                                                                    Fxyz* pPoint, f32 param,
                                                                    f32* pDist) {
    if (const Around* around = findAround(pServer, *pPoint, 0.0f, param)) {
        const f32 behind = pServer->mFile->mThickness * param;
        const Kept kept(*around, *pPoint, behind);
        u32 i = 0;
        while (i < kept.count && isFar(around->triangles[kept[i]], *pPoint, 0.0f, behind)) {
            i++;
        }
        if (i == kept.count) {
#ifdef COLLISION_CHECK
            compare(__real__ZN16KCollisionServer10checkPointEP4FxyzfPf(pServer, pPoint, param,
                                                                       pDist) == nullptr,
                    "a point");
#endif
            return nullptr;
        }
    }
    return __real__ZN16KCollisionServer10checkPointEP4FxyzfPf(pServer, pPoint, param, pDist);
}

// ##############################################################################################
// # The triangles on a line                                                                    #
// #                                                                                            #
// # The line goes from block to block of the octree, as above. A triangle it missed is not     #
// # tried again in the next blocks. One it hit is, because the game counts it in each. The     #
// # game's only caller (CollisionParts::checkStrikeLine) wants the list and not the flags.     #
// ##############################################################################################
static Prism checkLine(const KCollisionServer* pServer, const TVec3f& rOrigin,
                       const TVec3f& rDir, f32* pDists, u32* pCount, Prism* pOut, u32 maxCount) {
    if (rDir.x == 0.0f && rDir.y == 0.0f && rDir.z == 0.0f) {
        return nullptr;
    }
    // Around Mario: no kept triangle is near the line.
    Fxyz middle;
    middle.x = rOrigin.x + 0.5f * rDir.x;
    middle.y = rOrigin.y + 0.5f * rDir.y;
    middle.z = rOrigin.z + 0.5f * rDir.z;
    const f32 half = 0.5f * rDir.length();
    if (const Around* around =
            findAround(const_cast< KCollisionServer* >(pServer), middle, half, 1.0f)) {
        // None, or 1. The game has that one once for every block they share, and nobody counts.
        u32 found = 0;
        const Kept kept(*around, middle, half);
        for (u32 k = 0; k < kept.count && found < 2; k++) {
            const u32 i = kept[k];
            if (isFar(around->triangles[i], middle, half, rOrigin, rDir)) {
                continue;
            }
            const Prism prism = &around->file->mPrisms[around->numbers[i]];
            f32 distance;
            if (isHit(around->file, prism, rOrigin, rDir, &distance)) {
                pDists[0] = distance;
                pOut[0] = prism;
                found++;
            }
        }
        if (found < 2 && maxCount != 0) {
            *pCount = found;
            return found != 0 ? pOut[0] : nullptr;
        }
    }
    // Most lines stay on one side of the octree's box, 2 units away or more: nothing to do.
    const KCLFile* const file = pServer->mFile;
    TVec3f start(rOrigin);
    start.x -= file->mMin.x;
    start.y -= file->mMin.y;
    start.z -= file->mMin.z;
    const s32 lasts[3] = {~file->mXMask, ~file->mYMask, ~file->mZMask};
    for (u32 i = 0; i < 3; i++) {
        const f32 from = (&start.x)[i], to = from + (&rDir.x)[i];
        const f32 end = static_cast< f32 >(lasts[i]) + 2.0f;
        if ((from < -2.0f && to < -2.0f) || (from > end && to > end)) {
            return nullptr;
        }
    }
    f32 length;
    TVec3f dir(rDir);
    MR::separateScalarAndDirection(&length, &dir, dir);
    if (MR::isNearZero(dir)) {
        return nullptr;
    }

    // Where the line enters the box of the octree: its start, or the first side that it crosses.
    const f32* const along = &dir.x;
    TVec3f point(start);
    KCollisionServer::V3u cell;
    cell.setUsingCast(point);
    f32 done = 0.0f;
    if (!pServer->isInsideMinMaxInLocalSpace(cell)) {
        const u32 masks[3] = {static_cast< u32 >(file->mXMask), static_cast< u32 >(file->mYMask),
                              static_cast< u32 >(file->mZMask)};
        bool isInside = false;
        for (u32 i = 0; i < 3 && !isInside; i++) {
            if (along[i] == 0.0f) {
                continue;
            }
            const f32 edge = 0.0f < along[i] ? 0.0f : static_cast< f32 >(~masks[i]);
            done = (edge - (&start.x)[i]) / along[i];
            if (0.0f <= done && done <= length) {
                point.x = dir.x * done + start.x;
                point.y = dir.y * done + start.y;
                point.z = dir.z * done + start.z;
                cell.setUsingCast(point);
                isInside = pServer->isInsideMinMaxInLocalSpace(cell);
            }
        }
        if (!isInside) {
            return nullptr;
        }
    }

    // How much of a block is left before the next one, for 1 unit of the line.
    const bool isFlat[3] = {MR::isNearZero(dir.x), MR::isNearZero(dir.y), MR::isNearZero(dir.z)};
    u16 missed[64] = {};  // by the last 6 bits of its number. 0 is no triangle
    Prism best = nullptr;
    u32 found = 0;
    do {
        s32 shift;
        const u16* list = blockAt(file, cell.x, cell.y, cell.z, &shift);
        f32 nearest = 1.0f;
        while (*++list != 0) {
            const u32 number = *list;
            if (missed[number % 64] == number) {
                continue;
            }
            const Prism prism = &file->mPrisms[number];
            __builtin_prefetch(&file->mPrisms[list[1]]);
            f32 distance;
            if (prism->mHeight <= 0.0f || !isHit(file, prism, rOrigin, rDir, &distance)) {
                missed[number % 64] = number;
                continue;
            }
            pDists[found] = distance;
            pOut[found++] = prism;
            if (distance < nearest) {
                nearest = distance;
                best = prism;
            }
            if (found == maxCount) {
                *pCount = found;
                return best;
            }
        }

        const s32 size = 1 << shift, mask = size - 1;
        f32 step = 0.0f;
        for (u32 i = 0; i < 3; i++) {
            const s32 inside = (&cell.x)[i] & mask;
            const s32 left = along[i] < 0.0f ? (inside == 0 ? -1 : -inside) : size - inside;
            const f32 t = isFlat[i] ? 1.0e9f : static_cast< f32 >(left) / along[i];
            step = i == 0 || t < step ? t : step;
        }
        if (length - done <= step) {
            break;
        }
        point.x += dir.x * step;
        point.y += dir.y * step;
        point.z += dir.z * step;
        done += step;
        cell.setUsingCast(point);
    } while (pServer->isInsideMinMaxInLocalSpace(cell) && done < length);
    *pCount = found;
    return best;
}

extern "C" Prism
__wrap__ZNK16KCollisionServer10checkArrowERKN9JGeometry5TVec3IfEES4_PfPhPmPP12KC_PrismDatam(
    const KCollisionServer* pServer, const TVec3f& rOrigin, const TVec3f& rDir, f32* pDists,
    u8* pFlags, u32* pCount, Prism* pOut, u32 maxCount) {
    if (pOut == nullptr || pCount == nullptr) {
        return __real__ZNK16KCollisionServer10checkArrowERKN9JGeometry5TVec3IfEES4_PfPhPmPP12KC_PrismDatam(
            pServer, rOrigin, rDir, pDists, pFlags, pCount, pOut, maxCount);
    }
    const Prism best = checkLine(pServer, rOrigin, rDir, pDists, pCount, pOut, maxCount);
#ifdef COLLISION_CHECK
    Prism prisms[256];
    f32 dists[256];
    u32 count = 0;
    compare(maxCount <= 256, "more than 256 (line)");
    compare(__real__ZNK16KCollisionServer10checkArrowERKN9JGeometry5TVec3IfEES4_PfPhPmPP12KC_PrismDatam(
                pServer, rOrigin, rDir, dists, pFlags, &count, prisms, maxCount) == best &&
                (count == *pCount || (*pCount == 1 && count != 0)),
            "another number of triangles (line)");
    for (u32 i = 0; i < count; i++) {
        const u32 ours = *pCount == 1 ? 0 : i;
        compare(prisms[i] == pOut[ours] && dists[i] == pDists[ours], "other triangles (line)");
    }
#endif
    return best;
}

// ##############################################################################################
// # The triangle that was touched                                                              #
// #                                                                                            #
// # Triangle::fillData puts 4 normals and 3 corners in the world: 4 square roots, 2 divisions  #
// # and 7 matrix products, and whoever stands somewhere touches the same triangles for many    #
// # steps. They are kept with the matrix they come from, until a shape changes: a scene brings #
// # other files, or an invisible wall turns to another side (AreaPolygon).                     #
// ##############################################################################################
namespace {
    struct KeptTriangle {
        const CollisionParts* parts;
        u32 index, shapes;
        Mtx matrix;
        TVec3f points[7];  // mNormals and mPos
    };
    KeptTriangle sTriangles[128];
}  // namespace

// Called for every new shape (CollisionParts::init) and after a change (syncCollision).
extern "C" bool
__wrap__ZN16KCollisionServer26calcFarthestVertexDistanceEv(KCollisionServer* pServer) {
    sShapes++;
    return __real__ZN16KCollisionServer26calcFarthestVertexDistanceEv(pServer);
}

extern "C" void __wrap__ZN8Triangle8fillDataEP14CollisionPartsmP9HitSensor(
    Triangle* pTriangle, CollisionParts* pParts, u32 index, HitSensor* pSensor) {
    KeptTriangle& kept = sTriangles[(reinterpret_cast< u32 >(pParts) / 32 + index) % 128];
    const MtxPtr matrix = pParts->mBaseMatrix.mMtx;
    if (kept.parts == pParts && kept.index == index && kept.shapes == sShapes &&
        memcmp(kept.matrix, matrix, sizeof(Mtx)) == 0) {
        pTriangle->mParts = pParts;
        pTriangle->mIdx = index;
        pTriangle->mSensor = pSensor;
        memcpy(static_cast< void* >(pTriangle->mNormals), kept.points, sizeof(kept.points));
#ifdef COLLISION_CHECK
        Triangle real;
        __real__ZN8Triangle8fillDataEP14CollisionPartsmP9HitSensor(&real, pParts, index, pSensor);
        compare(memcmp(static_cast< void* >(&real), pTriangle, sizeof(real)) == 0, "triangle");
#endif
        return;
    }
    __real__ZN8Triangle8fillDataEP14CollisionPartsmP9HitSensor(pTriangle, pParts, index, pSensor);
    kept.parts = pParts;
    kept.index = index;
    kept.shapes = sShapes;
    memcpy(kept.matrix, matrix, sizeof(Mtx));
    memcpy(static_cast< void* >(kept.points), pTriangle->mNormals, sizeof(kept.points));
}

// ##############################################################################################
// # The ground's pieces near Mario                                                             #
// #                                                                                            #
// # Every question about the ground went through all the pieces of the galaxy, up to 200, that #
// # lie far apart in memory. The ones within 900 units of Mario are kept in a list, in the     #
// # game's order, until Mario leaves its middle or a piece near it moves, comes or goes.       #
// ##############################################################################################
namespace {
    struct NearParts {
        const CollisionCategorizedKeeper* keeper;
        u32 changes, count;
        TVec3f center;
        struct {
            CollisionParts* parts;
            TVec3f center;
            f32 radius;
        } list[24];
    } sNear[4] __attribute__((aligned(32)));  // by category
    u32 sPartsChanges = 1;
    const f32 NEAR = 900.0f;
    const u32 TOO_MANY = 0xFFFFFFFF;

    inline f32 squaredTo(const TVec3f& rA, const TVec3f& rB) {
        const f32 x = rA.x - rB.x, y = rA.y - rB.y, z = rA.z - rB.z;
        return x * x + y * y + z * z;
    }

    inline TVec3f placeOf(const TPos3f& rMatrix) {
        const MtxPtr m = const_cast< TPos3f& >(rMatrix).toMtxPtr();
        TVec3f place;
        place.x = m[0][3];
        place.y = m[1][3];
        place.z = m[2][3];
        return place;
    }

    __attribute__((noinline)) void listNear(CollisionCategorizedKeeper* pKeeper,
                                            const TVec3f& rCenter, NearParts* pNear) {
        pNear->keeper = pKeeper;
        pNear->changes = sPartsChanges;
        pNear->center = rCenter;
        pNear->count = 0;
        for (CollisionZone** zone = pKeeper->mZones.begin(); zone != pKeeper->mZones.end();
             zone++) {
            const s32 count = (*zone)->mParts.size();
            for (s32 i = 0; i < count; i++) {
                CollisionParts* const parts = (*zone)->mParts[i];
                if (!parts->_CC) {
                    continue;
                }
                const TVec3f center = placeOf(parts->mBaseMatrix);
                const f32 reach = NEAR + parts->_D8 + 1.0f;
                if (squaredTo(center, rCenter) > reach * reach) {
                    continue;
                }
                if (pNear->count == ARRAY_SIZE(pNear->list)) {
                    pNear->count = TOO_MANY;
                    return;
                }
                auto& entry = pNear->list[pNear->count++];
                entry.parts = parts;
                entry.center = center;
                entry.radius = parts->_D8;
            }
        }
    }

    // The pieces that can touch this ball, or nullptr when the game has to look itself.
    inline const NearParts* findNear(CollisionCategorizedKeeper* pKeeper, const TVec3f& rCenter,
                                     f32 radius) {
        if (static_cast< u32 >(pKeeper->mCategory) >= ARRAY_SIZE(sNear) || radius >= NEAR) {
            return nullptr;
        }
        NearParts& near = sNear[pKeeper->mCategory];
        const f32 left = NEAR - radius;
        const bool isKept = near.keeper == pKeeper && near.changes == sPartsChanges &&
                            squaredTo(near.center, rCenter) <= left * left;
        if (!isKept) {
            if (!gMarioAsks || radius > 0.6f * NEAR) {
                return nullptr;
            }
            listNear(pKeeper, rCenter, &near);
        }
        return near.count != TOO_MANY ? &near : nullptr;
    }

    inline bool isInReach(const TVec3f& rCenter, f32 reach, const TVec3f& rPos) {
        return !(squaredTo(rCenter, rPos) > reach * reach);
    }

#ifdef COLLISION_CHECK
    // The game's own answer after ours, over the same places.
    HitInfo sOurs[32];
    template < typename Game >
    void compareWithGame(CollisionCategorizedKeeper* pKeeper, HitInfo* pHits, Game game) {
        const s32 count = pKeeper->_10;
        if (pHits == nullptr) {
            pHits = sOurs;
        }
        memcpy(static_cast< void* >(sOurs), pHits, count * sizeof(HitInfo));
        game();
        compare(pKeeper->_10 == count, "another number (near)");
        for (s32 i = 0; i < count; i++) {  // the flag of a line is never written
            compare(memcmp(static_cast< void* >(&sOurs[i]), &pHits[i], offsetof(HitInfo, _88)) ==
                        0,
                    "others (near)");
        }
    }
#define COMPARE(hits, ...) compareWithGame(self, hits, [&] { __VA_ARGS__; })
#else
#define COMPARE(hits, ...)
#endif
}  // namespace

#define KEEPER(way, name) way##_ZN26CollisionCategorizedKeeper##name
#define STRIKE_POINT(way) KEEPER(way, 16checkStrikePointERKN9JGeometry5TVec3IfEEP7HitInfo)
#define STRIKE_BALL(way) \
    KEEPER(way, 15checkStrikeBallERKN9JGeometry5TVec3IfEEfbPK24CollisionPartsFilterBasePK18TriangleFilterBase)
#define STRIKE_THICK(way) \
    KEEPER(way, 28checkStrikeBallWithThicknessERKN9JGeometry5TVec3IfEEffPK24CollisionPartsFilterBasePK18TriangleFilterBase)
#define STRIKE_LINE(way) \
    KEEPER(way, 15checkStrikeLineERKN9JGeometry5TVec3IfEES4_lPK24CollisionPartsFilterBasePK18TriangleFilterBase)

extern "C" {

s32 STRIKE_POINT(__real_)(CollisionCategorizedKeeper*, const TVec3f&, HitInfo*);
s32 STRIKE_BALL(__real_)(CollisionCategorizedKeeper*, const TVec3f&, f32, bool,
                         const CollisionPartsFilterBase*, const TriangleFilterBase*);
s32 STRIKE_THICK(__real_)(CollisionCategorizedKeeper*, const TVec3f&, f32, f32,
                          const CollisionPartsFilterBase*, const TriangleFilterBase*);
s32 STRIKE_LINE(__real_)(CollisionCategorizedKeeper*, const TVec3f&, const TVec3f&, s32,
                         const CollisionPartsFilterBase*, const TriangleFilterBase*);

s32 STRIKE_POINT(__wrap_)(CollisionCategorizedKeeper* self, const TVec3f& rPos, HitInfo* pHit) {
    const NearParts* const near = findNear(self, rPos, 0.0f);
    if (near == nullptr) {
        return STRIKE_POINT(__real_)(self, rPos, pHit);
    }
    SysTimer3DS timer3DS(42);
    self->_10 = 0;
    for (u32 i = 0; i < near->count; i++) {
        const auto& entry = near->list[i];
        if (isInReach(entry.center, entry.radius, rPos) &&
            entry.parts->checkStrikePoint(pHit, rPos)) {
            self->_10 = 1;
            break;
        }
    }
    COMPARE(pHit, STRIKE_POINT(__real_)(self, rPos, pHit));
    return self->_10;
}

s32 STRIKE_BALL(__wrap_)(CollisionCategorizedKeeper* self, const TVec3f& rPos, f32 radius,
                         bool moving, const CollisionPartsFilterBase* pPartsFilter,
                         const TriangleFilterBase* pFilter) {
    const NearParts* const near = findNear(self, rPos, radius);
    if (near == nullptr) {
        return STRIKE_BALL(__real_)(self, rPos, radius, moving, pPartsFilter, pFilter);
    }
    SysTimer3DS timer3DS(40);
    s32 count = 0;
    for (u32 i = 0; i < near->count && count < 32; i++) {
        const auto& entry = near->list[i];
        if (isInReach(entry.center, radius + entry.radius, rPos) &&
            (pPartsFilter == nullptr || !pPartsFilter->isInvalidParts(entry.parts)) &&
            (!gMovedPartsOnly ||
             memcmp(&entry.parts->mBaseMatrix, &entry.parts->mPrevBaseMatrix, sizeof(Mtx)) !=
                 0)) {
            count += entry.parts->checkStrikeBall(&self->mHitInfoArray[count], 32 - count, rPos,
                                                  radius, moving, pFilter);
        }
    }
    self->_10 = count;
    if (gMovedPartsOnly) {
        return count;
    }
    COMPARE(self->mHitInfoArray,
            STRIKE_BALL(__real_)(self, rPos, radius, moving, pPartsFilter, pFilter));
    return count;
}

s32 STRIKE_THICK(__wrap_)(CollisionCategorizedKeeper* self, const TVec3f& rPos, f32 radius,
                          f32 thickness, const CollisionPartsFilterBase* pPartsFilter,
                          const TriangleFilterBase* pFilter) {
    const NearParts* const near = findNear(self, rPos, radius);
    if (near == nullptr) {
        return STRIKE_THICK(__real_)(self, rPos, radius, thickness, pPartsFilter, pFilter);
    }
    SysTimer3DS timer3DS(40);
    s32 count = 0;
    for (u32 i = 0; i < near->count && count < 32; i++) {
        const auto& entry = near->list[i];
        if (isInReach(entry.center, radius + entry.radius, rPos) &&
            (pPartsFilter == nullptr || !pPartsFilter->isInvalidParts(entry.parts))) {
            count += entry.parts->checkStrikeBallWithThickness(
                &self->mHitInfoArray[count], 32 - count, rPos, radius, thickness, pFilter);
        }
    }
    self->_10 = count;
    COMPARE(self->mHitInfoArray,
            STRIKE_THICK(__real_)(self, rPos, radius, thickness, pPartsFilter,
                                     pFilter));
    return count;
}

s32 STRIKE_LINE(__wrap_)(CollisionCategorizedKeeper* self, const TVec3f& rStart,
                         const TVec3f& rDir, s32 maxHits,
                         const CollisionPartsFilterBase* pPartsFilter,
                         const TriangleFilterBase* pFilter) {
    const f32 half = 0.5f * rDir.length();
    const TVec3f middle(rStart + rDir * 0.5f);
    const NearParts* const near = findNear(self, middle, half);
    if (near == nullptr) {
        return STRIKE_LINE(__real_)(self, rStart, rDir, maxHits, pPartsFilter, pFilter);
    }
    SysTimer3DS timer3DS(41);
    maxHits = maxHits == 0 ? 32 : maxHits;
    const TVec3f end(rStart + rDir);
    s32 count = 0;
    for (u32 i = 0; i < near->count && count < maxHits; i++) {
        const auto& entry = near->list[i];
        if (isInReach(entry.center, half + entry.radius + 1.0f, middle) &&
            (pPartsFilter == nullptr || !pPartsFilter->isInvalidParts(entry.parts)) &&
            MR::checkHitSegmentSphere(entry.center, rStart, end, entry.radius, nullptr)) {
            count += entry.parts->checkStrikeLine(&self->mHitInfoArray[count], maxHits - count,
                                                  rStart, rDir, pFilter);
        }
    }
    self->_10 = count;
    COMPARE(self->mHitInfoArray,
            STRIKE_LINE(__real_)(self, rStart, rDir, maxHits, pPartsFilter,
                                    pFilter));
    return count;
}

// The triangles in a box, for the shadow that lies on the ground.
#define AREA_LIST(way) \
    KEEPER(way, 26createAreaPolygonListArrayEP8TrianglemPN9JGeometry5TVec3IfEEm)
u32 AREA_LIST(__real_)(CollisionCategorizedKeeper*, Triangle*, u32, TVec3f*, u32);
u32 AREA_LIST(__wrap_)(CollisionCategorizedKeeper* self, Triangle* pTriangles, u32 maxCount,
                       TVec3f* pPoints, u32 pointCount) {
    TVec3f low, high;
    MR::createBoundingBox(pPoints, pointCount, &low, &high);
    const TVec3f middle((low + high) * 0.5f);
    const NearParts* const near = findNear(self, middle, 0.5f * (high - low).length() + 1.0f);
    if (near == nullptr) {
        return AREA_LIST(__real_)(self, pTriangles, maxCount, pPoints, pointCount);
    }
    u32 count = 0;
    for (u32 i = 0; i < near->count && count < maxCount; i++) {
        const auto& entry = near->list[i];
        if (self->isSphereOverlappingWithBox(low, high, entry.center, entry.radius)) {
            count += entry.parts->createAreaPolygonListArray(
                pTriangles + count, maxCount - count, pPoints, pointCount);
        }
    }
#ifdef COLLISION_CHECK
    Triangle ours[64];
    const u32 checked = count < 64 ? count : 64;
    memcpy(static_cast< void* >(ours), pTriangles, checked * sizeof(Triangle));
    compare(AREA_LIST(__real_)(self, pTriangles, maxCount, pPoints, pointCount) == count,
            "another number (area)");
    compare(memcmp(static_cast< void* >(ours), pTriangles, checked * sizeof(Triangle)) == 0,
            "others (area)");
#endif
    return count;
}

// ##############################################################################################
// # When the list above is old: a piece is added or taken away, is put somewhere at once, or   #
// # moved in this step and is, or was, near Mario.                                             #
// ##############################################################################################
#define CHANGES(name, parameters, arguments) \
    void __real_##name parameters;           \
    void __wrap_##name parameters {          \
        sPartsChanges++;                     \
        __real_##name arguments;             \
    }

CHANGES(_ZN26CollisionCategorizedKeeper9addToZoneEP14CollisionPartsl,
        (CollisionCategorizedKeeper * self, CollisionParts* pParts, s32 zone),
        (self, pParts, zone))
CHANGES(_ZN26CollisionCategorizedKeeper14removeFromZoneEP14CollisionPartsl,
        (CollisionCategorizedKeeper * self, CollisionParts* pParts, s32 zone),
        (self, pParts, zone))
CHANGES(_ZN26CollisionCategorizedKeeper11addToGlobalEP14CollisionParts,
        (CollisionCategorizedKeeper * self, CollisionParts* pParts), (self, pParts))
CHANGES(_ZN26CollisionCategorizedKeeper16removeFromGlobalEP14CollisionParts,
        (CollisionCategorizedKeeper * self, CollisionParts* pParts), (self, pParts))
CHANGES(_ZN14CollisionParts11resetAllMtxEv, (CollisionParts * self), (self))
CHANGES(_ZN14CollisionParts11resetAllMtxERKN9JGeometry10TPosition3INS0_9TMatrix34INS0_10SMatrix34CIfEEEEEE,
        (CollisionParts * self, const TPos3f& rMatrix), (self, rMatrix))
CHANGES(_ZN14CollisionParts38forceResetAllMtxAndSetUpdateMtxOneTimeEv, (CollisionParts * self),
        (self))
CHANGES(_ZN14CollisionParts25updateBoundingSphereRangeEv, (CollisionParts * self), (self))
CHANGES(_ZN14CollisionParts25updateBoundingSphereRangeEN9JGeometry5TVec3IfEE,
        (CollisionParts * self, TVec3f scale), (self, scale))

void __real__ZN14CollisionParts9updateMtxEv(CollisionParts*);
void __wrap__ZN14CollisionParts9updateMtxEv(CollisionParts* self) {
    __real__ZN14CollisionParts9updateMtxEv(self);
    if (self->_D4 >= 2 || static_cast< u32 >(self->mKeeperIndex) >= ARRAY_SIZE(sNear)) {
        return;  // it stands still
    }
    const NearParts& near = sNear[self->mKeeperIndex];
    if (near.changes != sPartsChanges) {
        return;
    }
    const f32 reach = NEAR + self->_D8 + 1.0f;
    bool isNear = near.count == TOO_MANY ||
                  squaredTo(placeOf(self->mBaseMatrix), near.center) <= reach * reach;
    for (u32 i = 0; !isNear && i < near.count; i++) {
        isNear = near.list[i].parts == self;
    }
    if (isNear) {
        sPartsChanges++;
    }
}

}  // extern "C"

// ##############################################################################################
// # What is around Mario, for mario_step.cpp                                                   #
// ##############################################################################################
namespace {
    const NearParts* findNearMario(const TVec3f& rCenter, f32 radius) {
        return findNear(MR::getCollisionDirector()->getCategoryKeeper(0), rCenter, radius);
    }

    inline Fxyz toLocal(const CollisionParts* pParts, const TVec3f& rPos) {
        TVec3f local;
        pParts->mInvBaseMatrix.mult(rPos, local);
        Fxyz place;
        place.x = local.x;
        place.y = local.y;
        place.z = local.z;
        return place;
    }

    inline f32 scaleOf(const CollisionParts* pParts) {
        TVec3f scale;
        pParts->mInvBaseMatrix.getScale(scale);
        return (scale.x + scale.y + scale.z) / 3.0f;
    }
}  // namespace

void rvlGatherAround(const TVec3f& rCenter) {
    const f32 ENOUGH = 180.0f;
    if (const NearParts* const near = findNearMario(rCenter, ENOUGH)) {
        for (u32 i = 0; i < near->count; i++) {
            const auto& entry = near->list[i];
            if (isInReach(entry.center, ENOUGH + entry.radius, rCenter)) {
                const f32 scale = scaleOf(entry.parts);
                const Fxyz center = toLocal(entry.parts, rCenter);
                if (const Around* around = findAround(entry.parts->mServer, center,
                                                      ENOUGH * scale, scale)) {
                    listStep(const_cast< Around* >(around), center, ENOUGH * scale);
                }
            }
        }
    }
}

u32 rvlTrianglesNear(const TVec3f& rCenter, f32 radius, TriangleNear* pOut, u32 maxCount) {
    const NearParts* const near = findNearMario(rCenter, radius);
    if (near == nullptr) {
        return UNKNOWN_NEAR;
    }
    u32 found = 0;
    for (u32 i = 0; i < near->count; i++) {
        const auto& entry = near->list[i];
        if (!isInReach(entry.center, radius + entry.radius, rCenter)) {
            continue;
        }
        const f32 scale = scaleOf(entry.parts), localRadius = radius * scale;
        const Fxyz center = toLocal(entry.parts, rCenter);
        const Around* const around =
            findAround(entry.parts->mServer, center, localRadius, scale);
        if (around == nullptr) {
            return UNKNOWN_NEAR;
        }
        const KCLFile* const file = around->file;
        const Kept kept(*around, center, localRadius > BEHIND * scale ? localRadius
                                                                     : BEHIND * scale);
        for (u32 k = 0; k < kept.count; k++) {
            const u32 j = kept[k];
            const AroundTriangle& triangle = around->triangles[j];
            if (isFar(triangle, center, localRadius, BEHIND * scale)) {
                continue;
            }
            const Prism prism = &file->mPrisms[around->numbers[j]];
            Distances to;
            if (isOutside(file, prism, center, localRadius, &to)) {
                continue;
            }
            if (found == maxCount) {
                return UNKNOWN_NEAR;
            }
            TriangleNear& out = pOut[found++];
            entry.parts->mBaseMatrix.mult33(
                TVec3f(triangle.normal.x, triangle.normal.y, triangle.normal.z), out.normal);
            out.normal.scale(scale);
            const f32 height = dot(triangle.normal, TVec3f(center.x, center.y, center.z)) -
                               triangle.height;
            out.plane = out.normal.dot(rCenter) - height / scale;
            const Fxyz& middle = triangle.center;
            entry.parts->mBaseMatrix.mult(TVec3f(middle.x, middle.y, middle.z), out.center);
            out.radius = triangle.radius / scale;
            out.parts = entry.parts;
            out.index = around->numbers[j];
        }
    }
    return found;
}

u8 rvlTouch(const TriangleNear& rTriangle, const TVec3f& rCenter, f32 radius) {
    CollisionParts* const parts = rTriangle.parts;
    const KCLFile* const file = parts->mServer->mFile;
    const Prism prism = &file->mPrisms[rTriangle.index];
    const f32 scale = scaleOf(parts), localRadius = radius * scale;
    const Fxyz center = toLocal(parts, rCenter);
    Distances to;
    f32 distance;
    u8 flag;
    return !isOutside(file, prism, center, localRadius, &to) &&
                   hitSphere(file, prism, localRadius, file->mThickness * scale, false, to,
                             &distance, &flag)
               ? flag
               : 0;
}

bool rvlIsLineFree(const TVec3f& rStart, const TVec3f& rDir) {
    const f32 half = 0.5f * rDir.length();
    const TVec3f middle(rStart + rDir * 0.5f);
    const NearParts* const near = findNearMario(middle, half);
    if (near == nullptr) {
        return false;
    }
    for (u32 i = 0; i < near->count; i++) {
        const auto& entry = near->list[i];
        if (!isInReach(entry.center, half + entry.radius + 1.0f, middle)) {
            continue;
        }
        const f32 scale = scaleOf(entry.parts);
        const Fxyz center = toLocal(entry.parts, middle);
        const Fxyz from = toLocal(entry.parts, rStart), to = toLocal(entry.parts, rStart + rDir);
        const Around* const around =
            findAround(entry.parts->mServer, center, half * scale, scale);
        if (around == nullptr) {
            return false;
        }
        const TVec3f start(from.x, from.y, from.z);
        const TVec3f dir(to.x - from.x, to.y - from.y, to.z - from.z);
        const Kept kept(*around, center, half * scale);
        for (u32 k = 0; k < kept.count; k++) {
            const u32 j = kept[k];
            f32 distance;
            if (!isFar(around->triangles[j], center, half * scale, start, dir) &&
                isHit(around->file, &around->file->mPrisms[around->numbers[j]], start, dir,
                      &distance)) {
                return false;
            }
        }
    }
    return true;
}

// ##############################################################################################
// # The first triangle on a line, for Mario's feet and his shadow                              #
// #                                                                                            #
// # The game wrote every hit in a list, copied it in the order of the distance and copied the  #
// # first one again, 3 or 4 times a step. Here the nearest of the kept triangles is the        #
// # answer. With 2 at the same distance, or none, the game looks itself.                       #
// ##############################################################################################
namespace {
    const f32 LONGEST = 230.0f;  // of a line in the kept triangles, a longer one is cut there

    bool findFirst(const TVec3f& rStart, const TVec3f& rDir, TVec3f* pPos, Triangle* pTriangle) {
        const f32 length = rDir.length();
        const f32 part = length > LONGEST ? LONGEST / length : 1.0f, half = 0.5f * part * length;
        const TVec3f middle(rStart + rDir * (0.5f * part));
        const NearParts* const near = gMarioAsks ? findNearMario(middle, half) : nullptr;
        if (near == nullptr) {
            return false;
        }
        CollisionParts* parts = nullptr;
        Prism prism = nullptr;
        f32 first = 2.0f, second = 2.0f;
        TVec3f place;
        for (u32 i = 0; i < near->count; i++) {
            const auto& entry = near->list[i];
            if (!isInReach(entry.center, half + entry.radius + 1.0f, middle)) {
                continue;
            }
            const f32 scale = scaleOf(entry.parts);
            const Fxyz center = toLocal(entry.parts, middle);
            const Around* const around =
                findAround(entry.parts->mServer, center, half * scale, scale);
            if (around == nullptr) {
                return false;
            }
            TVec3f start, dir;
            entry.parts->mInvBaseMatrix.mult(rStart, start);
            entry.parts->mInvBaseMatrix.mult(rStart + rDir, dir);
            dir = dir - start;
            const Kept kept(*around, center, half * scale);
            for (u32 k = 0; k < kept.count; k++) {
                const u32 j = kept[k];
                if (isFar(around->triangles[j], center, half * scale, start, dir)) {
                    continue;
                }
                const Prism one = &around->file->mPrisms[around->numbers[j]];
                f32 distance;
                if (!isHit(around->file, one, start, dir, &distance)) {
                    continue;
                }
                if (distance < first) {
                    second = first;
                    first = distance;
                    parts = entry.parts;
                    prism = one;
                    place = start + dir * distance;
                } else if (distance < second) {
                    second = distance;
                }
            }
        }
        if (first > part || (second - first) * length < 0.05f) {
            return false;
        }
        parts->mBaseMatrix.mult(place, *pPos);
        pTriangle->fillData(parts, parts->mServer->toIndex(prism), parts->mHitSensor);
        return true;
    }
}  // namespace

#define FIRST_FAST(way) way##_ZN2MR23getFirstPolyOnLineBFastERKN9JGeometry5TVec3IfEES4_PS2_P8Triangle
#define FIRST_TO_MAP(way) \
    way##_ZN2MR23getFirstPolyOnLineToMapEPN9JGeometry5TVec3IfEEP8TriangleRKS2_S7_PK24CollisionPartsFilterBasePK18TriangleFilterBase

#ifdef COLLISION_CHECK
#define COMPARE_FIRST(what, ...)                                                             \
    do {                                                                                     \
        TVec3f realPos;                                                                      \
        Triangle real;                                                                       \
        compare(__VA_ARGS__ && memcmp(&realPos, &pos, sizeof(pos)) == 0 &&                   \
                    memcmp(static_cast< void* >(&real), &triangle, sizeof(real)) == 0,       \
                what);                                                                       \
    } while (0)
#else
#define COMPARE_FIRST(what, ...)
#endif

extern "C" {

bool FIRST_FAST(__real_)(const TVec3f&, const TVec3f&, TVec3f*, Triangle*);
bool FIRST_FAST(__wrap_)(const TVec3f& rStart, const TVec3f& rDir, TVec3f* pPos,
                         Triangle* pTriangle) {
    // The game's own line, that it makes again from the direction and the length.
    const f32 length = rDir.length();
    TVec3f dir(rDir);
    dir.normalize();
    dir = dir * length;
    TVec3f pos;
    Triangle triangle;
    // Not on water, nor behind something else.
    if (findFirst(rStart, dir, &pos, &triangle) && !MR::isWaterPolygon(&triangle) &&
        rvlIsLineFree(pos - *triangle.getNormal(0) * 5.0f, *triangle.getNormal(0) * 35.0f)) {
        COMPARE_FIRST("first (fast)", FIRST_FAST(__real_)(rStart, rDir, &realPos, &real));
        if (pPos != nullptr) {
            *pPos = pos;
        }
        if (pTriangle != nullptr) {
            *pTriangle = triangle;
        }
        return true;
    }
    return FIRST_FAST(__real_)(rStart, rDir, pPos, pTriangle);
}

bool FIRST_TO_MAP(__real_)(TVec3f*, Triangle*, const TVec3f&, const TVec3f&,
                           const CollisionPartsFilterBase*, const TriangleFilterBase*);
bool FIRST_TO_MAP(__wrap_)(TVec3f* pPos, Triangle* pTriangle, const TVec3f& rStart,
                           const TVec3f& rDir, const CollisionPartsFilterBase* pPartsFilter,
                           const TriangleFilterBase* pFilter) {
    TVec3f pos;
    Triangle triangle;
    if (pPartsFilter == nullptr && findFirst(rStart, rDir, &pos, &triangle) &&
        (pFilter == nullptr || !pFilter->isInvalidTriangle(&triangle))) {
        COMPARE_FIRST("first (map)", FIRST_TO_MAP(__real_)(&realPos, &real, rStart, rDir,
                                                          pPartsFilter, pFilter));
        if (pPos != nullptr) {
            *pPos = pos;
        }
        if (pTriangle != nullptr) {
            *pTriangle = triangle;
        }
        return true;
    }
    return FIRST_TO_MAP(__real_)(pPos, pTriangle, rStart, rDir, pPartsFilter, pFilter);
}

}  // extern "C"
