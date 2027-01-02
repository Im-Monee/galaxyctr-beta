"""JParticle resources (.jpc, "JPAC2-10"), read by JPAResourceLoader.cpp.

Header: magic, version, u16 resource count, u16 texture count, u32 offset of the textures.
Each resource is an 8-byte header (u16 user index, u16 block count, three u8 counts) followed
by its blocks; each block starts with a u32 tag and u32 size, both compared as words, and its
fields are laid out as in the JPA*Data structs. Textures are TEX1 blocks holding a ResTIMG
whose pixels stay big-endian.
"""

import math
import struct

import texreduce
from binary import ConversionError, be_u16, be_u32, swap16, swap16_array, swap32, swap32_array
from j3d import convert_texture_header


# ##############################################################################################
# # One converter per block                                                                    #
# #                                                                                            #
# # A particle resource is a list of emitters, each a list of blocks (fields, keys, dynamics,  #
# # shapes, textures); each block's fields are swapped by its own layout (BLOCKS), and convert #
# # walks them all.                                                                            #
# ##############################################################################################
def convert_field(buf, b, size):
    # JPAFieldBlockData: flags, position, direction, then magnitudes and timings (f32), u8 cycle.
    swap32(buf, b + 0x08)
    swap32_array(buf, b + 0x0C, 13)


def convert_key(buf, b, size):
    # u8 id at 8, u8 key count at 9, u8 loop at 0xB, then count x 4 f32 (frame, value, tangents).
    count = buf[b + 9]
    swap32_array(buf, b + 0x0C, count * 4)


def convert_dynamics(buf, b, size):
    # JPADynamicsBlockData: flags, user work, 22 f32, 3 s16 rotation, 5 s16/u16, u8 rate step.
    swap32_array(buf, b + 0x08, 2)
    swap32_array(buf, b + 0x10, 22)
    swap16_array(buf, b + 0x68, 8)


def convert_base_shape(buf, b, size):
    # JPABaseShapeData (0x34), then optional tables: texture coordinate animation (10 f32),
    # texture index animation (u8) and colour keys (s16 frame + GXColor) at given offsets.
    flags = be_u32(buf, b + 0x08)
    prm_offset = be_u16(buf, b + 0x0C)
    env_offset = be_u16(buf, b + 0x0E)
    clr_flags = buf[b + 0x21]
    prm_keys = buf[b + 0x22]
    env_keys = buf[b + 0x23]

    swap32(buf, b + 0x08)
    swap16_array(buf, b + 0x0C, 2)
    swap32_array(buf, b + 0x10, 2)
    swap16(buf, b + 0x18)
    swap16(buf, b + 0x24)

    if flags & 0x01000000:
        swap32_array(buf, b + 0x34, 10)
    if clr_flags & 0x02:
        for i in range(prm_keys):
            swap16(buf, b + prm_offset + i * 6)
    if clr_flags & 0x08 and env_offset != prm_offset:
        for i in range(env_keys):
            swap16(buf, b + env_offset + i * 6)


def convert_extra_shape(buf, b, size):
    # JPAExtraShapeData: flags, 7 f32, 2 s16, 13 f32.
    swap32(buf, b + 0x08)
    swap32_array(buf, b + 0x0C, 7)
    swap16_array(buf, b + 0x28, 2)
    swap32_array(buf, b + 0x2C, 13)


def convert_child_shape(buf, b, size):
    # JPAChildShapeData: flags, 10 f32, 2 GXColor, f32, 2 s16, 2 u8, s16.
    swap32(buf, b + 0x08)
    swap32_array(buf, b + 0x0C, 10)
    swap32(buf, b + 0x3C)
    swap16_array(buf, b + 0x40, 2)
    swap16(buf, b + 0x46)


def convert_ex_tex_shape(buf, b, size):
    # JPAExTexShapeData: flags, 2x3 f32 indirect matrix, three s8.
    swap32(buf, b + 0x08)
    swap32_array(buf, b + 0x0C, 6)


def convert_texture_db(buf, b, size):
    # Texture indices of the resource (u16).
    swap16_array(buf, b + 0x08, (size - 8) // 2)


BLOCKS = {
    b"FLD1": convert_field,
    b"KFA1": convert_key,
    b"BEM1": convert_dynamics,
    b"BSP1": convert_base_shape,
    b"ESP1": convert_extra_shape,
    b"SSP1": convert_child_shape,
    b"ETX1": convert_ex_tex_shape,
    b"TDB1": convert_texture_db,
}


# ##############################################################################################
# # Indirect textures drawn beforehand                                                         #
# #                                                                                            #
# # GX moves each pixel's texture coordinate by the indirect texture. The port does it at the  #
# # points of a grid (platform/3ds/gx/particle.cpp), which is enough unless the texture moves  #
# # by more than its own size: a popping bubble (BigBubbleBreak00 and StrayTicoBubbleBreak00)  #
# # showed blots in place of the Wii's rings. Nothing in those two moves with time, so the     #
# # picture that GX makes is drawn here once, as a texture of its own, and the effect draws it #
# # as a plain one.                                                                            #
# ##############################################################################################
DRAWN_SIZE = 128  # about the pixels of a large bubble on the screen


def _sample(channel, width, height, wrap, s, t):
    """A channel of a texture at the coordinate (s, t), bilinear, as GX reads it."""
    x, y = s * width - 0.5, t * height - 0.5
    x0, y0 = math.floor(x), math.floor(y)
    ax, ay = x - x0, y - y0

    def texel(u, v):
        u = u % width if wrap[0] == 1 else min(max(u, 0), width - 1)
        v = v % height if wrap[1] == 1 else min(max(v, 0), height - 1)
        return channel[v * width + u]

    top = texel(x0, y0) * (1 - ax) + texel(x0 + 1, y0) * ax
    bottom = texel(x0, y0 + 1) * (1 - ax) + texel(x0 + 1, y0 + 1) * ax
    return top * (1 - ay) + bottom * ay


def _drawn_texture(buf, base, indirect, matrix, scale):
    """The TEX1 block of the texture at base moved by the one at indirect, its coordinates
    scaled about the middle."""
    def read(tex):
        width, height = be_u16(buf, tex + 2), be_u16(buf, tex + 4)
        pixels = tex + be_u32(buf, tex + 0x1C)
        size = texreduce.image_size(buf[tex], width, height)
        return texreduce.decode(buf[tex], bytes(buf[pixels:pixels + size]), width, height), width, height, buf[tex + 6:tex + 8]

    image, width, height, wrap = read(base)
    moved, *other = read(indirect)
    out = [[], [], [], []]
    for y in range(DRAWN_SIZE):
        for x in range(DRAWN_SIZE):
            u, v = (x + 0.5) / DRAWN_SIZE, (y + 0.5) / DRAWN_SIZE
            # GX_ITF_8 takes S, T and U from alpha, blue and green, less 128 (GX_ITB_STU).
            a, i = (_sample(moved[k], *other, u, v) - 128 for k in (3, 2))
            s = 0.5 + (u - 0.5) * scale[0] + (matrix[0] * a + (matrix[1] + matrix[2]) * i) / width
            t = 0.5 + (v - 0.5) * scale[1] + (matrix[3] * a + (matrix[4] + matrix[5]) * i) / height
            for channel, values in zip(image, out):
                values.append(round(_sample(channel, width, height, wrap, s, t)))
    pixels = texreduce.encode(texreduce.RGB5A3, out, DRAWN_SIZE, DRAWN_SIZE)
    header = bytearray(buf[base - 0x20:base + 0x20])
    header[0x0C:0x20] = b"drawn_indirect".ljust(0x14, b"\0")
    header[0x20] = texreduce.RGB5A3
    struct.pack_into(">I", header, 4, len(header) + len(pixels))
    struct.pack_into(">HH", header, 0x22, DRAWN_SIZE, DRAWN_SIZE)
    struct.pack_into(">I", header, 0x3C, 0x20)
    return bytes(header) + pixels


def draw_indirect(buf):
    """Gives the effects whose indirect texture moves them by more than a whole texture, and that
    nothing changes with time, a texture already moved. Returns how many."""
    textures, pos = [], be_u32(buf, 0x0C)
    for _ in range(be_u16(buf, 0x0A)):
        textures.append(pos + 0x20)
        pos += be_u32(buf, pos + 4)
    del buf[pos:]  # padding, as the new textures follow the last one
    drawn, changed = {}, 0
    pos = 0x10
    for _ in range(be_u16(buf, 0x08)):
        blocks, count = {}, be_u16(buf, pos + 2)
        pos += 8
        for _ in range(count):
            blocks[bytes(buf[pos:pos + 4])] = pos
            pos += be_u32(buf, pos + 4)
        shape, extra, table = (blocks.get(tag) for tag in (b"BSP1", b"ETX1", b"TDB1"))
        # Bit 0 of the extra texture is the indirect one, bit 8 a second texture.
        if extra is None or be_u32(buf, extra + 8) & 0x101 != 1:
            continue
        flags = be_u32(buf, shape + 8)
        # Coordinates projected (bit 20) or tiled (25, 26), or textures that change (mTexFlg).
        if flags & 0x06100000 or buf[shape + 0x1E] & 1:
            continue
        scale = (1.0, 1.0)
        if flags & 0x01000000:
            # Coordinates moved, scaled and turned: at the start, then each loop.
            still = struct.unpack_from(">10f", buf, shape + 0x34)
            if any(still[:2] + still[4:]):
                continue
            scale = still[2:4]
        factor = 2.0 ** struct.unpack_from("b", buf, extra + 0x24)[0]
        matrix = [v * factor for v in struct.unpack_from(">6f", buf, extra + 0x0C)]
        entry = table + 8 + buf[shape + 0x20] * 2
        base, indirect = (textures[be_u16(buf, at)] for at in (entry, table + 8 + buf[extra + 0x25] * 2))
        if max(map(abs, matrix)) * 128 <= be_u16(buf, base + 2):
            continue
        key = (base, indirect, tuple(matrix), scale)
        if key not in drawn:
            drawn[key] = be_u16(buf, 0x0A)
            struct.pack_into(">H", buf, 0x0A, drawn[key] + 1)
            buf += _drawn_texture(buf, *key)
        struct.pack_into(">H", buf, entry, drawn[key])
        struct.pack_into(">I", buf, shape + 8, flags & ~0x01000000)
        struct.pack_into(">I", buf, extra + 8, be_u32(buf, extra + 8) & ~1)
        changed += 1
    return changed


def convert(data):
    buf = bytearray(data)
    if buf[:8] != b"JPAC2-10":
        raise ConversionError("unsupported particle resource version")
    draw_indirect(buf)

    res_count = be_u16(buf, 0x08)
    tex_count = be_u16(buf, 0x0A)
    tex_offset = be_u32(buf, 0x0C)

    pos = 0x10
    for _ in range(res_count):
        block_count = be_u16(buf, pos + 2)
        swap16_array(buf, pos, 2)
        pos += 8
        for _ in range(block_count):
            tag = bytes(buf[pos : pos + 4])
            size = be_u32(buf, pos + 4)
            if tag not in BLOCKS or size < 8:
                raise ConversionError(f"unknown particle block {tag!r}")
            BLOCKS[tag](buf, pos, size)
            swap32_array(buf, pos, 2)
            pos += size

    pos = tex_offset
    for _ in range(tex_count):
        if bytes(buf[pos : pos + 4]) != b"TEX1":
            raise ConversionError("bad particle texture")
        size = be_u32(buf, pos + 4)
        convert_texture_header(buf, pos + 0x20)
        swap32_array(buf, pos, 2)
        pos += size

    # Version is compared as a word ('2-10'); counts and the texture offset are native.
    swap32(buf, 0x04)
    swap16_array(buf, 0x08, 2)
    swap32(buf, 0x0C)
    return bytes(buf)
