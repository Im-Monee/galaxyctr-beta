// ##############################################################################################
// # Faster animation maths, partly in ARM assembly                                             #
// #                                                                                            #
// # Five functions of the game and fmodf, replaced at link time with ones that give the same   #
// # bits. The decomp's sources stay as they are: the 2 key searches are weak there, so the     #
// # ones here win, and the linker's --wrap (configure.py) sends the calls of the other 4 here. #
// # tools/3ds/tests/anim compares each one with the original.                                  #
// ##############################################################################################

#include <JSystem/J3DGraphAnimator/J3DAnimation.hpp>
#include <JSystem/J3DGraphAnimator/J3DJointTree.hpp>
#include <JSystem/J3DGraphAnimator/J3DMtxBuffer.hpp>
#include <JSystem/JMath/JMath.hpp>

#include "Game/Animation/XanimeCore.hpp"

namespace {

// ##############################################################################################
// # The key of an animation at a frame                                                         #
// #                                                                                            #
// # An animated joint asks this up to 9 times. A track is a list of keys, each a time, a value #
// # and its slopes. The search halves the list until it finds the last key at or before the    #
// # frame. The original compares floats, and on the ARM11 each of those comparisons stops the  #
// # processor until the FPU is done. Integers give the same answer: a float that is not        #
// # negative is at least a whole key when its whole part is, and 2 floats are in the order of  #
// # their bits read as signed integers when one of them is not negative.                       #
// ##############################################################################################
#define SEARCH(STRIDE_AND_LOAD)                                                                 \
    __asm__("1:\n"                                                                              \
            "lsr %[half], %[count], #1\n" STRIDE_AND_LOAD                                       \
            "sub %[count], %[count], %[half]\n"                                                 \
            "cmp %[time], %[frame]\n"                                                           \
            "movle %[keys], %[middle]\n"                                                        \
            "movgt %[count], %[half]\n"                                                         \
            "cmp %[count], #1\n"                                                                \
            "bgt 1b\n"                                                                          \
            : [keys] "+&r"(keys), [count] "+&r"(count), [half] "=&r"(half),                     \
              [middle] "=&r"(middle), [time] "=&r"(time)                                        \
            : [frame] "r"(frame)                                                                \
            : "cc", "memory")

template < bool OUT_SLOPE >
inline const s16* findKey(const s16* keys, s32 count, s32 frame) {
    s32 half, middle, time;
    if (OUT_SLOPE) {
        SEARCH("add %[middle], %[keys], %[half], lsl #3\n"
               "ldrsh %[time], [%[middle]]\n");
    } else {
        SEARCH("add %[middle], %[half], %[half], lsl #1\n"
               "add %[middle], %[keys], %[middle], lsl #1\n"
               "ldrsh %[time], [%[middle]]\n");
    }
    return keys;
}

template < bool OUT_SLOPE >
inline const f32* findKey(const f32* keys, s32 count, s32 frame) {
    s32 half, middle, time;
    if (OUT_SLOPE) {
        SEARCH("add %[middle], %[keys], %[half], lsl #4\n"
               "ldr %[time], [%[middle]]\n");
    } else {
        SEARCH("add %[middle], %[half], %[half], lsl #1\n"
               "add %[middle], %[keys], %[middle], lsl #2\n"
               "ldr %[time], [%[middle]]\n");
    }
    return keys;
}

inline s32 bitsOf(f32 value) {
    s32 bits;
    __asm__("vmov %0, %1" : "=r"(bits) : "t"(value));
    return bits;
}
inline s32 timeOf(const s16* key) {
    return *key;
}
inline s32 timeOf(const f32* key) {
    return *reinterpret_cast< const s32* >(key);
}
inline s32 comparable(const s16*, f32 frame, s32) {
    return static_cast< s32 >(frame);
}
inline s32 comparable(const f32*, f32, s32 bits) {
    return bits;
}

// The curve between 2 keys: the sums of J3DHermiteInterpolation in J3DAnimation.cpp, one form
// for each kind of key, in the same order.
inline f32 curve(f32 frame, const s16* key, const s16* next, f32 slope) {
    const f32 start = key[1];
    const f32 end = next[1];
    const f32 inSlope = next[2];
    const f32 time = key[0];
    const f32 duration = next[0] - time;
    const f32 t = (frame - time) / duration;
    const f32 rise = duration * slope;
    const f32 delta = rise - (end - start);
    const f32 squared = t * t;
    const f32 bend = squared * (inSlope * duration + start - end + delta);
    return (rise + bend) * t + start - delta * squared - bend;
}
inline f32 curve(f32 frame, const f32* key, const f32* next, f32 slope) {
    return JMAHermiteInterpolation(frame, key[0], key[1], slope, next[0], next[1], next[2]);
}

// The original search, for a negative frame, an infinite one or a NaN.
template < typename T >
__attribute__((noinline)) f32 oddFrame(f32 frame, const J3DAnmKeyTableBase* table,
                                       const T* keys) {
    const u32 stride = table->mType == 0 ? 3 : 4;
    if (frame < keys[0]) {
        return keys[1];
    }
    const T* last = keys + (table->mMaxFrame - 1) * stride;
    if (*last <= frame) {
        return last[1];
    }
    for (u32 count = table->mMaxFrame; count > 1;) {
        const u32 half = count >> 1;
        if (frame >= keys[half * stride]) {
            keys += half * stride;
            count -= half;
        } else {
            count = half;
        }
    }
    return curve(frame, keys, keys + stride, keys[stride - 1]);
}

template < typename T >
inline f32 valueAt(f32 frame, const J3DAnmKeyTableBase* table, const T* keys) {
    const s32 bits = bitsOf(frame);
    if (static_cast< u32 >(bits) >= 0x7F000000) {
        return oddFrame(frame, table, keys);
    }
    const s32 at = comparable(keys, frame, bits);
    if (at < timeOf(keys)) {
        return keys[1];
    }
    const s32 count = table->mMaxFrame;
    if (table->mType == 0) {
        const T* last = keys + (count - 1) * 3;
        if (timeOf(last) <= at) {
            return last[1];
        }
        keys = findKey< false >(keys, count, at);
        return curve(frame, keys, keys + 3, keys[2]);
    }
    const T* last = keys + (count - 1) * 4;
    if (timeOf(last) <= at) {
        return last[1];
    }
    keys = findKey< true >(keys, count, at);
    return curve(frame, keys, keys + 4, keys[3]);
}

}  // namespace

// J3DGetKeyFrameInterpolation< s16 > and < f32 > (J3DAnimation.cpp).
f32 keyValueS16(f32, J3DAnmKeyTableBase*, s16*) __asm__(
    "_Z27J3DGetKeyFrameInterpolationIsEffP18J3DAnmKeyTableBasePT_");
f32 keyValueF32(f32, J3DAnmKeyTableBase*, f32*) __asm__(
    "_Z27J3DGetKeyFrameInterpolationIfEffP18J3DAnmKeyTableBasePT_");

__attribute__((noinline)) f32 keyValueS16(f32 frame, J3DAnmKeyTableBase* table, s16* keys) {
    return valueAt< s16 >(frame, table, keys);
}
__attribute__((noinline)) f32 keyValueF32(f32 frame, J3DAnmKeyTableBase* table, f32* keys) {
    return valueAt< f32 >(frame, table, keys);
}

// ##############################################################################################
// # The pose of a joint with 1 animation                                                       #
// #                                                                                            #
// # XanimeCore::calcSingle, 160 joints a loop at the Observatory. The game goes through 4      #
// # functions, which hand each other the pose in memory. Here it is one, with the same sums:   #
// # J3DAnmTransformKey::calcTransform, JMAEulerToQuat, MR::vecBlend and PSMTXQuat.             #
// ##############################################################################################
static inline f32 trackAt(f32 frame, J3DAnmKeyTableBase& track, f32* values, f32 none) {
    const u32 count = track.mMaxFrame;
    if (count == 0) {
        return none;
    }
    f32* const keys = values + track.mOffset;
    if (count == 1) {
        return keys[0];
    }
    return keyValueF32(frame, &track, keys);
}

static inline s16 angleAt(f32 frame, J3DAnmKeyTableBase& track, s16* values, int shift) {
    const u32 count = track.mMaxFrame;
    if (count == 0) {
        return 0;
    }
    s16* const keys = values + track.mOffset;
    const int angle = count == 1 ? keys[0] : static_cast< int >(keyValueS16(frame, &track, keys));
    return angle << shift;
}

void rvlCalcSingle(const J3DAnmTransformKey* anm, u16 joint, XjointInfo* info, bool isFrozen,
                   f32 blend, TVec3f* pScale, TVec3f* pTranslate, f32 (*mtx)[4]) {
    const f32 frame = anm->mFrame;
    J3DAnmTransformKeyTable* const axes = anm->mAnmTable + joint * 3;
    f32 scale[3], translate[3];
    s16 angles[3];
    for (u32 i = 0; i < 3; i++) {
        scale[i] = trackAt(frame, axes[i].mScaleInfo, anm->mScaleData, 1.0f);
        angles[i] = angleAt(frame, axes[i].mRotationInfo, anm->mRotData, anm->mDecShift) / 2;
        translate[i] = trackAt(frame, axes[i].mTranslateInfo, anm->mTransData, 0.0f);
    }

    const f32 cosX = JMASCos(angles[0]), sinX = JMASSin(angles[0]);
    const f32 cosY = JMASCos(angles[1]), sinY = JMASSin(angles[1]);
    const f32 cosZ = JMASCos(angles[2]), sinZ = JMASSin(angles[2]);
    const f32 cyz = cosY * cosZ, syz = sinY * sinZ;
    Quaternion q;
    q.w = cosX * cyz + sinX * syz;
    q.x = sinX * cyz - cosX * syz;
    q.y = cosZ * (cosX * sinY) + sinZ * (sinX * cosY);
    q.z = sinZ * (cosX * cosY) - cosZ * (sinX * sinY);

    if (isFrozen) {
        info->_0 = info->_28;
    }
    info->_50.x = translate[0];
    info->_50.y = translate[1];
    info->_50.z = translate[2];
    if (blend < 1.0f) {
        const XtransformInfo& from = info->_0;
        const f32 rest = 1.0f - blend;
        for (u32 i = 0; i < 3; i++) {
            scale[i] = (&from._0.x)[i] * rest + scale[i] * blend;
            translate[i] = (&from._C.x)[i] * rest + translate[i] * blend;
        }
        JMAQuatLerp(&from.mRotation, &q, blend, &q);
    }

    const f32 x = q.x, y = q.y, z = q.z, w = q.w;
    const f32 s = 2.0f / (x * x + y * y + z * z + w * w);
    XtransformInfo& now = info->_28;
    now._0.x = pScale->x = scale[0];
    now._0.y = pScale->y = scale[1];
    now._0.z = pScale->z = scale[2];
    now._C.x = pTranslate->x = translate[0];
    now._C.y = pTranslate->y = translate[1];
    now._C.z = pTranslate->z = translate[2];
    now.mRotation = q;
    const f32 xs = x * s, ys = y * s, zs = z * s;
    const f32 wx = w * xs, wy = w * ys, wz = w * zs;
    const f32 xx = x * xs, xy = x * ys, xz = x * zs;
    const f32 yy = y * ys, yz = y * zs, zz = z * zs;
    mtx[0][0] = 1.0f - (yy + zz);
    mtx[0][1] = xy - wz;
    mtx[0][2] = xz + wy;
    mtx[0][3] = 0.0f;
    mtx[1][0] = xy + wz;
    mtx[1][1] = 1.0f - (xx + zz);
    mtx[1][2] = yz - wx;
    mtx[1][3] = 0.0f;
    mtx[2][0] = xz - wy;
    mtx[2][1] = yz + wx;
    mtx[2][2] = 1.0f - (xx + yy);
    mtx[2][3] = 0.0f;
}

// ##############################################################################################
// # A colour animation that never changes                                                      #
// #                                                                                            #
// # True when every track has one key, or equal keys with no slope: the curve above is then    #
// # its first value exactly, at any frame. ModelManager::findMovingFlags leaves the materials  #
// # of such an animation alone.                                                                #
// ##############################################################################################
static bool isConstantTrack(const J3DAnmKeyTableBase& table, const s16* keys) {
    const u32 stride = table.mType == 0 ? 3 : 4;
    keys += table.mOffset;
    for (u32 i = 0; table.mMaxFrame > 1 && i < table.mMaxFrame; i++) {
        const s16* key = keys + i * stride;
        if (key[1] != keys[1] || key[2] != 0 || key[stride - 1] != 0) {
            return false;
        }
    }
    return true;
}

bool rvlIsConstantBrk(const J3DAnmTevRegKey* anm) {
    for (u32 i = 0; i < anm->mCRegUpdateMaterialNum; i++) {
        const J3DAnmCRegKeyTable& t = anm->mAnmCRegKeyTable[i];
        if (!isConstantTrack(t.mRTable, anm->mAnmCRegDataR) ||
            !isConstantTrack(t.mGTable, anm->mAnmCRegDataG) ||
            !isConstantTrack(t.mBTable, anm->mAnmCRegDataB) ||
            !isConstantTrack(t.mATable, anm->mAnmCRegDataA)) {
            return false;
        }
    }
    for (u32 i = 0; i < anm->mKRegUpdateMaterialNum; i++) {
        const J3DAnmKRegKeyTable& t = anm->mAnmKRegKeyTable[i];
        if (!isConstantTrack(t.mRTable, anm->mAnmKRegDataR) ||
            !isConstantTrack(t.mGTable, anm->mAnmKRegDataG) ||
            !isConstantTrack(t.mBTable, anm->mAnmKRegDataB) ||
            !isConstantTrack(t.mATable, anm->mAnmKRegDataA)) {
            return false;
        }
    }
    return true;
}

extern "C" {

// ##############################################################################################
// # JMAQuatLerp: a rotation between 2 others                                                   #
// #                                                                                            #
// # The original finishes one component before it starts the next, and waits for each one.     #
// # Here the 4 advance together. p + q is also p - (-q), so both signs share the same code.    #
// ##############################################################################################
void __wrap__Z11JMAQuatLerpPK10QuaternionS1_fPS_(const Quaternion* p, const Quaternion* q, f32 t,
                                                 Quaternion* dst) {
    const f32 px = p->x, py = p->y, pz = p->z, pw = p->w;
    f32 qx = q->x, qy = q->y, qz = q->z, qw = q->w;
    if (px * qx + py * qy + pz * qz + pw * qw < 0.0f) {
        qx = -qx;
        qy = -qy;
        qz = -qz;
        qw = -qw;
    }
    const f32 dx = px - qx, dy = py - qy, dz = pz - qz, dw = pw - qw;
    const f32 x = px - t * dx, y = py - t * dy, z = pz - t * dz, w = pw - t * dw;
    dst->x = x;
    dst->y = y;
    dst->z = z;
    dst->w = w;
}

// ##############################################################################################
// # J3DPSCalcInverseTranspose: the matrix that turns the normals, for the lights               #
// #                                                                                            #
// # One for each scaled joint of a drawn model. The original reads the matrix again for each   #
// # of the 9 results. Here it is read once, and the 6 products that do not need the            #
// # determinant are done while the FPU is still dividing.                                      #
// ##############################################################################################
void __wrap__Z25J3DPSCalcInverseTransposePA4_fPA3_f(const f32 (*src)[4], f32 (*dst)[3]) {
    const f32 a = src[0][0], b = src[0][1], c = src[0][2];
    const f32 d = src[1][0], e = src[1][1], f = src[1][2];
    const f32 g = src[2][0], h = src[2][1], i = src[2][2];
    const f32 c00 = e * i - f * h;
    const f32 c01 = f * g - d * i;
    const f32 c02 = d * h - e * g;
    const f32 det = a * c00 + b * c01 + c * c02;
    if (det == 0.0f) {
        return;
    }

    const f32 inv = 1.0f / det;
    const f32 c10 = c * h - b * i, c11 = a * i - c * g, c12 = b * g - a * h;
    const f32 c20 = b * f - c * e, c21 = c * d - a * f, c22 = a * e - b * d;
    dst[0][0] = c00 * inv;
    dst[0][1] = c01 * inv;
    dst[0][2] = c02 * inv;
    dst[1][0] = c10 * inv;
    dst[1][1] = c11 * inv;
    dst[1][2] = c12 * inv;
    dst[2][0] = c20 * inv;
    dst[2][1] = c21 * inv;
    dst[2][2] = c22 * inv;
}

// ##############################################################################################
// # J3DMtxBuffer::calcWeightEnvelopeMtx: the skin matrices of a character                      #
// #                                                                                            #
// # Where the skin bends it follows several joints: its matrix is the sum of (joint matrix *   #
// # inverse bind matrix) * weight. The original writes each product to memory and reads it     #
// # back to add it. Here the product (as in PSMTXConcat, mtx.cpp) and the sum both stay in     #
// # the 32 registers of the FPU, and the matrices of the next joint are asked of the slow      #
// # memory (pld) while this one is computed.                                                   #
// #                                                                                            #
// # Registers: s0-s11 product, s12-s15 a row of the bind matrix, s16-s27 sum, s28-s30 a column #
// # of the joint matrix, s31 weight.                                                           #
// ##############################################################################################
#define PRODUCT_STEP(OP, COLUMN)                                                                \
    "vldmia %[b]!, {s12-s15}\n"                                                                 \
    "vldr s28, [%[a], #" COLUMN "]\n"                                                           \
    "vldr s29, [%[a], #" COLUMN " + 16]\n"                                                      \
    "vldr s30, [%[a], #" COLUMN " + 32]\n"                                                      \
    OP " s0, s28, s12\n" OP " s1, s28, s13\n" OP " s2, s28, s14\n" OP " s3, s28, s15\n"         \
    OP " s4, s29, s12\n" OP " s5, s29, s13\n" OP " s6, s29, s14\n" OP " s7, s29, s15\n"         \
    OP " s8, s30, s12\n" OP " s9, s30, s13\n" OP " s10, s30, s14\n" OP " s11, s30, s15\n"

// The address of matrix number "next", 48 bytes each, in a and b.
#define MATRICES_OF_NEXT                                                                        \
    "add %[next], %[next], %[next], lsl #1\n"                                                   \
    "add %[nextA], %[joints], %[next], lsl #4\n"                                                \
    "add %[next], %[binds], %[next], lsl #4\n"

void __wrap__ZN12J3DMtxBuffer21calcWeightEnvelopeMtxEv(J3DMtxBuffer* buffer) {
    static const f32 zeros[12] = {};
    J3DJointTree* tree = buffer->getJointTree();
    const s32 matrices = tree->getWEvlpMtxNum();
    const u16* joint = tree->getWEvlpMixMtxIndex();
    const f32* weight = tree->getWEvlpMixWeight();
    const u8* scaleFlags = buffer->getScaleFlagArray();

    for (s32 i = 0; i < matrices; i++) {
        s32 count = tree->getWEvlpMixMtxNum(i);
        MtxPtr out = buffer->getWeightAnmMtx(i);
        u8 flag = 1;
        for (s32 j = 0; j < count; j++) {
            flag &= scaleFlags[joint[j]];
        }
        buffer->mpEvlpScaleFlagArr[i] = flag;
        if (count == 0) {
            PSMTXCopy(reinterpret_cast< const f32(*)[4] >(zeros), out);
            continue;
        }

        const f32 *a, *b;
        s32 next, nextA;
        __asm__ volatile(
            "vldmia %[zeros], {s16-s27}\n"
            "ldrh %[next], [%[joint]], #2\n" MATRICES_OF_NEXT
            "1:\n"
            "mov %[a], %[nextA]\n"
            "mov %[b], %[next]\n"
            "subs %[count], %[count], #1\n"
            "beq 2f\n"
            "ldrh %[next], [%[joint]], #2\n" MATRICES_OF_NEXT
            "pld [%[nextA]]\n"
            "pld [%[next]]\n"
            "pld [%[nextA], #32]\n"
            "pld [%[next], #32]\n"
            "2:\n"
            PRODUCT_STEP("vmul.f32", "0")
            PRODUCT_STEP("vmla.f32", "4")
            PRODUCT_STEP("vmla.f32", "8")
            "vldr s28, [%[a], #12]\n"
            "vldr s29, [%[a], #28]\n"
            "vldr s30, [%[a], #44]\n"
            "vldmia %[weight]!, {s31}\n"
            "vadd.f32 s3, s3, s28\n"
            "vadd.f32 s7, s7, s29\n"
            "vadd.f32 s11, s11, s30\n"
            "vmla.f32 s16, s0, s31\n vmla.f32 s17, s1, s31\n vmla.f32 s18, s2, s31\n"
            "vmla.f32 s20, s4, s31\n vmla.f32 s21, s5, s31\n vmla.f32 s22, s6, s31\n"
            "vmla.f32 s24, s8, s31\n vmla.f32 s25, s9, s31\n vmla.f32 s26, s10, s31\n"
            "vmla.f32 s19, s3, s31\n vmla.f32 s23, s7, s31\n vmla.f32 s27, s11, s31\n"
            "bne 1b\n"
            "vstmia %[out], {s16-s27}\n"
            : [joint] "+&r"(joint), [weight] "+&r"(weight), [count] "+&r"(count), [a] "=&r"(a),
              [b] "=&r"(b), [next] "=&r"(next), [nextA] "=&r"(nextA)
            : [joints] "r"(buffer->getAnmMtx(0)), [binds] "r"(&tree->getInvJointMtx(0)),
              [zeros] "r"(zeros), [out] "r"(out)
            : "cc", "memory", "s0", "s1", "s2", "s3", "s4", "s5", "s6", "s7", "s8", "s9", "s10",
              "s11", "s12", "s13", "s14", "s15", "s16", "s17", "s18", "s19", "s20", "s21", "s22",
              "s23", "s24", "s25", "s26", "s27", "s28", "s29", "s30", "s31");
    }
}

// ##############################################################################################
// # What is left of an angle                                                                   #
// #                                                                                            #
// # What turns adds some degrees at every step and asks what is left of 360. The angle is      #
// # nearly always less than that, and is the answer, or less than twice that, and the answer   #
// # is 360 less, with no rounding. Floats that are not negative are in the order of their bits #
// # read as integers, and 1 << 23 there is a doubling.                                         #
// ##############################################################################################
f32 __real_fmodf(f32 x, f32 y);
f32 __wrap_fmodf(f32 x, f32 y) {
    const s32 angle = bitsOf(x), turn = bitsOf(y);
    if (angle >= 0 && turn >= 0x3F800000 && turn < 0x7F000000) {  // a turn of 1 or more
        if (angle < turn) {
            return x;
        }
        if (angle < turn + (1 << 23)) {
            return x - y;
        }
    }
    return __real_fmodf(x, y);
}

}  // extern "C"
