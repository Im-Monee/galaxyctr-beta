"""NintendoWare fonts (.brfnt), read by nw4r::ut::ResFont (src/nw4r/ut/ut_ResFont.cpp).

Structures are in libs/nw4r/include/nw4r/ut/fontResourceFormat.h. Pointers are stored as
offsets and relocated at load time. Glyph sheet pixels stay in the Wii texture format for the
graphics layer to handle.
"""

import base64
import struct
import zlib

import icons
from binary import ConversionError, be_u16, be_u32, swap16, swap16_array, swap32
from lyt import blocks, convert_file_header


# ##############################################################################################
# # The buttons of the 3DS                                                                     #
# #                                                                                            #
# # PictureFont holds the icons of the texts at the characters from "0" on. Those of the Wii   #
# # Remote's buttons become the 3DS's (icons.py, texts.py says which is which). Its sheets are #
# # RGB5A3, tiles of 4 x 4 pixels, and a cell starts 1 pixel after the line around it.         #
# ##############################################################################################
def draw_icons(buf, sheets, codes):
    """sheets and codes: the bodies of the font's TGLP and CMAP (a table of glyphs by character)."""
    columns, rows, width = be_u16(buf, sheets + 12), be_u16(buf, sheets + 14), be_u16(buf, sheets + 16)
    pixels = zlib.decompress(base64.b64decode(icons.PIXELS))
    across, down = icons.SIZE

    def texels(number):
        """Where the pixels of an icon are, line by line."""
        glyph = be_u16(buf, codes + 12 + 2 * (ord("0") + number - be_u16(buf, codes)))
        sheet, cell = divmod(glyph, columns * rows)
        start = be_u32(buf, sheets + 20) + sheet * be_u32(buf, sheets + 4)
        left, top = cell % columns * (across + 1) + 1, cell // columns * (down + 1) + 1
        return [start + 2 * ((y // 4 * (width // 4) + x // 4) * 16 + y % 4 * 4 + x % 4)
                for y in range(top, top + down) for x in range(left, left + across)]

    # The B keeps the Wii's own letter in its own place. How much ink a pixel has: its tone between
    # the button's, taken from both sides of the letter, and the ink's.
    own = [sum(_texel(be_u16(buf, at))[:3]) / 3 for at in texels(1)]
    drawn = {1: [(41, 41, 41, 0)] * (across * down)}
    for y in range(11, 24):
        left, right = own[y * across + 10], own[y * across + 22]
        for x in range(11, 22):
            plain = left + (right - left) * (x - 10) / 12
            ink = min(max((plain - own[y * across + x]) / (plain - 49), 0), 1)
            drawn[1][y * across + x] = (41, 41, 41, round(255 * ink))
    for i, number in enumerate(icons.NUMBERS):
        at = 4 * i * across * down
        drawn[number] = [tuple(pixels[at + 4 * n:][:4]) for n in range(across * down)]

    # B and Y are the game's own A button (number 0) with another letter. The A is taken away line
    # by line, with the colours between the button's on its left and on its right.
    button = [_texel(be_u16(buf, at)) for at in texels(0)]
    for y in range(10, 24):
        first = 13 - (y - 10) * 5 // 13 + y * across
        last = 18 + (y - 10) * 5 // 13 + y * across
        for i in range(first + 1, last):
            part = (i - first) / (last - first)
            button[i] = tuple(round(p + (q - p) * part) for p, q in zip(button[first], button[last]))

    for number, icon in drawn.items():
        for n, at in enumerate(texels(number)):
            r, g, b, a = icon[n]
            if number in (1, 3):
                *under, alpha = button[n]
                r, g, b = ((c * a + u * (255 - a)) // 255 for c, u in zip((r, g, b), under))
                a = max(a, alpha)
            if a >= 0xF0:
                value = 0x8000 | r >> 3 << 10 | g >> 3 << 5 | b >> 3
            else:
                value = a >> 5 << 12 | r >> 4 << 8 | g >> 4 << 4 | b >> 4
            struct.pack_into(">H", buf, at, value)


def _texel(value):
    """The red, green, blue and alpha of an RGB5A3 pixel."""
    if value & 0x8000:
        return tuple((c := value >> s & 31) << 3 | c >> 2 for s in (10, 5, 0)) + (255,)
    a = value >> 12
    return tuple((value >> s & 15) * 17 for s in (8, 4, 0)) + (a << 5 | a << 2 | a >> 1,)


def convert(data):
    buf = bytearray(data)
    if buf[:4] != b"RFNT":
        raise ConversionError("not a font")

    found = {kind: block + 8 for block, kind, _ in reversed(list(blocks(buf)))}
    sheets, codes = found["TGLP"], found["CMAP"]
    if (buf[sheets], buf[sheets + 1]) == icons.SIZE and be_u16(buf, sheets + 10) == 5:
        draw_icons(buf, sheets, codes)

    for block, kind, size in list(blocks(buf)):
        body = block + 8

        if kind == "FINF":
            swap16(buf, body + 2)  # alterCharIndex
            swap32(buf, body + 8)  # glyph
            swap32(buf, body + 12)  # widths
            swap32(buf, body + 16)  # code map
        elif kind == "TGLP":
            swap32(buf, body + 4)  # sheetSize
            swap16_array(buf, body + 8, 6)  # sheetNum, format, row, line, width, height
            swap32(buf, body + 20)  # sheet image
        elif kind == "CWDH":
            swap16_array(buf, body, 2)  # first and last index
            swap32(buf, body + 4)  # next; the width table is bytes
        elif kind == "CMAP":
            swap16_array(buf, body, 4)  # first code, last code, method, reserved
            swap32(buf, body + 8)  # next
            # Every mapping method stores only u16 values after the header.
            swap16_array(buf, body + 12, (size - 20) // 2)
        elif kind == "GLGR":
            raise ConversionError("font glyph groups are not supported yet")
        else:
            raise ConversionError(f"unknown font block {kind!r}")

        swap32(buf, block)
        swap32(buf, block + 4)

    convert_file_header(buf)
    return bytes(buf)
