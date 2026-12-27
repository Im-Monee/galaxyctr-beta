"""Simplified scenery (.far) of the Comet Observatory: its large fixed models have 2 to 11
opaque materials, each a draw, and most of them are in every picture. Seen from afar, those
materials are drawn as one (platform/3ds/gx/native.cpp, rvlNativeFarPacket): every triangle
stays, with its texture averaged into the colours of its vertices. Glass, lights and cut-out
leaves stay draws of their own, and from near the whole model is drawn.

A dome is dark until its Grand Star is back, then an animation of colour registers (Revival.brk)
wakes it. A vertex holds the colours of both ends, and the file the registers' values at each
end: the game compares them with the material's and draws the whole model while they are neither.

Format: far.py's, with the header's scenery byte at 1 and, between header and vertices,
  block      u64 materials in it (1 bit each), f32 box[6] (lowest and highest corner, in the
             space of the draw matrix), u32 count of registers, u32 0                (0x28 bytes)
  registers  u8 material, u8 register (_ends), s16 asleep[3], s16 awake[3]            (14 bytes)
A vertex keeps the awake colour in its usual place, the asleep one in its 3 spare bytes.

The planets of the galaxies get the same (build_planet), with the scenery byte at 2 and no
registers. A planet is seen from much farther, where the game shows its Low model: both have a
far model, so the swap between them, 10,000 units from Mario, falls between 2 that look alike.
"""

import math
import struct

import far
import mat as M
import n3d
from tevcheck import gx_eval

# ##############################################################################################
# # Which models                                                                               #
# #                                                                                            #
# # Models of one joint that never move, big enough to be on screen from most places. Not the  #
# # floor and the star plates Mario stands on, which are near when they show.                  #
# ##############################################################################################
MODELS = (
    "AstroBaseB", "AstroBaseC", "AstroBaseCenterA", "AstroChildRoom", "AstroLibrary",
    "AstroDomeEntranceBedRoom", "AstroDomeEntranceKitchen", "AstroDomeEntranceMachine",
    "AstroDomeEntranceObservatory", "AstroDomeEntranceTower", "AstroDomeEntranceWell",
)
# Places seen from afar as planets are, whose names do not say it.
PLANET_PARTS = ("cocotwin", "phantomship", "asteroidb", "asteroidc", "asteroidd", "spacestick",
                "koopaship", "koopajrnormalship")
BLOCK = struct.Struct("<Q6fII")
REGISTER = struct.Struct("<2B6h")
VERTEX = struct.Struct("<3h3bB4B2B")
# Cells per side of the texture averages, finer than a far model's: these are seen larger.
_TEXTURE_CELLS = 32
# A lit alpha channel only brightens a model's rim. Everywhere as much as this brings the mean
# colour of the Observatory's domes from 9 of 255 too dark to that of the whole model.
_LIT_ALPHA = 0.97
# Where a triangle reads its textures: the middles of 4 rows of small triangles.
_ROWS = 4
_POINTS = [(1 - (i + j + 2 / 3) / _ROWS, (i + 1 / 3) / _ROWS, (j + 1 / 3) / _ROWS)
           for i in range(_ROWS) for j in range(_ROWS - i)]


def is_scenery(archive):
    """True for the name of an archive whose model gets one of these."""
    return archive.lower() in {name.lower() + ".arc" for name in MODELS}


def is_planet(archive, names):
    """True for the archive of a planet's model, or of its Low model. names: every archive of
    the folder, lower case. One with a Middle model is left whole: that shows from 5,000 units."""
    stem = archive.lower().removesuffix(".arc").removesuffix("low")
    if stem + "middle.arc" in names or stem.endswith(("middle", "bloom", "sky", "indirect")):
        return False
    if stem == "choconveyorplaneta":  # Toy Time's Mario made of pixels
        return False
    return "planet" in stem or stem.startswith(PLANET_PARTS) and stem + "low.arc" in names


def _ends(animations):
    """{material name: {register: (asleep, awake)}}, rgba each, of the Revival colour animation:
    its first and last keys. Registers 0 to 2 are the combiners', 4 to 7 the constant colours."""
    out = {}
    for name, c in animations:
        if name.lower() != "revival.brk" or c[:8] not in (b"J3D1brk1", b"1D3J1krb"):
            continue
        order = ">" if c[:4] == b"J3D1" else "<"  # the disc's, or already converted
        start = 0x20
        counts = struct.unpack_from(order + "2H", c, start + 0x0C)
        offsets = [start + o for o in struct.unpack_from(order + "14I", c, start + 0x20)]
        for kind in range(2):
            if counts[kind] == 0:
                continue
            names = M.name_table(c, offsets[4 + kind], order)
            for i in range(counts[kind]):
                entry = offsets[kind] + i * 0x1C
                ends = ([], [])
                for channel in range(4):
                    keys, first, tangents = struct.unpack_from(order + "3H", c,
                                                               entry + channel * 6)
                    values = offsets[6 + 4 * kind + channel]
                    step = (4 if tangents else 3) if keys > 1 else 0
                    for end, key in zip(ends, (0, keys - 1)):
                        at = first + key * step + (1 if keys > 1 else 0)
                        end.append(struct.unpack_from(order + "h", c, values + at * 2)[0])
                register = c[entry + 0x18] + 4 * kind
                out.setdefault(names[i], {})[register] = tuple(map(tuple, ends))
    return out


# ##############################################################################################
# # Colours                                                                                    #
# #                                                                                            #
# # A vertex's textures are averaged over the triangles around it, more where they are near    #
# # it, then the material's Wii combiners give its colour at each end of the animation.        #
# ##############################################################################################
def _maps(m):
    """{(map, coordinate): (texture, the vertex attribute with its coordinates or None)}"""
    out = {}
    for s in range(m["stage_count"]):
        coord, tmap, _ = m["orders"][s]
        if tmap != 0xFF:
            src = m["texgens"][coord][1]
            out[(tmap, coord)] = (m["tex_numbers"][tmap],
                                  n3d.GX_TEX0 + src - 4 if 4 <= src <= 11 else None)
    return out


def _gather(sums, m, corners, keys, textures):
    """Adds a triangle's textures to its corners' sums: {corner: [weight, {map: rgba}]}."""
    area = far._area(*(c[0] for c in corners)) + 1e-6
    for tmap, (number, attribute) in _maps(m).items():
        uvs = [c[2].get(attribute) for c in corners] if attribute is not None else [None] * 3
        for weights in _POINTS:
            uv = None
            if None not in uvs:
                uv = [sum(w * c[i] for w, c in zip(weights, uvs)) for i in range(2)]
            texel = textures.sample(number, uv) if number != 0xFFFF else (255, 255, 255, 255)
            for key, w in zip(keys, weights):
                total = sums.setdefault(key, {}).setdefault(tmap, [0.0] * 5)
                for i in range(4):
                    total[i] += area * w * w * texel[i]
                total[4] += area * w * w


def _colour(m, registers, v, tex):
    """The colour of a vertex with the registers' values at one end of the animation."""
    tev_colors = [tuple(c) for c in m["tev_colors"]]
    konst_colors = [tuple(c) for c in m["konst_colors"]]
    for register, value in registers.items():
        if register < 4:
            tev_colors[register] = value
        else:
            konst_colors[register - 4] = value
    m = dict(m, konst_colors=konst_colors)
    ras = []
    for c in range(2):
        colour, alpha = m["chans"][c * 2], m["chans"][c * 2 + 1]
        vertex = v.get(n3d.GX_CLR0 + c, [255, 255, 255, 255])
        rgb = vertex if colour[1] == 1 else m["mat_colors"][c]
        opacity = vertex[3] if alpha[1] == 1 else m["mat_colors"][c][3]
        ras.append([*rgb[:3], int(opacity * (_LIT_ALPHA if alpha[0] else 1))])
    return tuple(max(0, min(255, int(x))) for x in gx_eval(m, tev_colors, tex, ras)[:3])


# ##############################################################################################
# # A planet's triangles                                                                       #
# #                                                                                            #
# # Where textures change inside triangles, the triangles are cut until their corners are near #
# # enough to show it, and corners nearer than a pixel from where the file is used are joined. #
# # An edge is cut by its length alone, so in the same places in both of its triangles.        #
# ##############################################################################################
_EDGE = 1 / 10  # of the planet's radius: the longest edge over a pattern
_JOIN = 1 / 110  # of the radius: the grid on which corners are joined
_PATTERN = 20  # of 255: what is a change of a texture
# Half its longest side: larger ones fill the screen from where they would be simplified, and
# the game draws them whole (native.cpp, kPlanetLeast).
_LARGEST = 5500
_LOSS = 14  # of 255: the most a planet may lose (_loss)


def _between(a, b):
    v = {k: [(x + y) * 0.5 for x, y in zip(a[2][k], b[2][k])]
         for k in a[2] if isinstance(a[2][k], (list, tuple)) and k in b[2]}
    for k in (n3d.GX_CLR0, n3d.GX_CLR0 + 1):
        if k in v:
            v[k] = [int(x) for x in v[k]]
    return [(x + y) * 0.5 for x, y in zip(a[0], b[0])], a[1], v


def _planet_triangles(triangles, materials, textures, radius):
    """(material, 3 corners, 3 keys) of the triangles once cut and joined."""
    longest = (radius * _EDGE) ** 2
    cell = radius * _JOIN
    if not any(attribute is not None and number != 0xFFFF and
               textures.spread(number, [c[2].get(attribute) for c in corners]) > _PATTERN
               for mi, corners in triangles
               for number, attribute in _maps(materials[mi]).values()):
        longest = math.inf  # one colour each: nothing to show inside a triangle
    out = []
    work = [(mi, tuple(corners)) for mi, corners in triangles]
    while work:
        mi, corners = work.pop()
        lengths = [math.dist(corners[i][0], corners[i - 2][0]) ** 2 for i in range(3)]
        i = max(range(3), key=lambda k: lengths[k])
        if lengths[i] <= longest:
            out.append((mi, corners))
            continue
        a, b, c = corners[i], corners[i - 2], corners[i - 1]
        middle = _between(a, b)
        work += [(mi, (a, middle, c)), (mi, (middle, b, c))]
    joined = []
    for mi, corners in out:
        cells = [tuple(round(x / cell) for x in c[0]) for c in corners]
        if len(set(cells)) == 3:
            joined.append((mi, corners, [(mi, *k) for k in cells]))
    return joined


# ##############################################################################################
# # Building the file                                                                          #
# ##############################################################################################
def build(data, animations):
    """The .far of a Wii (big-endian) J3D model of MODELS, or None when it cannot have one.
    animations: the (name, content) files of its archive."""
    found = n3d.blocks(data)
    materials = M.parse(data, *found["MAT3"])
    joints = far._joint_matrices(data, found)
    if joints is None or len(joints) != 1 or len(materials) > 64:
        return None
    # Opaque, and with the light already in the vertex colours (no lit colour channel).
    wanted = {i for i, m in enumerate(materials) if far._opaque(m) and m["chans"][0][0] == 0}
    if len(wanted) < far.MIN_DRAWS:
        return None
    walk = far.shape_triangles(data, found, joints, far._draw_matrices(data, found), wanted)
    if walk is None or not walk[0]:
        return None
    triangles, used_draws = walk
    ends = _ends(animations)
    textures = far._Textures(data, found, _TEXTURE_CELLS)

    # The corners that are the same point of the same material share their textures' average.
    sums, keyed, amount = {}, [], [0] * len(materials)
    for mi, corners in triangles:
        keys = [(mi, *(round(x, 1) for x in (*p, *n)), *v.get(n3d.GX_CLR0, ()))
                for p, n, v in corners]
        _gather(sums, materials[mi], corners, keys, textures)
        keyed.append((mi, corners, keys))
        amount[mi] += 1
    colours, index_of, indices = {}, {}, []
    for mi, corners, keys in keyed:
        m = materials[mi]
        for (p, n, v), key in zip(corners, keys):
            if key not in colours:
                tex = {t: tuple(int(x / s[4] + 0.5) for x in s[:4])
                       for t, s in sums.get(key, {}).items()}
                registers = ends.get(m["name"], {})
                colours[key] = [_colour(m, {r: k[end] for r, k in registers.items()}, v, tex)
                                for end in range(2)]
            vertex = (tuple(round(x, 2) for x in p),
                      tuple(round(x, 2) for x in far._normalized(n)), *colours[key])
            indices.append(index_of.setdefault(vertex, len(index_of)))
    if len(index_of) > 65536:
        return None

    registers = []
    for i in sorted(wanted):
        for register, (asleep, awake) in sorted(ends.get(materials[i]["name"], {}).items()):
            if asleep[:3] != awake[:3]:
                registers.append(REGISTER.pack(i, register, *asleep[:3], *awake[:3]))
    return _file(1, materials, wanted, used_draws, amount, registers, list(index_of), indices)


def _file(kind, materials, wanted, used_draws, amount, registers, vertices, indices):
    low = [min(v[0][i] for v in vertices) for i in range(3)]
    high = [max(v[0][i] for v in vertices) for i in range(3)]
    centre = [(a + b) * 0.5 for a, b in zip(low, high)]
    radius = math.sqrt(sum(((b - a) * 0.5) ** 2 for a, b in zip(low, high)))
    scale = (max(abs(x) for v in vertices for x in v[0]) or 1.0) / 32767
    main = max(range(len(materials)), key=lambda i: amount[i])
    cull_none = any(materials[i]["cull"] == 0 for i in wanted)
    out = bytearray(far.HEADER.pack(far.MAGIC, far.VERSION, min(used_draws), main, len(vertices),
                                    len(indices), scale, *centre, radius, int(cull_none), kind,
                                    len(indices) // 3))
    out += BLOCK.pack(sum(1 << i for i in wanted), *low, *high, len(registers), 0)
    out += b"".join(registers)
    for p, n, asleep, awake in vertices:
        out += VERTEX.pack(*(n3d.quantize(x, scale, 32767) for x in p),
                           *(n3d.quantize(x, 1.0 / 127, 127) for x in n),
                           asleep[0], *awake, 255, *asleep[1:])
    out += struct.pack("<%dH" % len(indices), *indices)
    return bytes(out)


def _animated(animations):
    """The materials whose colours or textures an animation of the archive moves, lower case."""
    names = set()
    for name, c in animations:
        tables = {".btk": (0x1C,), ".btp": (0x1C,), ".bpk": (0x1C,), ".brk": (0x30, 0x34)}.get(
            name.lower()[-4:], ())
        order = ">" if c[:4] == b"J3D1" else "<"
        for at in tables:
            offset = struct.unpack_from(order + "I", c, 0x20 + at)[0]
            if offset:
                names.update(n.lower() for n in M.name_table(c, 0x20 + offset, order))
    return names


def _loss(joined, colours, materials, textures):
    """How far the middles of the triangles are from their true colour, 0 to 255: the mean over
    the surface. Drawings, writing and big stones lose too much and keep their textures."""
    total = weight = 0.0
    for mi, three, keys in joined:
        m, area = materials[mi], far._area(*(c[0] for c in three))
        tex = {}
        for tmap, (number, attribute) in _maps(m).items():
            uvs = [c[2].get(attribute) for c in three] if attribute is not None else [None]
            uv = None if None in uvs else [sum(c[i] for c in uvs) / 3 for i in range(2)]
            tex[tmap] = textures.sample(number, uv) if number != 0xFFFF else (255,) * 4
        true = _colour(m, {}, three[0][2], tex)
        mine = [sum(colours[k][2][i] for k in keys) / 3 for i in range(3)]
        total += area * sum(abs(a - b) for a, b in zip(true, mine)) / 3
        weight += area
    return total / weight if weight else 0.0


def build_planet(data, animations):
    """The .far of a planet's Wii (big-endian) J3D model, or None when it cannot have one."""
    found = n3d.blocks(data)
    materials = M.parse(data, *found["MAT3"])
    joints = far._joint_matrices(data, found)
    if joints is None or len(joints) != 1 or len(materials) > 64:
        return None
    if any(name.lower().endswith((".bva", ".bck", ".bca")) for name, _ in animations):
        return None
    moved = _animated(animations)
    wanted = {i for i, m in enumerate(materials)
              if far._opaque(m) and m["chans"][0][0] == 0 and m["name"].lower() not in moved}
    if not wanted:
        return None
    walk = far.shape_triangles(data, found, joints, far._draw_matrices(data, found), wanted)
    if walk is None or not walk[0]:
        return None
    triangles, used_draws = walk
    corners = [c[0] for _, three in triangles for c in three]
    radius = max(max(c[i] for c in corners) - min(c[i] for c in corners) for i in range(3)) / 2
    if radius > _LARGEST:
        return None
    textures = far._Textures(data, found, _TEXTURE_CELLS)
    sums, places, amount = {}, {}, [0] * len(materials)
    joined = _planet_triangles(triangles, materials, textures, radius)
    for mi, three, keys in joined:
        _gather(sums, materials[mi], three, keys, textures)
        amount[mi] += 1
        for corner, key in zip(three, keys):
            places.setdefault(key, corner)
    index_of, indices, colours = {}, [], {}
    for mi, _, keys in joined:
        for key in keys:
            if key not in colours:
                tex = {k: tuple(int(x / s[4] + 0.5) for x in s[:4])
                       for k, s in sums.get(key, {}).items()}
                place, _, v = places[key]
                colour = _colour(materials[mi], {}, v, tex)
                colours[key] = tuple(round(x, 2) for x in place), (0.0, 0.0, 1.0), colour, colour
            indices.append(index_of.setdefault(colours[key], len(index_of)))
    if not indices or len(index_of) > 65536 or _loss(joined, colours, materials, textures) > _LOSS:
        return None
    return _file(2, materials, wanted, used_draws, amount, [], list(index_of), indices)
