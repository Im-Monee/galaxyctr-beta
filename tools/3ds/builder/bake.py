"""Indirect textures the 3DS cannot follow as they are (the models converted by build_files.py and
build_native.py).

Models whose indirect texture moves another texture too far for the 3DS's blend of a few samples
(native.cpp rvlDistortionPlan): the moved texture is drawn here, once, and the material reads it as a
plain one. What moved with time, or with the point of view, now moves as one picture.
"""

import struct

import texreduce
from binary import be_u16, be_u32
from jpa import _sample

# ##############################################################################################
# # The materials                                                                              #
# #                                                                                            #
# # By the names of the texture that is moved and of the one that moves it: how far at least,  #
# # in repeats of the first, which of the two the new picture replaces, whose coordinates it   #
# # takes, and the coordinates of both at a point (x, y) of it.                                #
# ##############################################################################################
DRAWN_SIZE = 256
# Pictures whose thin edges need twice the points, as I4 like the texture they come from.
FINE = {(b"B_Numa", b"B_Numa3")}
MOVED = {
    # The frost of the seesaws of Freezeflame Galaxy: a reflection moved by two whole repeats, so
    # the normal is lost in it and its middle stands for all.
    (b"GlaSphereRefLight2", b"Rock_006_C"): (1.5, 1, 1, lambda x, y: (0.5, 0.5), lambda x, y: (x, y)),
    # The dark matter of Bowser's second battle: the texture turned by a right angle, the other
    # twice as dense.
    (b"B_Numa", b"B_Numa3"): (0.4, 0, 0, lambda x, y: (x, y), lambda x, y: (2 * y, -2 * x)),
    # Kamella's barrier: 5 repeats moved by 3 of the other, 2 for each of them here.
    (b"Water_BottomSP", b"IC_IceWall"): (0.9, 0, 1, lambda x, y: (2 * x, 2 * y), lambda x, y: (x, y)),
}

# Textures of which only the movement is drawn, in their own colours and at their own place: the
# material goes on moving its others. Coordinates at a point (x, y), as above.
COLOURED = {
    # The light of Ghostly Galaxy's sky, whose rays are what a fine texture leaves of it: 4 of its
    # repeats for each one of the light.
    (b"PhantomLight", b"IndBendZara"): (lambda x, y: (x, y), lambda x, y: (4 * x, 1.294 * y)),
}


# The chequers of glass (Good Egg's tower, the tall bottle, the bazooka's planet): two tones of
# blue that move the reflection by 3 texels. The 3DS chooses between two samples by the value of
# this texture, so it gets 0 and 255, and the indirect matrices what keeps both moves.
CHEQUERS = b"BlueCheckerLight"


# ##############################################################################################
# # Drawing the moved texture                                                                  #
# #                                                                                            #
# # As GX does (GX_ITF_8, GX_ITB_STU): the coordinate plus the indirect matrix times the       #
# # alpha, blue and green of the other texture less 128, in texels.                            #
# ##############################################################################################
def _read(buf, header):
    width, height = be_u16(buf, header + 2), be_u16(buf, header + 4)
    pixels = header + be_u32(buf, header + 0x1C)
    size = texreduce.image_size(buf[header], width, height)
    image = texreduce.decode(buf[header], bytes(buf[pixels:pixels + size]), width, height)
    return image, width, height, buf[header + 6:header + 8]


def _drawn(buf, base, indirect, matrix, base_at, indirect_at, coloured=False, side=DRAWN_SIZE):
    """The texture at base moved by the one at indirect: its red as I8 (I4 when it is FINE), or its
    colours as RGB565."""
    image, width, height, wrap = _read(buf, base)
    moved, *other = _read(buf, indirect)
    planes = range(3 if coloured else 1)
    out = [[] for _ in planes]
    for y in range(side):
        for x in range(side):
            at = (x + 0.5) / side, (y + 0.5) / side
            a, b, g = (_sample(moved[k], *other, *indirect_at(*at)) - 128 for k in (3, 2, 1))
            s, t = base_at(*at)
            s += (matrix[0] * a + matrix[1] * b + matrix[2] * g) / width
            t += (matrix[3] * a + matrix[4] * b + matrix[5] * g) / height
            for k in planes:
                out[k].append(round(_sample(image[k], width, height, wrap, s, t)))
    if coloured:
        return texreduce.encode(texreduce.RGB565, (*out, [255] * len(out[0])), side, side)
    kind = texreduce.I8 if side == DRAWN_SIZE else texreduce.I4
    return texreduce.encode(kind, (*out,) * 4, side, side)


def _sharpen(buf, header, matrix):
    """The chequers at header as I4, 0 and 15, and for each coordinate the pair of moves, in texels,
    that the matrix gave its darker and its lighter tone."""
    (_, green, blue, alpha), width, height, _ = _read(buf, header)
    middle = (min(blue) + max(blue)) / 2
    light = [b > middle for b in blue]
    moves = []
    for row in (matrix[:3], matrix[3:]):
        tones = ([], [])
        for a, b, g, tone in zip(alpha, blue, green, light):
            tones[tone].append(row[0] * (a - 128) + row[1] * (b - 128) + row[2] * (g - 128))
        moves.append([sum(t) / len(t) for t in tones])
    values = [255 * tone for tone in light]
    return texreduce.encode(texreduce.I4, (values,) * 4, width, height), moves


def draw_indirect(data):
    """The model with the textures of MOVED drawn and their materials plain, with those of COLOURED
    drawn, and with CHEQUERS of two values; data itself when it has none."""
    pairs = any(a in data and b in data for a, b in (*MOVED, *COLOURED))
    if not (pairs or CHEQUERS in data) or data[:4] != b"J3D2":
        return data
    buf, blocks, pos = bytearray(data), {}, 0x20
    for _ in range(be_u32(buf, 0x0C)):
        blocks[bytes(buf[pos:pos + 4])] = pos
        pos += be_u32(buf, pos + 4)
    mat, tex = blocks[b"MAT3"], blocks[b"TEX1"]
    headers = tex + be_u32(buf, tex + 0x0C)
    names = texreduce._texture_names(bytes(buf[tex:]), be_u32(buf, tex + 0x10))
    init, order, indirects, numbers = (mat + be_u32(buf, mat + slot) for slot in (0x0C, 0x10, 0x18, 0x48))
    places, tev_orders = mat + be_u32(buf, mat + 0x40), mat + be_u32(buf, mat + 0x4C)
    drawn, sharp, coloured = {}, {}, {}
    for m in range(be_u16(buf, mat + 8)):
        entry, indirect = init + be_u16(buf, order + 2 * m) * 0x14C, indirects + 0x138 * m
        slots = [be_u16(buf, entry + 0x84 + 2 * i) for i in range(8)]
        if not buf[indirect] or 0xFFFF in slots[:2]:
            continue
        *values, power = struct.unpack_from(">6fb", buf, indirect + 0x14)
        matrix = [v * 2.0 ** power for v in values]
        lens = be_u16(buf, numbers + 2 * slots[buf[indirect + 5]])
        if names[lens] == CHEQUERS:
            pixels, moves = _sharpen(buf, headers + 0x20 * lens, matrix)
            sharp[headers + 0x20 * lens] = pixels
            rows = [[0.0, (light - dark) / 255, 0.0] for dark, light in moves]
            struct.pack_into(">6fb", buf, indirect + 0x14, *rows[0], *rows[1], 0)
            for i in range(buf[indirect + 5]):
                # What the values around 128 leave out goes to the reflection's own matrix.
                place = be_u16(buf, entry + 0x48 + 2 * i)
                if place != 0xFFFF and buf[places + 0x64 * place + 1] & 0x3F == 6:
                    size = headers + 0x20 * be_u16(buf, numbers + 2 * slots[i])
                    for k, (dark, light) in enumerate(moves):
                        at = places + 0x64 * place + 0x1C + 4 * k
                        move = (dark * 127 + light * 128) / 255 / be_u16(buf, size + 2 + 2 * k)
                        struct.pack_into(">f", buf, at, struct.unpack_from(">f", buf, at)[0] + move)
            continue
        for i, slot in enumerate(slots):
            base = None if slot == 0xFFFF else be_u16(buf, numbers + 2 * slot)
            if base is not None and (names[base], names[lens]) in COLOURED:
                header = headers + 0x20 * base
                if header not in coloured:
                    coloured[header] = _drawn(buf, header, headers + 0x20 * lens, matrix,
                                              *COLOURED[names[base], names[lens]], coloured=True)
                for stage in range(16):  # the stages that read it move nothing
                    order_at = be_u16(buf, entry + 0xBC + 2 * stage)
                    if order_at != 0xFFFF and buf[tev_orders + 4 * order_at + 1] == i:
                        buf[indirect + 0x78 + 12 * stage:indirect + 0x78 + 12 * stage + 9] = bytes(9)
        pair = tuple(be_u16(buf, numbers + 2 * slot) for slot in slots[:2])
        least, replaced, coordinate, base_at, indirect_at = MOVED.get(
            tuple(names[i] for i in pair), (None,) * 5)
        base, moving = (headers + 0x20 * i for i in pair)
        if least is None or max(map(abs, matrix)) * 128 / be_u16(buf, base + 2) < least / 2:
            continue
        if pair not in drawn:
            fine = tuple(names[i] for i in pair) in FINE
            drawn[pair] = (headers + 0x20 * pair[replaced],
                           _drawn(buf, base, moving, matrix, base_at, indirect_at,
                                  side=DRAWN_SIZE * (1 + fine)))
        # The material reads the picture alone, through the coordinate chosen, and moves nothing.
        struct.pack_into(">H", buf, entry + 0x84, slots[replaced])
        struct.pack_into(">H", buf, entry + 0x28, be_u16(buf, entry + 0x28 + 2 * coordinate))
        buf[indirect] = 0
    for header, pixels in [*drawn.values(), *sharp.items(), *coloured.items()]:
        # At the end of the file, as the texture replaced may be smaller. TEX1 is its last block.
        buf += b"\0" * (-len(buf) % 32)
        if header in sharp:
            buf[header] = texreduce.I4
        else:
            fine = len(pixels) == (2 * DRAWN_SIZE) ** 2 // 2 and header not in coloured
            side = DRAWN_SIZE * (1 + fine)
            buf[header] = (texreduce.RGB565 if header in coloured else
                           texreduce.I4 if fine else texreduce.I8)
            struct.pack_into(">HH", buf, header + 2, side, side)
        buf[header + 0x10], buf[header + 0x14], buf[header + 0x18] = 0, 1, 1  # no mipmaps, linear
        struct.pack_into(">I", buf, header + 0x1C, len(buf) - header)
        buf += pixels
    if drawn or sharp or coloured:
        struct.pack_into(">I", buf, tex + 4, len(buf) - tex)
        struct.pack_into(">I", buf, 8, len(buf))
    return bytes(buf)
