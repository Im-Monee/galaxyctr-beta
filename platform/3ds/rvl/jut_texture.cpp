// ##############################################################################################
// # Textures for the GPU                                                                       #
// #                                                                                            #
// # Every Wii texture the port draws becomes a GPU texture here: the JUTTextures of layouts,   #
// # particles and effects (rvl3DSGetJUTTexture), the textures of native materials              #
// # (rvl3DSGetNativeTIMGTexture), and images by address. A Wii texture is decoded from its GX  #
// # format into RGBA8 and uploaded (host/gfx.c picks the smallest GPU format for it); model    #
// # textures the converter already wrote in the GPU's layout are copied as they are.           #
// #                                                                                            #
// # The results are cached by image, palette and mode, and released least recently used first, #
// # but only once the GPU has finished every frame that reads them. Screen captures (EFB       #
// # copies) are textures made by the GPU, kept apart: their image is not texture data.         #
// ##############################################################################################

#include "JUTTexture3DS.hpp"
#include "host.h"
#include <JSystem/JUtility/JUTPalette.hpp>
#include <JSystem/JUtility/JUTTexture.hpp>
#include <cstring>

namespace {
    enum {
        TF_I4 = 0x0,
        TF_I8 = 0x1,
        TF_IA4 = 0x2,
        TF_IA8 = 0x3,
        TF_RGB565 = 0x4,
        TF_RGB5A3 = 0x5,
        TF_RGBA8 = 0x6,
        TF_C4 = 0x8,
        TF_C8 = 0x9,
        TF_C14X2 = 0xA,
        TF_CMPR = 0xE,
    };

    // One cache line: a lookup reads one entry, and marks it used.
    struct alignas(32) CacheEntry {
        const ResTIMG* timg;
        const void* pixels;
        const void* palette;
        u16 format;
        u8 paletteFormat;
        u8 mode;
        u32 age;
        unsigned long frame;  // hostGfxFrameId of its last use
        void* handle;
    };

    // ##############################################################################################
    // # The texture cache                                                                          #
    // #                                                                                            #
    // # The cache entries, a hash of them for quick lookups, and the last textures used: most      #
    // # draws ask for the texture the draw before them used.                                       #
    // ##############################################################################################
    // Native model loading can expose well over 64 distinct materials before the first
    // complete frame. Keeping the cache large enough avoids repeated decode/upload churn
    // while the scene is still being assembled. 256 were too few for the Comet Observatory after
    // the Grand Star (0.14.4): with 7 MB of linear memory free, textures in use were replaced
    // and decoded again every frame, up to 3 s a frame in the map objects' draw.
    static CacheEntry sCache[1024];
    const u32 kCacheEntries = sizeof(sCache) / sizeof(sCache[0]);
    // Entry numbers (plus one) by key hash, checked against the entry: a lookup scanned all of
    // sCache (about 20 KB) for each texture unit of each material drawn, a few hundred times a
    // frame in the Comet Observatory (CIA 0.14.7). A stale or colliding slot falls back to the scan.
    static u16 sCacheIndex[2048];

    u32 cacheSlot(const void* timg, const void* pixels, u32 mode) {
        u32 h = (reinterpret_cast< u32 >(timg) >> 3) * 0x9E3779B1u ^ (reinterpret_cast< u32 >(pixels) >> 3) * 0x85EBCA6Bu ^ mode;
        return (h ^ (h >> 16)) & (sizeof(sCacheIndex) / sizeof(sCacheIndex[0]) - 1);
    }

    bool cacheMatches(const CacheEntry& e, const void* timg, const void* pixels, const void* palette, u32 format, u32 paletteFormat,
                      u32 mode) {
        return e.handle != nullptr && e.timg == timg && e.pixels == pixels && e.palette == palette && e.format == format &&
               e.paletteFormat == paletteFormat && e.mode == mode;
    }

    // ##############################################################################################
    // # Probing the index                                                                          #
    // #                                                                                            #
    // # Each key has four index slots, from its hash onwards. With one slot, two textures whose    #
    // # keys met on it took it in turn, and each lookup of the other scanned the whole cache: with #
    // # some 500 textures in 2048 slots, about 60 such pairs, each scanning 1024 entries for each  #
    // # material drawn (log of CIA 0.25.3, where applying textures and colours was the largest     #
    // # part of a material's cost). A slot is taken over when empty, when its entry is gone, or    #
    // # when that entry's own four slots do not reach it (the entry now holds another image).      #
    // ##############################################################################################
    const u32 kCacheProbes = 4;
    const u32 kCacheIndexMask = sizeof(sCacheIndex) / sizeof(sCacheIndex[0]) - 1;

    void rememberCached(const CacheEntry& e);

    // By the index alone: the scan below also finds an entry its slots have lost.
    CacheEntry* findIndexed(const void* timg, const void* pixels, const void* palette, u32 format, u32 paletteFormat, u32 mode) {
        const u32 slot = cacheSlot(timg, pixels, mode);
        for (u32 k = 0; k < kCacheProbes; k++) {
            const u32 known = sCacheIndex[(slot + k) & kCacheIndexMask];
            if (known != 0 && cacheMatches(sCache[known - 1], timg, pixels, palette, format, paletteFormat, mode)) {
                return &sCache[known - 1];
            }
        }
        return nullptr;
    }

    CacheEntry* findCached(const void* timg, const void* pixels, const void* palette, u32 format, u32 paletteFormat, u32 mode) {
        if (CacheEntry* entry = findIndexed(timg, pixels, palette, format, paletteFormat, mode)) {
            return entry;
        }
        for (u32 i = 0; i < kCacheEntries; i++) {
            if (cacheMatches(sCache[i], timg, pixels, palette, format, paletteFormat, mode)) {
                rememberCached(sCache[i]);
                return &sCache[i];
            }
        }
        return nullptr;
    }

    void rememberCached(const CacheEntry& e) {
        const u32 slot = cacheSlot(e.timg, e.pixels, e.mode);
        const u16 number = static_cast< u16 >(&e - sCache + 1);
        for (u32 k = 0; k < kCacheProbes; k++) {
            const u32 position = (slot + k) & kCacheIndexMask;
            const u16 known = sCacheIndex[position];
            if (known == 0 || known == number) {
                sCacheIndex[position] = number;
                return;
            }
            const CacheEntry& other = sCache[known - 1];
            if (other.handle == nullptr ||
                ((position - cacheSlot(other.timg, other.pixels, other.mode)) & kCacheIndexMask) >= kCacheProbes) {
                sCacheIndex[position] = number;
                return;
            }
        }
        // All four hold live keys of their own: the first is replaced (its key scans once).
        sCacheIndex[slot] = number;
    }
    // Since the last rvl3DSLogTextureStats: images decoded, the ticks spent, and cached
    // textures replaced to make room (the cache full, not memory).
    static u32 sDecodes, sReplaced;
    static u64 sDecodeTicks;
    // Decoding scratch, RGBA8: 512x512 texels (1 MB), as many as a 1024x256 font sheet. A larger
    // image is decoded at 1/2^n of its size (every 2^n-th texel, decodeImage's shift).
    const u32 kScratchTexels = 512 * 512;
    static u32 sDecoded[kScratchTexels];
    static u32 sTextureUse;
    struct CaptureEntry {
        const JUTTexture* texture;
        const void* image;  // the texture's: JUTTextures made on the screen's ResTIMG (MR::getScreenResTIMG) share it
        void* handle;
        float coeffs[4];  // hostGfxCopyToTexture's mapping: u = c0 + c1 t, v = c2 + c3 s
        u16 width, height;  // the texture's when it was captured (captureMatches)
        u8 format;
    };
    static CaptureEntry sCaptures[32];
    // Bumped whenever sCaptures changes.
    static u32 sCaptureEpoch;

    // The texture rvl3DSGetJUTTexture found last, outside the captures: particles and other
    // DirectDraw draws ask for the same texture many times in a row, and the scans of sCaptures
    // (once per vertex in rvl3DSMapJUTTextureCoord) and sCache cost more than the draw. The
    // entry is checked against its key at every use, as the scan does.
    static const JUTTexture* sLastTexture;
    static CacheEntry* sLastEntry;
    static u32 sLastCaptureEpoch;
    // The cache entries of the textures used last, by texture address: particles alternate their
    // textures from one draw to the next, and each change scanned the 1024 entries (about 80 us a
    // particle draw in the Comet Observatory, CIA 0.20.14). Checked like sLastEntry.
    struct RecentTexture {
        const JUTTexture* texture;
        CacheEntry* entry;
        u32 epoch;
    };
    static RecentTexture sRecent[64];
    RecentTexture& recentSlot(const JUTTexture* texture) {
        return sRecent[(reinterpret_cast< u32 >(texture) >> 5) & 63];
    }
    void rememberTexture(const JUTTexture* texture, CacheEntry* entry) {
        RecentTexture& slot = recentSlot(texture);
        slot.texture = texture;
        slot.entry = entry;
        slot.epoch = sCaptureEpoch;
    }

    // ##############################################################################################
    // # Memory limits                                                                              #
    // #                                                                                            #
    // # How much linear memory the cache leaves free, and how large a texture may be: smaller in   #
    // # the 96 MB of an Old 3DS.                                                                   #
    // ##############################################################################################
    // Linear memory left free for the frame's EFB copies and new textures. Without a bound the
    // cache filled the linear heap within a few seconds of Good Egg (CIA 0.10.14) and textures
    // made later failed: HUD parts and others drawn white, black or not at all.
    const unsigned long kLinearReserve = 1536 * 1024;
    const unsigned long kLinearFloor = 512 * 1024;
    const unsigned long kIdleFrames = 30;

    // Largest side kept for a texture. A model's keeps what the converter left (texreduce.py: 128, a
    // sky's or PAINTED texture's 256). Effect textures decoded here are halved down to 64 (the top
    // screen is 400x240). Layout and font images keep theirs, up to the GPU's 1024: font sheets
    // (1024x256) at 128 left the text unreadable and blurred (CIA 0.10.15).
    const u32 kModelTextureLimit = 256;
    const u32 kEffectTextureLimit = 64;
    const u32 kLayoutTextureLimit = 1024;

    // The same of the video memory (host/gfx.c, "Textures in the video memory").
    const unsigned long kVideoReserve = 1024 * 1024;

    // Frees at once the least recently used cached texture in a memory that the GPU no longer
    // reads (last used in a frame it has finished, and idleFrames before that). False when there
    // is none.
    bool evictFinishedTexture(unsigned long idleFrames = 0, int place = HOST_TEXTURE_MAIN) {
        CacheEntry* oldest = nullptr;
        if (idleFrames == 0) {
            hostGfxWaitForGpu();  // the last frame's too
        }
        const unsigned long completed = hostGfxCompletedFrameId();
        for (CacheEntry& entry : sCache) {
            if (entry.handle != nullptr && entry.frame + idleFrames <= completed &&
                (oldest == nullptr || entry.age < oldest->age) &&
                hostGfxTexturePlace(entry.handle) == place) {
                oldest = &entry;
            }
        }
        if (oldest == nullptr) {
            return false;
        }
        hostGfxTextureDestroyNow(oldest->handle);
        oldest->handle = nullptr;
        return true;
    }

    // ##########################################################################################
    // # Which textures leave                                                                   #
    // #                                                                                        #
    // # Under kLinearReserve only textures not drawn for kIdleFrames drawn frames leave, and   #
    // # under kLinearFloor any the GPU has finished with. Every finished one used to leave     #
    // # under the reserve, the last frame's too: where a scene's own textures fill the memory  #
    // # past it (the festival on an Old 3DS, 1.0 MB free), each new texture threw out all the  #
    // # others, and they were decoded again as they were drawn: up to 182 decodes in 100       #
    // # loops, and frames of 200 to 285 ms (CIA 0.25.44).                                      #
    // ##########################################################################################
    void makeTextureRoom() {
        while (hostGfxLinearFree() < kLinearReserve && evictFinishedTexture(kIdleFrames)) {
        }
        while (hostGfxLinearFree() < kLinearFloor && evictFinishedTexture()) {
        }
        while (hostGfxVideoFree() < kVideoReserve &&
               evictFinishedTexture(kIdleFrames, HOST_TEXTURE_VIDEO)) {
        }
    }

    // ##############################################################################################
    // # Decoding the GX texture formats                                                            #
    // #                                                                                            #
    // # The Wii's formats (I4, I8, IA4, IA8, RGB565, RGB5A3, RGBA8, CMPR and the palette formats   #
    // # C4, C8, C14X2), stored big-endian in tiles, decoded into RGBA8 rows; an image too large    #
    // # for the scratch is decoded at half size, then fitted to the GPU's power-of-two sizes.      #
    // ##############################################################################################
    inline u16 readBE16(const u8* p) {
        return static_cast<u16>((static_cast<u16>(p[0]) << 8) | p[1]);
    }

    inline u32 rgba(u32 r, u32 g, u32 b, u32 a) {
        return (r << 24) | (g << 16) | (b << 8) | a;
    }

    u32 decodeRGB565(u16 v) {
        u32 r = (v >> 11) & 0x1F, g = (v >> 5) & 0x3F, b = v & 0x1F;
        return rgba((r << 3) | (r >> 2), (g << 2) | (g >> 4), (b << 3) | (b >> 2), 255);
    }

    u32 decodeRGB5A3(u16 v) {
        if (v & 0x8000) {
            u32 r = (v >> 10) & 0x1F, g = (v >> 5) & 0x1F, b = v & 0x1F;
            return rgba((r << 3) | (r >> 2), (g << 3) | (g >> 2), (b << 3) | (b >> 2), 255);
        }
        u32 a = (v >> 12) & 7, r = (v >> 8) & 0xF, g = (v >> 4) & 0xF, b = v & 0xF;
        return rgba(r * 17, g * 17, b * 17, (a << 5) | (a << 2) | (a >> 1));
    }

    u32 decodeIA8(u16 v) {
        u32 i = v & 0xFF;
        return rgba(i, i, i, v >> 8);
    }

    u32 decodePalette(u16 v, u32 format) {
        if (format == 0) return decodeIA8(v);
        if (format == 1) return decodeRGB565(v);
        return decodeRGB5A3(v);
    }

    void blockSize(u32 format, u32& width, u32& height) {
        switch (format) {
        case TF_I4:
        case TF_C4:
        case TF_CMPR: width = height = 8; break;
        case TF_I8:
        case TF_IA4:
        case TF_C8: width = 8; height = 4; break;
        default: width = height = 4; break;
        }
    }

    // As the Wii's texture unit decodes CMPR (Dolphin's DecodeDXTBlock, from hardware tests): the
    // two middle colours are 3/8 blends (5 c0 + 3 c1 and 3 c0 + 5 c1, >> 3), not thirds, and the
    // transparent texel keeps the average colour with alpha 0, not black (filtering would darken
    // the edges of cut-out textures).
    void decodeCMPR(const u8* src, u32* dst, u32 stride) {
        u16 c0 = readBE16(src), c1 = readBE16(src + 2);
        u32 colors[4] = {decodeRGB565(c0), decodeRGB565(c1), 0, 0};
        const auto channel = [](u32 c, int shift) { return (c >> shift) & 0xFF; };
        if (c0 > c1) {
            for (int k = 0; k < 2; k++) {
                int w0 = k == 0 ? 5 : 3, w1 = k == 0 ? 3 : 5;
                colors[2 + k] = rgba((channel(colors[0], 24) * w0 + channel(colors[1], 24) * w1) >> 3,
                                     (channel(colors[0], 16) * w0 + channel(colors[1], 16) * w1) >> 3,
                                     (channel(colors[0], 8) * w0 + channel(colors[1], 8) * w1) >> 3, 255);
            }
        } else {
            const u32 r = (channel(colors[0], 24) + channel(colors[1], 24)) / 2, g = (channel(colors[0], 16) + channel(colors[1], 16)) / 2,
                      b = (channel(colors[0], 8) + channel(colors[1], 8)) / 2;
            colors[2] = rgba(r, g, b, 255);
            colors[3] = rgba(r, g, b, 0);
        }
        for (int y = 0; y < 4; y++) {
            u8 bits = src[4 + y];
            for (int x = 0; x < 4; x++) dst[y * stride + x] = colors[(bits >> (6 - x * 2)) & 3];
        }
    }

    // Model textures the converter stored in the GPU's own layout (texreduce.py), past the GX formats.
    const u32 kNativeFormatFirst = 0x20;
    const u32 kNativeFormatCount = 3;

    bool isNativeFormat(u32 format) {
        return format >= kNativeFormatFirst && format < kNativeFormatFirst + kNativeFormatCount;
    }

    // The levels such a texture has: those the converter left (down to 8 texels a side), or 1.
    u32 nativeLevels(const ResTIMG* timg) {
        return timg->mMipmap && timg->mImageNum > 1 ? timg->mImageNum : 1;
    }

    bool validNativeImage(u32 address, u32 format, u32 width, u32 height, u32 levels) {
        const u32 bits = format == kNativeFormatFirst ? 4 : 8;  // ETC1, then ETC1A4 and LA4
        u32 texels = 0;
        for (u32 l = 0; l < levels; l++) {
            if (width >> l < 8 || height >> l < 8) {
                return false;
            }
            texels += (width >> l) * (height >> l);
        }
        return width <= 1024 && height <= 1024 && address != 0 && hostIsValidRange(address, texels * bits / 8);
    }

    bool validImage(u32 address, u32 format, u32 width, u32 height) {
        static const u8 bitsPerPixel[16] = {4, 8, 8, 16, 16, 16, 32, 0, 4, 8, 16, 0, 0, 0, 4, 0};
        if (format >= 16 || width == 0 || height == 0 || width > 1024 || height > 1024 || bitsPerPixel[format] == 0) return false;
        u32 bytes = ((width + 7) & ~7) * ((height + 7) & ~7) * bitsPerPixel[format] / 8;
        return address != 0 && hostIsValidRange(address, bytes);
    }

    // A tile wholly inside the image, decoded straight to its place (out, rows of stride texels):
    // the same texels as decodeImage's own loops, which place and test each one.
    void decodeTile(const u8* src, u32 format, const u8* palette, u32 paletteFormat, u32* out, u32 stride) {
        switch (format) {
        case TF_CMPR:
            decodeCMPR(src, out, stride);
            decodeCMPR(src + 8, out + 4, stride);
            decodeCMPR(src + 16, out + 4 * stride, stride);
            decodeCMPR(src + 24, out + 4 * stride + 4, stride);
            return;
        case TF_RGBA8:
            for (u32 y = 0; y < 4; y++, out += stride) {
                for (u32 x = 0; x < 4; x++, src += 2) {
                    out[x] = rgba(src[1], src[32], src[33], src[0]);
                }
            }
            return;
        case TF_I4:
            for (u32 y = 0; y < 8; y++, out += stride) {
                for (u32 x = 0; x < 8; x += 2) {
                    const u32 v = *src++;
                    out[x] = (v >> 4) * 0x11111111u;
                    out[x + 1] = (v & 0xF) * 0x11111111u;
                }
            }
            return;
        case TF_I8:
            for (u32 y = 0; y < 4; y++, out += stride) {
                for (u32 x = 0; x < 8; x++) {
                    out[x] = *src++ * 0x01010101u;
                }
            }
            return;
        case TF_IA4:
            for (u32 y = 0; y < 4; y++, out += stride) {
                for (u32 x = 0; x < 8; x++) {
                    const u32 v = *src++;
                    out[x] = (v & 0xF) * 0x11111100u + (v >> 4) * 0x11u;
                }
            }
            return;
        case TF_C4:
            for (u32 y = 0; y < 8; y++, out += stride) {
                for (u32 x = 0; x < 8; x += 2) {
                    const u32 v = *src++;
                    out[x] = decodePalette(readBE16(palette + (v >> 4) * 2), paletteFormat);
                    out[x + 1] = decodePalette(readBE16(palette + (v & 0xF) * 2), paletteFormat);
                }
            }
            return;
        case TF_C8:
            for (u32 y = 0; y < 4; y++, out += stride) {
                for (u32 x = 0; x < 8; x++) {
                    out[x] = decodePalette(readBE16(palette + *src++ * 2), paletteFormat);
                }
            }
            return;
        default:
            for (u32 y = 0; y < 4; y++, out += stride) {
                for (u32 x = 0; x < 4; x++, src += 2) {
                    const u16 v = readBE16(src);
                    out[x] = format == TF_IA8      ? decodeIA8(v)
                             : format == TF_RGB565 ? decodeRGB565(v)
                             : format == TF_RGB5A3 ? decodeRGB5A3(v)
                             : format == TF_C14X2  ? decodePalette(readBE16(palette + (v & 0x3FFF) * 2), paletteFormat)
                                                   : rgba(255, 0, 255, 255);
                }
            }
        }
    }

    void decodeImage(const u8* src, u32 width, u32 height, u32 format, const u8* palette, u32 paletteFormat, u32* dst, u32 shift = 0) {
        // Texel (x, y) of the image, kept when both are multiples of 2^shift.
        const u32 mask = (1u << shift) - 1, outWidth = (width + mask) >> shift;
        auto store = [&](u32 x, u32 y, u32 color) {
            if (((x | y) & mask) == 0) dst[(y >> shift) * outWidth + (x >> shift)] = color;
        };
        u32 blockW, blockH;
        blockSize(format, blockW, blockH);
        for (u32 by = 0; by < height; by += blockH) {
            for (u32 bx = 0; bx < width; bx += blockW) {
                if (shift == 0 && bx + blockW <= width && by + blockH <= height) {
                    decodeTile(src, format, palette, paletteFormat, dst + by * width + bx, width);
                    src += format == TF_RGBA8 ? 64 : 32;
                    continue;
                }
                if (format == TF_CMPR) {
                    for (u32 sub = 0; sub < 4; sub++) {
                        u32 sx = bx + (sub & 1) * 4, sy = by + (sub >> 1) * 4, block[16];
                        decodeCMPR(src, block, 4);
                        src += 8;
                        for (u32 y = 0; y < 4; y++) for (u32 x = 0; x < 4; x++)
                            if (sx + x < width && sy + y < height) store(sx + x, sy + y, block[y * 4 + x]);
                    }
                    continue;
                }
                if (format == TF_RGBA8) {
                    for (u32 i = 0; i < 16; i++) {
                        u32 x = bx + (i & 3), y = by + (i >> 2);
                        if (x < width && y < height) store(x, y, rgba(src[i * 2 + 1], src[32 + i * 2], src[32 + i * 2 + 1], src[i * 2]));
                    }
                    src += 64;
                    continue;
                }
                for (u32 y = 0; y < blockH; y++) for (u32 x = 0; x < blockW; x++) {
                    u32 color;
                    switch (format) {
                    case TF_I4: { u8 v = src[(y * blockW + x) / 2]; u32 i = ((x & 1) ? (v & 0xF) : (v >> 4)) * 17; color = rgba(i, i, i, i); break; }
                    case TF_I8: { u32 i = src[y * blockW + x]; color = rgba(i, i, i, i); break; }
                    case TF_IA4: { u8 v = src[y * blockW + x]; u32 i = (v & 0xF) * 17; color = rgba(i, i, i, (v >> 4) * 17); break; }
                    case TF_IA8: color = decodeIA8(readBE16(src + (y * blockW + x) * 2)); break;
                    case TF_RGB565: color = decodeRGB565(readBE16(src + (y * blockW + x) * 2)); break;
                    case TF_RGB5A3: color = decodeRGB5A3(readBE16(src + (y * blockW + x) * 2)); break;
                    case TF_C4: { u8 v = src[(y * blockW + x) / 2]; u32 i = (x & 1) ? (v & 0xF) : (v >> 4); color = decodePalette(readBE16(palette + i * 2), paletteFormat); break; }
                    case TF_C8: color = decodePalette(readBE16(palette + src[y * blockW + x] * 2), paletteFormat); break;
                    case TF_C14X2: { u32 i = readBE16(src + (y * blockW + x) * 2) & 0x3FFF; color = decodePalette(readBE16(palette + i * 2), paletteFormat); break; }
                    default: color = rgba(255, 0, 255, 255); break;
                    }
                    if (bx + x < width && by + y < height) store(bx + x, by + y, color);
                }
                src += 32;
            }
        }
    }

    // An I8 image of whole tiles at half its size, in one reading: the same texels as decodeImage
    // and one turn of fitImage. The snow of a planet changes such an image at every step.
    void decodeHalfI8(const u8* src, u32 width, u32 height, u32* dst) {
        const u32 half = width / 2;
        for (u32 y = 0; y < height; y += 4, dst += 2 * half) {
            for (u32 x = 0; x < half; x += 4, src += 32) {
                for (u32 k = 0; k < 4; k++) {
                    const u8* p = src + 2 * k;
                    dst[x + k] = ((p[0] + p[1] + p[8] + p[9] + 2) >> 2) * 0x01010101u;
                    dst[x + k + half] = ((p[16] + p[17] + p[24] + p[25] + 2) >> 2) * 0x01010101u;
                }
            }
        }
    }

    // Decodes the image into sDecoded, at half size as many times as the scratch needs; width and
    // height become the decoded size. limit: the largest side fitImage will leave.
    void decodeToScratch(const u8* src, u32& width, u32& height, u32 format, const u8* palette, u32 paletteFormat,
                         u32 limit = 1024) {
        const u64 start = hostGetTick();
        sDecodes++;
        if (format == TF_I8 && (width > limit || height > limit) && width > 8 && height > 8 &&
            width % 8 == 0 && height % 4 == 0 && width * height <= kScratchTexels) {
            decodeHalfI8(src, width, height, sDecoded);
            width /= 2;
            height /= 2;
            sDecodeTicks += hostGetTick() - start;
            return;
        }
        u32 shift = 0;
        while ((((width + (1u << shift) - 1) >> shift) * ((height + (1u << shift) - 1) >> shift)) > kScratchTexels) shift++;
        decodeImage(src, width, height, format, palette, paletteFormat, sDecoded, shift);
        width = (width + (1u << shift) - 1) >> shift;
        height = (height + (1u << shift) - 1) >> shift;
        sDecodeTicks += hostGetTick() - start;
    }

    // Halves the image until neither side is above limit, then stretches it to its power-of-two size.
    void fitImage(u32* pixels, u32& width, u32& height, u32& potWidth, u32& potHeight, u32 limit) {
        while ((width > limit || height > limit) && potWidth > 8 && potHeight > 8) {
            u32 newWidth = (width + 1) / 2, newHeight = (height + 1) / 2;
            for (u32 y = 0; y < newHeight; y++) {
                const u32* row0 = pixels + y * 2 * width;
                const u32* row1 = pixels + (y * 2 + 1 < height ? y * 2 + 1 : y * 2) * width;
                for (u32 x = 0; x < newWidth; x++) {
                    u32 x0 = x * 2, x1 = x * 2 + 1 < width ? x * 2 + 1 : x * 2;
                    u32 a = row0[x0], b = row0[x1], c = row1[x0], d = row1[x1], out = 0;
                    for (u32 shift = 0; shift < 32; shift += 8) {
                        u32 sum = ((a >> shift) & 255) + ((b >> shift) & 255) + ((c >> shift) & 255) + ((d >> shift) & 255);
                        out |= ((sum + 2) / 4) << shift;
                    }
                    pixels[y * newWidth + x] = out;
                }
            }
            width = newWidth; height = newHeight; potWidth >>= 1; potHeight >>= 1;
        }
        if (width == potWidth && height == potHeight) return;
        // The new sizes are powers of 2, so shifts: the ARM11 has no division, and one a texel took
        // most of a 400x320 picture's 65 ms. A row stretched from the same one as the row below it
        // is a copy of that row.
        const u32 shiftX = __builtin_ctz(potWidth), shiftY = __builtin_ctz(potHeight);
        u32 rowBelow = ~0u;
        for (u32 y = potHeight; y-- > 0;) {
            const u32 row = y * height >> shiftY;
            u32* dst = pixels + y * potWidth;
            if (row == rowBelow) {
                std::memcpy(dst, dst + potWidth, potWidth * sizeof(u32));
                continue;
            }
            rowBelow = row;
            const u32* src = pixels + row * width;
            for (u32 x = potWidth; x-- > 0;) dst[x] = src[x * width >> shiftX];
        }
        width = potWidth; height = potHeight;
    }
}

// ##############################################################################################
// # For other users                                                                            #
// #                                                                                            #
// # The decoding scratch for other code, and freeing cached textures for the movie decoder     #
// # (host/movie.c).                                                                            #
// ##############################################################################################
u32* rvl3DSTextureScratch() {
    return sDecoded;
}

// Frees cached textures the GPU no longer reads, oldest first, until bytes of linear memory are
// free or none is left (they are decoded again when drawn). For the movie decoder (movie.c).
extern "C" void rvl3DSFreeTextureMemory(unsigned long bytes) {
    while (hostGfxLinearFree() < bytes && evictFinishedTexture()) {
    }
}

// Frees the oldest cached texture the GPU no longer reads; 0 when there is none. Free linear
// memory in total is not enough for the movie decoder, which needs each buffer in one piece:
// movie.c frees one texture at a time until the buffer can be allocated (CIA 0.21.1, 4.1 MB free
// but no 1.9 MB block: "decoder not started").
extern "C" int rvl3DSFreeOneTexture(void) {
    return evictFinishedTexture() ? 1 : 0;
}

namespace {
    struct TexObj3DS {
        void* image;
        u16 width, height;
        u8 format, wrapS, wrapT, mipmap;
        u8 minFilter, magFilter, biasClamp, edgeLod, anisotropy, tlut, pad[2];
        f32 minLod, maxLod, lodBias;
    };
    static_assert(sizeof(TexObj3DS) <= sizeof(GXTexObj), "TexObj3DS must fit in a GXTexObj");
    // Uploads sDecoded after makeTextureRoom, evicting finished textures when the
    // upload does not fit.
    void* createTexture(u32 width, u32 height, u32 potWidth, u32 potHeight, u32 mode) {
        makeTextureRoom();
        for (;;) {
            void* handle = hostGfxTextureCreate(reinterpret_cast<const unsigned long*>(sDecoded), width, height, potWidth, potHeight,
                                                mode & 3, (mode >> 2) & 3, (mode >> 4) & 1, (mode >> 5) & 1);
            if (handle != nullptr || !evictFinishedTexture()) {
                return handle;
            }
        }
    }

    // ##############################################################################################
    // # Textures with their own mipmaps                                                            #
    // #                                                                                            #
    // # The few model textures the converter leaves with their mipmaps (texreduce.MIPMAPPED: their #
    // # small levels are not the large one halved, Beach Bowl's sea is clear near and blue far)    #
    // # are decoded level by level and uploaded with all of them (host/gfx.c,                      #
    // # hostGfxTextureCreateMipmap), with the Wii's filter between levels and its LOD bias. Levels #
    // # over the size limit are left out: the GPU picks its level by the texels a pixel covers, so #
    // # level n of the smaller texture is level n + 1 of the whole one, as on the Wii.             #
    // # Those the converter stored as ETC1 (texreduce.PAINTED) are copied, all levels at once.  #
    // ##############################################################################################
    // The Wii draws 640x456 pixels, the 3DS 400x240: a 3DS pixel covers 1.6 to 1.9 times the texels
    // and the GPU would pick a level about 0.8 smaller than GX for the same view.
    const f32 kScreenLodBias = -0.8f;

    f32 lodBias(const ResTIMG* timg) {
        return timg->mLodBias * 0.01f + kScreenLodBias;
    }

    bool mipLinear(const ResTIMG* timg) {
        return timg->mMinType == GX_NEAR_MIP_LIN || timg->mMinType == GX_LIN_MIP_LIN;
    }

    // The levels to upload of a texture with mipmaps: skip, those left out above limit, and levels,
    // those kept down to 8 texels a side. False when the texture has no mipmaps to keep.
    bool mipmapLevels(const ResTIMG* timg, u32 address, u32 limit, u32& skip, u32& levels) {
        const u32 width = timg->mWidth, height = timg->mHeight, format = timg->mFormat;
        if (!timg->mMipmap || timg->mImageNum < 2 || timg->mMinType < GX_NEAR_MIP_NEAR || format == TF_C4 || format == TF_C8 ||
            format == TF_C14X2 || isNativeFormat(format) || (width & (width - 1)) != 0 || (height & (height - 1)) != 0) {
            return false;
        }
        skip = 0;
        while ((width >> skip) > limit || (height >> skip) > limit) skip++;
        levels = 0;
        u32 texels = 0, bytes = 0;
        for (u32 l = 0; l < timg->mImageNum && (width >> l) >= 8 && (height >> l) >= 8; l++) {
            bytes += rvl3DSTexBufferSize(width >> l, height >> l, format);
            if (l >= skip) {
                levels++;
                texels += (width >> l) * (height >> l);
            }
        }
        return levels >= 2 && texels <= kScratchTexels && hostIsValidRange(address, bytes);
    }

    // As createTexture, for an image already in the GPU's layout: nothing to decode or encode, only
    // copied. Encoding ETC1 here took tens of milliseconds a texture, in the draw: with 123 new ones
    // at once, the stop on the bridge to Good Egg's DiskGardenPlanet (CIA 0.18.8 log).
    void* createNativeTexture(const ResTIMG* timg, const void* image, u32 mode) {
        const u64 start = hostGetTick();
        sDecodes++;
        makeTextureRoom();
        void* handle;
        do {
            handle = hostGfxTextureCreateNative(image, timg->mFormat - kNativeFormatFirst, timg->mWidth, timg->mHeight, nativeLevels(timg),
                                                mode & 3, (mode >> 2) & 3, (mode >> 4) & 1, (mode >> 5) & 1, mipLinear(timg), lodBias(timg));
        } while (handle == nullptr && evictFinishedTexture());
        sDecodeTicks += hostGetTick() - start;
        return handle;
    }

    void* createMipmapTexture(const ResTIMG* timg, const u8* image, u32 skip, u32 levels, u32 mode) {
        const u64 start = hostGetTick();
        sDecodes++;
        const u32 format = timg->mFormat;
        u32* dst = sDecoded;
        for (u32 l = 0; l < skip + levels; l++) {
            const u32 w = timg->mWidth >> l, h = timg->mHeight >> l;
            if (l >= skip) {
                decodeImage(image, w, h, format, nullptr, 0, dst);
                dst += w * h;
            }
            image += rvl3DSTexBufferSize(w, h, format);
        }
        sDecodeTicks += hostGetTick() - start;
        makeTextureRoom();
        void* handle;
        do {
            handle = hostGfxTextureCreateMipmap(reinterpret_cast< const unsigned long* >(sDecoded), timg->mWidth >> skip, timg->mHeight >> skip,
                                                levels, mode & 3, (mode >> 2) & 3, (mode >> 4) & 1, (mode >> 5) & 1, mipLinear(timg), lodBias(timg));
        } while (handle == nullptr && evictFinishedTexture());
        return handle;
    }
}  // namespace

// ##############################################################################################
// # GX texture objects                                                                         #
// #                                                                                            #
// # GXTexObj kept as data (the image, size, format and sampling), since GX itself is not part  #
// # of the 3DS build, and the texture buffer sizes the game computes.                          #
// ##############################################################################################
void rvl3DSInitTexObj(GXTexObj* obj, void* image, u16 width, u16 height, u32 format, u32 wrapS, u32 wrapT, bool mipmap, u32 tlut) {
    TexObj3DS* t = reinterpret_cast< TexObj3DS* >(obj);
    memset(obj, 0, sizeof(GXTexObj));
    t->image = image;
    t->width = width;
    t->height = height;
    t->format = static_cast< u8 >(format);
    t->wrapS = static_cast< u8 >(wrapS);
    t->wrapT = static_cast< u8 >(wrapT);
    t->mipmap = mipmap;
    t->tlut = static_cast< u8 >(tlut);
    t->minFilter = t->magFilter = GX_LINEAR;  // GXInitTexObj's defaults
    t->edgeLod = 1;
    t->maxLod = mipmap ? 10.0f : 0.0f;
}

void rvl3DSInitTexObjLOD(GXTexObj* obj, u32 minFilter, u32 magFilter, f32 minLod, f32 maxLod, f32 lodBias, bool biasClamp, bool edgeLod,
                         u32 anisotropy) {
    TexObj3DS* t = reinterpret_cast< TexObj3DS* >(obj);
    t->minFilter = static_cast< u8 >(minFilter);
    t->magFilter = static_cast< u8 >(magFilter);
    t->minLod = minLod;
    t->maxLod = maxLod;
    t->lodBias = lodBias;
    t->biasClamp = biasClamp;
    t->edgeLod = edgeLod;
    t->anisotropy = static_cast< u8 >(anisotropy);
}

void rvl3DSGetTexObjAll(const GXTexObj* obj, void** image, u16* width, u16* height, GXTexFmt* format, GXTexWrapMode* wrapS,
                        GXTexWrapMode* wrapT, GXBool* mipmap) {
    const TexObj3DS* t = reinterpret_cast< const TexObj3DS* >(obj);
    *image = t->image;
    *width = t->width;
    *height = t->height;
    *format = static_cast< GXTexFmt >(t->format);
    *wrapS = static_cast< GXTexWrapMode >(t->wrapS);
    *wrapT = static_cast< GXTexWrapMode >(t->wrapT);
    *mipmap = t->mipmap;
}

void rvl3DSGetTexObjLODAll(const GXTexObj* obj, GXTexFilter* minFilter, GXTexFilter* magFilter, f32* minLod, f32* maxLod, f32* lodBias,
                           GXBool* biasClamp, GXBool* edgeLod, GXAnisotropy* anisotropy) {
    const TexObj3DS* t = reinterpret_cast< const TexObj3DS* >(obj);
    *minFilter = static_cast< GXTexFilter >(t->minFilter);
    *magFilter = static_cast< GXTexFilter >(t->magFilter);
    *minLod = t->minLod;
    *maxLod = t->maxLod;
    *lodBias = t->lodBias;
    *biasClamp = t->biasClamp;
    *edgeLod = t->edgeLod;
    *anisotropy = static_cast< GXAnisotropy >(t->anisotropy);
}

u32 rvl3DSGetTexObjTlut(const GXTexObj* obj) {
    return reinterpret_cast< const TexObj3DS* >(obj)->tlut;
}

// GXGetTexBufferSize without mipmaps (RVL_SDK GXTexture.c): whole 32-byte tiles (64 for RGBA8 and
// Z24X8) of 8x8, 8x4 or 4x4 texels by bits per texel.
u32 rvl3DSTexBufferSize(u16 width, u16 height, u32 format) {
    u32 shiftX = 0, shiftY = 0;
    switch (format) {
    case GX_TF_C4: case GX_TF_I4: case GX_TF_CMPR: case GX_CTF_R4: case GX_CTF_Z4:
        shiftX = 3; shiftY = 3;
        break;
    case GX_TF_C8: case GX_TF_I8: case GX_TF_IA4: case GX_TF_A8: case GX_TF_Z8: case GX_CTF_RA4: case GX_CTF_R8:
    case GX_CTF_G8: case GX_CTF_B8: case GX_CTF_Z8M: case GX_CTF_Z8L:
        shiftX = 3; shiftY = 2;
        break;
    case GX_TF_C14X2: case GX_TF_IA8: case GX_TF_RGB565: case GX_TF_RGB5A3: case GX_TF_RGBA8: case GX_TF_Z16:
    case GX_TF_Z24X8: case GX_CTF_RA8: case GX_CTF_RG8: case GX_CTF_GB8: case GX_CTF_Z16L:
        shiftX = 2; shiftY = 2;
        break;
    default:
        break;
    }
    const u32 tileBytes = format == GX_TF_RGBA8 || format == GX_TF_Z24X8 ? 64 : 32;
    return ((width + (1u << shiftX) - 1) >> shiftX) * ((height + (1u << shiftY) - 1) >> shiftY) * tileBytes;
}

// A texture captured from the screen (rvl3DSCaptureJUTTexture): its image is not texture data.

// ##############################################################################################
// # Looking up textures                                                                        #
// #                                                                                            #
// # A JUTTexture's GPU texture: a capture's when it is one, else the cached one, decoded and   #
// # uploaded on first use. A texture whose image changes is invalidated.                       #
// ##############################################################################################

// ##############################################################################################
// # Captures whose texture is gone                                                             #
// #                                                                                            #
// # A capture is known by its texture's address and image. Textures of the image effects live  #
// # in the scene heap, which is released whole at the end of the scene: no destructor runs, so #
// # their captures stayed here. A texture of a later scene made at the same address (the       #
// # spider web's thread in Space Junk) was then drawn as that old capture, with its            #
// # coordinates turned for the sideways screen copy: the web showed in broken dashes. A        #
// # capture now also keeps its texture's size and format, and counts only while they still     #
// # match; one that does not is dropped.                                                       #
// ##############################################################################################
static bool captureMatchesTIMG(const CaptureEntry& capture, const ResTIMG* timg) {
    return timg != nullptr && capture.width == timg->mWidth && capture.height == timg->mHeight && capture.format == timg->mFormat;
}

// Drops a capture whose texture is gone (released with its whole heap, so no destructor ran).
static void forgetCapture(CaptureEntry& capture) {
    if (capture.handle != nullptr) {
        hostGfxTextureDestroy(capture.handle);
    }
    std::memset(&capture, 0, sizeof(capture));
    sCaptureEpoch++;
}

static bool captureMatches(CaptureEntry& capture, const JUTTexture* texture) {
    if (texture == nullptr || capture.handle == nullptr || capture.texture == nullptr) {
        return false;
    }
    if (capture.texture != texture && (texture->mImage == nullptr || capture.image != texture->mImage)) {
        return false;
    }
    if (captureMatchesTIMG(capture, texture->mTIMG)) {
        return true;
    }
    forgetCapture(capture);
    return false;
}

bool rvl3DSIsEfbCopy(const JUTTexture* texture) {
    if (texture == nullptr) return false;
    for (CaptureEntry& capture : sCaptures) {
        if (capture.texture == texture && captureMatches(capture, texture)) return true;
    }
    return false;
}

// ##############################################################################################
// # Captures whose format has no alpha                                                         #
// #                                                                                            #
// # A capture here is the render target's RGBA8, alpha included: the clear's 0 and whatever    #
// # the materials wrote. The Wii copies into the texture's own format, and an RGB565 texel     #
// # reads with alpha 255. The screen capture is RGB565 (CaptureScreenDirector), so drawn by a  #
// # J2DPicture it was nearly transparent over the blue clear colour: the closing wipe into a   #
// # planetarium and the lives count after a fall showed blue (owner, 8 Nov). Also true for a   #
// # JUTTexture made on the captured texture's image (MR::getScreenResTIMG).                    #
// ##############################################################################################
bool rvl3DSIsOpaqueCapture(const JUTTexture* texture) {
    if (texture == nullptr || texture->mTIMG == nullptr || texture->mTIMG->mFormat != GX_TF_RGB565) return false;
    for (CaptureEntry& capture : sCaptures) {
        if (captureMatches(capture, texture)) return true;
    }
    return false;
}

void rvl3DSInvalidateJUTTexture(const JUTTexture* texture) {
    if (texture == nullptr) return;
    for (CaptureEntry& capture : sCaptures) {
        if (capture.texture == texture) {
            if (capture.handle != nullptr) {
                hostGfxTextureDestroy(capture.handle);
            }
            std::memset(&capture, 0, sizeof(capture));
            sCaptureEpoch++;
        }
    }
    for (CacheEntry& entry : sCache) {
        if (entry.handle != nullptr && entry.timg == texture->mTIMG && entry.pixels == texture->mImage) {
            hostGfxTextureDestroy(entry.handle);
            std::memset(&entry, 0, sizeof(entry));
        }
    }
}

void rvl3DSInvalidateTextureImage(const void* image) {
    if (image == nullptr) return;
    for (CacheEntry& entry : sCache) {
        if (entry.handle != nullptr && entry.pixels == image) {
            hostGfxTextureDestroy(entry.handle);
            std::memset(&entry, 0, sizeof(entry));
        }
    }
    sLastTexture = nullptr;
    std::memset(sRecent, 0, sizeof(sRecent));
}

void* rvl3DSGetJUTTexture(const JUTTexture* texture) {
    if (texture == nullptr || !hostIsValidRange(reinterpret_cast<u32>(texture), sizeof(*texture))) return nullptr;
    CacheEntry* known = texture == sLastTexture && sLastCaptureEpoch == sCaptureEpoch ? sLastEntry : nullptr;
    if (known == nullptr) {
        const RecentTexture& recent = recentSlot(texture);
        known = recent.texture == texture && recent.epoch == sCaptureEpoch ? recent.entry : nullptr;
    }
    if (known != nullptr) {
        CacheEntry& entry = *known;
        const JUTPalette* palette = texture->mPalette;
        const u32 format = entry.format;
        const bool indexed = format == TF_C4 || format == TF_C8 || format == TF_C14X2;
        const void* paletteData = indexed && palette != nullptr ? palette->mColorTable : nullptr;
        const u32 mode = (texture->mWrapS & 3) | ((texture->mWrapT & 3) << 2) | ((texture->mMagType & 1) << 4) | ((texture->mMinType & 1) << 5);
        if (entry.handle != nullptr && entry.timg == texture->mTIMG && entry.pixels == texture->mImage && entry.timg != nullptr &&
            entry.format == texture->mTIMG->mFormat && entry.palette == paletteData &&
            entry.paletteFormat == (indexed && palette != nullptr ? palette->mFormat : 0) && entry.mode == mode) {
            entry.age = ++sTextureUse;
            entry.frame = hostGfxFrameId();
            sLastTexture = texture;
            sLastEntry = known;
            sLastCaptureEpoch = sCaptureEpoch;
            return entry.handle;
        }
        sLastTexture = nullptr;
    }
    for (CaptureEntry& capture : sCaptures) {
        if (captureMatches(capture, texture)) {
            return capture.handle;
        }
    }
    if (texture->mTIMG == nullptr || !hostIsValidRange(reinterpret_cast<u32>(texture->mTIMG), sizeof(*texture->mTIMG)) ||
        texture->mImage == nullptr || rvl3DSIsEfbCopy(texture)) return nullptr;
    const ResTIMG* timg = texture->mTIMG;
    const u32 width = timg->mWidth, height = timg->mHeight, format = timg->mFormat;
    const u32 address = reinterpret_cast<u32>(texture->mImage);
    const JUTPalette* palette = texture->mPalette;
    const bool indexed = format == TF_C4 || format == TF_C8 || format == TF_C14X2;
    const bool native = isNativeFormat(format);
    if (native ? !validNativeImage(address, format, width, height, nativeLevels(timg)) : !validImage(address, format, width, height)) return nullptr;
    if (indexed) {
        if (palette == nullptr || !hostIsValidRange(reinterpret_cast<u32>(palette), sizeof(*palette)) ||
            palette->mColorTable == nullptr || palette->mLutNum == 0 ||
            !hostIsValidRange(reinterpret_cast<u32>(palette->mColorTable), palette->mLutNum * sizeof(u16))) {
            return nullptr;
        }
    }

    const void* paletteData = indexed ? palette->mColorTable : nullptr;
    const u32 paletteFormat = indexed ? palette->mFormat : 0;
    const u32 mode = (texture->mWrapS & 3) | ((texture->mWrapT & 3) << 2) | ((texture->mMagType & 1) << 4) | ((texture->mMinType & 1) << 5);
    for (CacheEntry& entry : sCache) {
        if (entry.handle != nullptr && entry.timg == timg && entry.pixels == texture->mImage && entry.palette == paletteData &&
            entry.format == format && entry.paletteFormat == paletteFormat && entry.mode == mode) {
            entry.age = ++sTextureUse;
            entry.frame = hostGfxFrameId();
            sLastTexture = texture;
            sLastEntry = &entry;
            sLastCaptureEpoch = sCaptureEpoch;
            rememberTexture(texture, &entry);
            return entry.handle;
        }
    }
    CacheEntry* slot = nullptr;
    for (CacheEntry& entry : sCache) {
        if (entry.handle == nullptr) { slot = &entry; break; }
        if (slot == nullptr || entry.age < slot->age) slot = &entry;
    }
    if (slot == nullptr) {
        return nullptr;
    }
    if (slot->handle != nullptr) {
        sReplaced++;
        hostGfxTextureDestroy(slot->handle);
        slot->handle = nullptr;
    }

    void* handle;
    if (native) {
        handle = createNativeTexture(timg, texture->mImage, mode);
    } else {
        const u8* paletteBytes = indexed ? reinterpret_cast<const u8*>(paletteData) : nullptr;
        u32 decodedWidth = width, decodedHeight = height;
        const u32 limit = kEffectTextureLimit;
        decodeToScratch(reinterpret_cast<const u8*>(address), decodedWidth, decodedHeight, format, paletteBytes, paletteFormat,
                        limit);
        u32 potWidth = 8, potHeight = 8;
        while (potWidth < decodedWidth) potWidth <<= 1;
        while (potHeight < decodedHeight) potHeight <<= 1;
        u32 uploadWidth = decodedWidth, uploadHeight = decodedHeight;
        fitImage(sDecoded, uploadWidth, uploadHeight, potWidth, potHeight, limit);
        handle = createTexture(uploadWidth, uploadHeight, potWidth, potHeight, mode);
    }
    if (handle == nullptr) return nullptr;
    slot->timg = timg;
    slot->pixels = texture->mImage;
    slot->palette = paletteData;
    slot->format = format;
    slot->paletteFormat = paletteFormat;
    slot->mode = mode;
    slot->age = ++sTextureUse;
    slot->frame = hostGfxFrameId();
    slot->handle = handle;
    sLastTexture = texture;
    sLastEntry = slot;
    sLastCaptureEpoch = sCaptureEpoch;
    rememberTexture(texture, slot);
    return handle;
}

// ##############################################################################################
// # Screen captures                                                                            #
// #                                                                                            #
// # JUTTexture::capture on the Wii copies the frame buffer into the texture; here the GPU      #
// # copies its render target (host/gfx.c, hostGfxCopyToTexture), and texture coordinates over  #
// # the capture are mapped onto the copy, which is stored on its side.                         #
// ##############################################################################################
void rvl3DSCaptureJUTTexture(JUTTexture* texture) {
    rvl3DSCaptureJUTTextureRegion(texture, 0.0f, 0.0f, 640.0f, 456.0f);
}

void rvl3DSMapJUTTextureCoord(const JUTTexture* texture, f32 s, f32 t, f32& u, f32& v) {
    if (texture == sLastTexture && texture != nullptr && sLastCaptureEpoch == sCaptureEpoch) {
        u = s;  // not a capture (sLastTexture)
        v = t;
        return;
    }
    for (CaptureEntry& capture : sCaptures) {
        if (captureMatches(capture, texture)) {
            u = capture.coeffs[0] + capture.coeffs[1] * t;
            v = capture.coeffs[2] + capture.coeffs[3] * s;
            return;
        }
    }
    u = s;
    v = t;
}

// Whether the last rvl3DSCaptureJUTTextureRegion copied anything (rvl3DSLastCaptureDone).
static bool sLastCaptureDone;

bool rvl3DSLastCaptureDone() {
    return sLastCaptureDone;
}

static void captureRegion(JUTTexture* texture, f32 x0, f32 y0, f32 x1, f32 y1, bool rgb565);

void rvl3DSCaptureJUTTextureRegion(JUTTexture* texture, f32 x0, f32 y0, f32 x1, f32 y1) {
    captureRegion(texture, x0, y0, x1, y1, false);
}

void rvl3DSCaptureJUTTextureRegionRgb565(JUTTexture* texture, f32 x0, f32 y0, f32 x1, f32 y1) {
    captureRegion(texture, x0, y0, x1, y1, true);
}

static void captureRegion(JUTTexture* texture, f32 x0, f32 y0, f32 x1, f32 y1, bool rgb565) {
    sLastCaptureDone = false;
    if (texture == nullptr) {
        return;
    }
    CaptureEntry* slot = nullptr;
    for (CaptureEntry& capture : sCaptures) {
        if (capture.texture == texture) {
            slot = &capture;
            break;
        }
        if (slot == nullptr && capture.texture == nullptr) {
            slot = &capture;
        }
    }

    // ##############################################################################################
    // # A capture copies into its own texture again                                                #
    // #                                                                                            #
    // # The texture's last copy is passed for reuse: the GPU runs the copy after the draws queued  #
    // # before it, so draws that read the last image still see it. A new texture each time kept    #
    // # two of them in a frame (the old one is freed when the next frame begins). The bloom's two  #
    // # full-screen copies of 512 KB each then could not be made in scenes with little linear      #
    // # memory left, and the bloom drew an image of earlier frames: blurred copies of the scene in #
    // # Dino Piranha's galaxy, green stripes carried from Battlerock into the Observatory (tester  #
    // # report, 7 Nov 2026).                                                                       #
    // ##############################################################################################
    void* reuse = slot != nullptr && slot->texture == texture ? slot->handle : nullptr;
    float coeffs[4];
    // Null in a frame the renderer skips (or with the command queue full): no copy, and the
    // texture keeps the image of its last capture.
    void* handle = rgb565 ? hostGfxCaptureToTextureRgb565(reuse, x0, y0, x1, y1, coeffs) : hostGfxCaptureToTexture(reuse, x0, y0, x1, y1, coeffs);
    if (handle == nullptr) {
        return;
    }
    sLastCaptureDone = true;
    if (slot == nullptr) {
        slot = &sCaptures[0];
        if (slot->handle != nullptr) {
            hostGfxTextureDestroy(slot->handle);
        }
    } else if (slot->handle != nullptr && slot->handle != handle && slot->handle != reuse) {
        // (A reused texture of another size was released by hostGfxCaptureToTexture.)
        hostGfxTextureDestroy(slot->handle);
    }
    slot->texture = texture;
    slot->image = texture->mImage;
    slot->handle = handle;
    slot->width = texture->mTIMG != nullptr ? texture->mTIMG->mWidth : 0;
    slot->height = texture->mTIMG != nullptr ? texture->mTIMG->mHeight : 0;
    slot->format = texture->mTIMG != nullptr ? texture->mTIMG->mFormat : 0;
    for (int c = 0; c < 4; c++) {
        slot->coeffs[c] = coeffs[c];
    }
    // On the Wii a copy writes the image itself, so the last copy into an image is the one every
    // texture on it shows. An older entry kept for the same image (another texture, freed with its
    // scene's heap) came first in the scans and hid this one: the Observatory's map board stayed
    // blank after a game over and a return to the title (AppleBerries, release 0.24.1).
    for (CaptureEntry& capture : sCaptures) {
        if (&capture != slot && capture.image != nullptr && capture.image == slot->image) {
            if (capture.handle != nullptr) {
                hostGfxTextureDestroy(capture.handle);
            }
            std::memset(&capture, 0, sizeof(capture));
        }
    }
    sCaptureEpoch++;
}

void rvl3DSDumpJUTTextureCapture(const JUTTexture* texture, const char* path) {
    for (CaptureEntry& capture : sCaptures) {
        if (captureMatches(capture, texture)) {
            hostGfxDumpTexture(capture.handle, path);
            return;
        }
    }
}

// The images of the captures there are, made again when sCaptureEpoch changes: every texture of
// every native draw asks for its capture, few have one, and sCaptures spans 36 cache lines.
static const void* sCaptureImages[32];
static u32 sCaptureImageCount, sCaptureImagesEpoch = ~0u;

void* rvl3DSGetNativeTIMGCapture(const ResTIMG* timg, f32* coeffs) {
    if (timg == nullptr) return nullptr;
    const u8* image = reinterpret_cast<const u8*>(timg) + (timg->mImageDataOffset ? timg->mImageDataOffset : 0x20);
    if (sCaptureImagesEpoch != sCaptureEpoch) {
        sCaptureImagesEpoch = sCaptureEpoch;
        sCaptureImageCount = 0;
        for (const CaptureEntry& capture : sCaptures) {
            if (capture.handle != nullptr) {
                sCaptureImages[sCaptureImageCount++] = capture.image;
            }
        }
    }
    u32 found = 0;
    while (found < sCaptureImageCount && sCaptureImages[found] != image) {
        found++;
    }
    if (found == sCaptureImageCount) return nullptr;
    // By the image kept at the capture (the texture itself may be gone) and the TIMG's size and
    // format, as captureMatches.
    for (const CaptureEntry& capture : sCaptures) {
        if (capture.texture != nullptr && capture.handle != nullptr && capture.image == image && captureMatchesTIMG(capture, timg)) {
            for (int c = 0; c < 4; c++) {
                coeffs[c] = capture.coeffs[c];
            }
            return capture.handle;
        }
    }
    return nullptr;
}

void* rvl3DSGetNativeTIMGTexture(const ResTIMG* timg) {
    if (timg == nullptr) return nullptr;
    const u32 width = timg->mWidth, height = timg->mHeight, format = timg->mFormat;
    const u8* image = reinterpret_cast<const u8*>(timg) + (timg->mImageDataOffset ? timg->mImageDataOffset : 0x20);
    const u32 address = reinterpret_cast<u32>(image);
    const bool indexed = format == TF_C4 || format == TF_C8 || format == TF_C14X2;
    const u8* palette = indexed ? reinterpret_cast<const u8*>(timg) + timg->mPaletteDataOffset : nullptr;
    const u32 paletteFormat = indexed ? timg->mPaletteFormat : 0;

    const u32 mode = (timg->mWrapS & 3) | ((timg->mWrapT & 3) << 2) | ((timg->mMagType & 1) << 4) | ((timg->mMinType & 1) << 5);
    // Before the checks: an image in the cache passed them when it was decoded.
    if (CacheEntry* entry = findIndexed(timg, image, palette, format, paletteFormat, mode)) {
        entry->age = ++sTextureUse;
        entry->frame = hostGfxFrameId();
        return entry->handle;
    }
    const bool native = isNativeFormat(format);
    if (native ? !validNativeImage(address, format, width, height, nativeLevels(timg)) : !validImage(address, format, width, height)) return nullptr;
    if (indexed) {
        const u32 paletteBytes = static_cast<u32>(timg->mPaletteNum) * sizeof(u16);
        if (timg->mPaletteDataOffset == 0 || timg->mPaletteNum == 0) return nullptr;
        if (!hostIsValidRange(reinterpret_cast<u32>(palette), paletteBytes)) return nullptr;
    }
    if (CacheEntry* entry = findCached(timg, image, palette, format, paletteFormat, mode)) {
        entry->age = ++sTextureUse;
        entry->frame = hostGfxFrameId();
        return entry->handle;
    }
    CacheEntry* slot = nullptr;
    for (CacheEntry& entry : sCache) {
        if (entry.handle == nullptr) { slot = &entry; break; }
        if (slot == nullptr || entry.age < slot->age) slot = &entry;
    }
    if (slot == nullptr) return nullptr;
    if (slot->handle != nullptr) {
        sReplaced++;
        hostGfxTextureDestroy(slot->handle);
        slot->handle = nullptr;
    }

    void* handle;
    u32 skip, levels;
    if (native) {
        handle = createNativeTexture(timg, image, mode);
    } else if (mipmapLevels(timg, address, kModelTextureLimit, skip, levels)) {
        handle = createMipmapTexture(timg, image, skip, levels, mode);
    } else {
        u32 decodedWidth = width, decodedHeight = height;
        const u32 limit = kModelTextureLimit;
        decodeToScratch(image, decodedWidth, decodedHeight, format, palette, paletteFormat,
                        limit);
        u32 potWidth = 8, potHeight = 8;
        while (potWidth < decodedWidth) potWidth <<= 1;
        while (potHeight < decodedHeight) potHeight <<= 1;
        u32 uploadWidth = decodedWidth, uploadHeight = decodedHeight;
        fitImage(sDecoded, uploadWidth, uploadHeight, potWidth, potHeight, limit);
        handle = createTexture(uploadWidth, uploadHeight, potWidth, potHeight, mode);
    }
    if (handle == nullptr) return nullptr;
    slot->timg = timg;
    slot->pixels = image;
    slot->palette = palette;
    slot->format = format;
    slot->paletteFormat = paletteFormat;
    slot->mode = mode;
    slot->age = ++sTextureUse;
    slot->frame = hostGfxFrameId();
    slot->handle = handle;
    rememberCached(*slot);
    return handle;
}

// ##############################################################################################
// # A replaced cache entry forgets its texture                                                 #
// #                                                                                            #
// # The oldest entry's texture is destroyed before the new one is made, and its handle cleared #
// # at once, as the other two caches here do. This one kept it: when the new texture could not #
// # be made (little linear memory), the entry still named the destroyed texture, layouts drew  #
// # with it, and the next replacement destroyed it again. The C3D_Tex was freed twice and the  #
// # heap corrupted; the game crashed later in linearSpaceFree, which walks libctru's block     #
// # list in that heap (Honeyhive, collecting Star Chips on the Queen Bee, a tester).           #
// ##############################################################################################
void* rvl3DSGetNativeTexture(const void* image, u16 width, u16 height, u32 format, const void* palette, u32 paletteFormat,
                             u16 paletteEntries, u8 wrapS, u8 wrapT, u8 magFilter) {
    static u32 sInvalidTextureReports;
    if (image == nullptr || width == 0 || height == 0 || !validImage(reinterpret_cast<u32>(image), format, width, height)) {
        if (sInvalidTextureReports < 8) {
            hostLog("native texture invalid image=%p size=%ux%u format=%lu\n", image, width, height, static_cast< unsigned long >(format));
            sInvalidTextureReports++;
        }
        return nullptr;
    }
    const bool indexed = format == TF_C4 || format == TF_C8 || format == TF_C14X2;
    if (indexed && (palette == nullptr || paletteEntries == 0 ||
                    !hostIsValidRange(reinterpret_cast<u32>(palette), static_cast<u32>(paletteEntries) * sizeof(u16)))) return nullptr;
    const u32 mode = (wrapS & 3) | ((wrapT & 3) << 2) | ((magFilter & 1) << 4) | ((magFilter & 1) << 5);
    if (CacheEntry* entry = findCached(image, image, palette, format, paletteFormat, mode)) {
        entry->age = ++sTextureUse;
        entry->frame = hostGfxFrameId();
        return entry->handle;
    }
    CacheEntry* slot = nullptr;
    for (CacheEntry& entry : sCache) {
        if (entry.handle == nullptr) { slot = &entry; break; }
        if (slot == nullptr || entry.age < slot->age) slot = &entry;
    }
    if (slot == nullptr) return nullptr;
    if (slot->handle != nullptr) {
        sReplaced++;
        hostGfxTextureDestroy(slot->handle);
        slot->handle = nullptr;
    }
    u32 decodedWidth = width, decodedHeight = height;
    decodeToScratch(reinterpret_cast<const u8*>(image), decodedWidth, decodedHeight, format,
                    indexed ? reinterpret_cast<const u8*>(palette) : nullptr, indexed ? paletteFormat : 0);
    u32 potWidth = 8, potHeight = 8;
    while (potWidth < decodedWidth) potWidth <<= 1;
    while (potHeight < decodedHeight) potHeight <<= 1;
    u32 uploadWidth = decodedWidth, uploadHeight = decodedHeight;
    fitImage(sDecoded, uploadWidth, uploadHeight, potWidth, potHeight, kLayoutTextureLimit);
    void* handle = createTexture(uploadWidth, uploadHeight, potWidth, potHeight, mode);
    // Halved until it fits: in 96 MB the prologue book's pages did not, drew white and were
    // decoded again every frame, at 4% game speed (Old 3DS, CIA 0.25.25).
    while (handle == nullptr && potWidth > 64 && potHeight > 64) {
        const u32 longSide = potWidth > potHeight ? potWidth : potHeight;
        fitImage(sDecoded, uploadWidth, uploadHeight, potWidth, potHeight, longSide / 2);
        handle = createTexture(uploadWidth, uploadHeight, potWidth, potHeight, mode);
    }
    if (handle == nullptr) return nullptr;
    slot->timg = reinterpret_cast<const ResTIMG*>(image);
    slot->pixels = image;
    slot->palette = palette;
    slot->format = format;
    slot->paletteFormat = paletteFormat;
    slot->mode = mode;
    slot->age = ++sTextureUse;
    slot->frame = hostGfxFrameId();
    slot->handle = handle;
    rememberCached(*slot);
    return handle;
}

// ##############################################################################################
// # Statistics                                                                                 #
// #                                                                                            #
// # Images decoded, time spent, and textures replaced because the cache was full, for the      #
// # periodic log (native.cpp).                                                                 #
// ##############################################################################################
void rvl3DSLogTextureStats() {
    const unsigned long long ms = hostGetTickFrequency() / 1000;
    hostLog("textures: %lu decoded (%lu ms), %lu replaced in the full cache\n", static_cast< unsigned long >(sDecodes),
            static_cast< unsigned long >(sDecodeTicks / ms), static_cast< unsigned long >(sReplaced));
    sDecodes = sReplaced = 0;
    sDecodeTicks = 0;
}
