#!/usr/bin/env python3
"""Builds the 3D HOME Menu banner from the user's disc.

The banner is a CGFX file (models, skeleton, animations and textures). branding/banner_*.bin has
that file with everything from the game taken out, plus a recipe for adding it back from the disc:

  pictures  Mario's textures: source texture, coordinates and lighting for each texel
  turns     Mario's joint rotations during the intro
  planets   offsets of the planet textures (see builder_banner_planets.py)
  dust      offsets of the sparkle textures
  logo      offsets of the Super Mario Galaxy logo's textures (that version only)
  points    vertex indices in the disc's models, a matrix per group, and small corrections

Uses only the standard library.
"""

import json
import math
import struct
import zlib

RECIPE_MAGIC = b"GCB1"


# ##############################################################################################
# # Disc files                                                                                 #
# #                                                                                            #
# # Readers for the original files, before they are converted for the 3DS: RARC archives, and  #
# # the positions and normals of J3D models (VTX1).                                            #
# ##############################################################################################
class BannerError(Exception):
    pass


def read_archive(path):
    """Returns the files of a RARC archive, keyed by lower-case name."""
    import yaz0

    data = path.read_bytes()
    if yaz0.is_compressed(data):
        data = yaz0.decompress(data)
    if data[:4] != b"RARC":
        raise BannerError(f"{path.name} is not an archive of the original disc.")
    start = 0x20 + struct.unpack_from(">I", data, 12)[0]
    _, _, count, entries, _, names = struct.unpack_from(">6I", data, 0x20)
    files = {}
    for i in range(count):
        entry = 0x20 + entries + 20 * i
        kind, offset, size = struct.unpack_from(">3I", data, entry + 4)
        if kind >> 24 & 1:
            name = 0x20 + names + (kind & 0xFFFFFF)
            files[bytes(data[name : data.index(0, name)]).decode("shift-jis", "replace").lower()] = bytes(
                data[start + offset : start + offset + size])
    return files


def read_points(model):
    """Returns the positions and normals of a J3D model (VTX1)."""
    block = 0x20
    while model[block : block + 4] != b"VTX1":
        block += struct.unpack_from(">I", model, block + 4)[0]
    size = struct.unpack_from(">I", model, block + 4)[0]
    offsets = struct.unpack_from(">14I", model, block + 8)
    found, entry = {}, block + offsets[0]
    while True:
        attribute, _, component, fraction = struct.unpack_from(">IIIB", model, entry)
        entry += 16
        if attribute == 0xFF:
            break
        if attribute not in (9, 10):  # GX_VA_POS, GX_VA_NRM
            continue
        if component != 3:
            raise BannerError("a model's points are not in the format the banner knows.")
        first = offsets[attribute - 8]
        last = min([o for o in offsets if o > first] + [size])
        count = (last - first) // 6
        values = struct.unpack_from(f">{count * 3}h", model, block + first)
        scale = 1.0 / (1 << fraction)
        found[attribute] = [(values[i] * scale, values[i + 1] * scale, values[i + 2] * scale) for i in range(0, count * 3, 3)]
    return found[9], found[10]


# ##############################################################################################
# # Vertices                                                                                   #
# #                                                                                            #
# # Mario and Luma's vertices come from the disc's models. A matrix moves each one into the    #
# # banner's pose, and the recipe has small corrections on top (in the CGFX file's units).     #
# ##############################################################################################
def place_points(sources, matrices, unit, normal_unit, points, normals):
    """Transforms the vertices and returns positions and normals as integers.

    sources holds (matrix index, position index, normal index) for each vertex."""
    positions_out, normals_out = [], []
    for group, p, n in sources:
        m = matrices[group]
        x, y, z = points[p]
        for r in (0, 4, 8):
            positions_out.append(round((m[r] * x + m[r + 1] * y + m[r + 2] * z + m[r + 3]) / unit))
        x, y, z = normals[n]
        a = [m[r] * x + m[r + 1] * y + m[r + 2] * z for r in (12, 15, 18)]
        length = (a[0] * a[0] + a[1] * a[1] + a[2] * a[2]) ** 0.5 or 1.0
        normals_out.extend(round(v / length / normal_unit) for v in a)
    return positions_out, normals_out


# ##############################################################################################
# # Textures                                                                                   #
# #                                                                                            #
# # Mario's textures are baked: for each texel, the recipe stores which disc texture to        #
# # sample, the position in it, and the lighting as a factor and an offset. The face has two   #
# # extra layers, for the irises and the eyelids. Uncovered texels copy the nearest covered    #
# # one, otherwise filtering and ETC1's 4x4 blocks make the edges black.                       #
# ##############################################################################################
A8, ETC1, ETC1A4, RGB565 = 8, 12, 13, 3  # PICA texture formats
PLAIN_WHITE = 100  # texture index for plain white


def read_textures(model):
    """Returns the textures of a model (TEX1) as (width, height, texels), with premultiplied alpha."""
    import texreduce

    block = 0x20
    while model[block : block + 4] != b"TEX1":
        block += struct.unpack_from(">I", model, block + 4)[0]
    count, headers = struct.unpack_from(">H2xI", model, block + 8)
    found, seen = [], {}
    for i in range(count):
        header = block + headers + 32 * i
        width, height = struct.unpack_from(">HH", model, header + 2)
        start = header + struct.unpack_from(">I", model, header + 28)[0]
        if start not in seen:
            channels = texreduce.decode(model[header], model[start:], width, height)
            seen[start] = (width, height, [(r * a / 255, g * a / 255, b * a / 255, a / 255) for r, g, b, a in zip(*channels)])
        found.append(seen[start])
    return found


def sample(texture, u, v):
    """Bilinear sample with repeat wrapping."""
    width, height, texels = texture
    x, y = u * width - 0.5, v * height - 0.5
    i, j = math.floor(x), math.floor(y)
    fx, fy = x - i, y - j
    top, bottom, i0, i1 = j % height * width, (j + 1) % height * width, i % width, (i + 1) % width
    a, b, c, d = texels[top + i0], texels[top + i1], texels[bottom + i0], texels[bottom + i1]
    wa, wb, wc, wd = (1 - fx) * (1 - fy), fx * (1 - fy), (1 - fx) * fy, fx * fy
    return [a[k] * wa + b[k] * wb + c[k] * wc + d[k] * wd for k in range(4)]


def undo_steps(data, kind, count, wrap):
    """Decodes delta-encoded columns."""
    values = struct.unpack(f"<{len(data) // struct.calcsize(kind)}{kind}", data)
    size = len(values) // count
    columns = []
    for c in range(count):
        value, column = 0, []
        for step in values[c * size : (c + 1) * size]:
            value = (value + step) % wrap
            column.append(value)
        columns.append(column)
    return list(zip(*columns))


def spread(pixels, width, height):
    """Fills empty (None) texels with the nearest filled texel."""
    edge = [i for i, p in enumerate(pixels) if p is not None]
    while edge:
        following = []
        for i in edge:
            x, y = i % width, i // width
            for j, inside in ((i - 1, x > 0), (i + 1, x < width - 1), (i - width, y > 0), (i + width, y < height - 1)):
                if inside and pixels[j] is None:
                    pixels[j] = pixels[i]
                    following.append(j)
        edge = following


def paint(recipe, i, spec, textures):
    """Renders one of Mario's textures. Returns the texels, top row first."""
    which = recipe.part(f"picture{i}.which", "b")
    where = undo_steps(recipe.part(f"picture{i}.where"), "H", 2, 0x10000)
    light = undo_steps(recipe.part(f"picture{i}.light"), "B", 3, 0x100)
    glow = undo_steps(recipe.part(f"picture{i}.glow"), "B", 3, 0x100)
    over = {}
    for k, number in enumerate(spec["layers"]):
        places = recipe.part(f"picture{i}.layer{k}.texels", "H")
        for t, (u, v) in zip(places, undo_steps(recipe.part(f"picture{i}.layer{k}.where"), "H", 2, 0x10000)):
            over.setdefault(t, []).append((textures[number], u, v))
    pixels, at = [None] * len(which), 0
    for t, number in enumerate(which):
        if number < 0:
            continue
        u, v = where[at]
        # The gloves are plain white, without the dark knuckle marks of the game's texture.
        r, g, b, _ = (255.0,) * 4 if number == PLAIN_WHITE else sample(textures[number], u / 4096, v / 4096)
        for texture, u, v in over.get(t, ()):
            lr, lg, lb, la = sample(texture, u / 4096, v / 4096)
            r, g, b = r * (1 - la) + lr, g * (1 - la) + lg, b * (1 - la) + lb
        pixels[t] = tuple(min(255, max(0, round(c * f / 64 + (o - 128) * 255 / 128)))
                          for c, f, o in zip((r, g, b), light[at], glow[at])) + (255,)
        at += 1
    spread(pixels, spec["width"], spec["height"])
    if spec.get("mask"):
        pixels = [p[:3] + (a,) for p, a in zip(pixels, recipe.part(f"picture{i}.mask"))]
    return pixels


def encode(pixels, width, height, form):
    """Encodes the texels in the GPU's layout: 8x8 tiles, bottom row first."""
    import texreduce

    if form in (ETC1, ETC1A4):
        channels = list(zip(*pixels))
        return texreduce._encode_native(texreduce.ETC1 if form == ETC1 else texreduce.ETC1A4, channels, (width, height))
    out = bytearray()
    order = sorted(((texreduce._morton(x, y), x, y) for y in range(8) for x in range(8)))
    for tile_y in range(0, height, 8):
        for tile_x in range(0, width, 8):
            for _, x, y in order:
                r, g, b, a = pixels[(height - 1 - tile_y - y) * width + tile_x + x]
                if form == RGB565:
                    out += struct.pack("<H", round(r * 31 / 255) << 11 | round(g * 63 / 255) << 5 | round(b * 31 / 255))
                else:
                    out.append(a)
    return bytes(out)


# ##############################################################################################
# # Mario's flight                                                                             #
# #                                                                                            #
# # During the intro, Mario's joints play the game's flying animation (SpaceFlyLoop) and blend #
# # into the banner's pose. Each key in the recipe stores the weight of the game's animation   #
# # and an offset.                                                                             #
# ##############################################################################################
def read_turns(animation):
    """Returns the rotation keys of a joint animation (ANK1).

    turns[joint][axis] is a list of (frame, angle, slope in, slope out)."""
    block = 0x20
    shift = animation[block + 9]
    joints, _, count, _ = struct.unpack_from(">4H", animation, block + 12)
    tables, _, rotations, _ = struct.unpack_from(">4I", animation, block + 20)
    values = struct.unpack_from(f">{count}h", animation, block + rotations)
    unit = math.pi / 32768 * (1 << shift)
    turns = []
    for joint in range(joints):
        axes = []
        for axis in range(3):
            size, first, both = struct.unpack_from(">3H", animation, block + tables + 54 * joint + 18 * axis + 6)
            if size == 1:
                axes.append([(0, values[first] * unit, 0.0, 0.0)])
                continue
            step = 4 if both else 3
            keys = [values[first + step * k : first + step * k + step] for k in range(size)]
            axes.append([(k[0], k[1] * unit, k[2] * unit, k[-1] * unit) for k in keys])
        turns.append(axes)
    return turns


def turn_at(keys, frame):
    if frame <= keys[0][0]:
        return keys[0][1]
    for a, b in zip(keys, keys[1:]):
        if frame < b[0]:
            h = b[0] - a[0]
            t = (frame - a[0]) / h
            return ((2 * t**3 - 3 * t * t + 1) * a[1] + (t**3 - 2 * t * t + t) * h * a[3]
                    + (3 * t * t - 2 * t**3) * b[1] + (t**3 - t * t) * h * b[2])
    return keys[-1][1]


def place_turns(recipe, turns, banner):
    parts = [recipe.part(f"turns.{k}", kind) for k, kind in (("at", "I"), ("joint", "H"), ("axis", "B"), ("frame", "d"), ("share", "d"), ("rest", "d"))]
    for at, joint, axis, frame, share, rest in zip(*parts):
        struct.pack_into("<f", banner, at, turn_at(turns[joint][axis], frame) * share + rest)


# ##############################################################################################
# # Sparkles and Super Mario Galaxy logo                                                       #
# #                                                                                            #
# # Both banners use the sparkles. The logo is built from the title screen's layout            #
# # (LayoutData/TitleLogo.arc), with the TM sign and the glow of the letters merged into the   #
# # texture, and from the star and ring particles (ParticleData/Effect.arc).                   #
# ##############################################################################################
def read_layout_picture(tpl):
    """Returns the first texture of a TPL file as (width, height, texels), values from 0 to 1."""
    import texreduce

    header = struct.unpack_from(">I", tpl, struct.unpack_from(">I", tpl, 8)[0])[0]
    height, width, form, data = struct.unpack_from(">HHII", tpl, header)
    return width, height, [tuple(c / 255 for c in p) for p in zip(*texreduce.decode(form, tpl[data:], width, height))]


def read_particle_pictures(effects, names):
    """Returns the named textures of particles.jpc (the TEX1 blocks after the emitters)."""
    import texreduce

    at, found = struct.unpack_from(">I", effects, 12)[0], {}
    while len(found) < len(names):
        if effects[at : at + 4] != b"TEX1":
            raise BannerError("the game's particle textures are not where the banner looks for them.")
        name = effects[at + 12 : at + 32].rstrip(b"\0").decode("ascii", "replace")
        if name in names:
            head = at + 32
            width, height = struct.unpack_from(">HH", effects, head + 2)
            data = effects[head + struct.unpack_from(">I", effects, head + 28)[0] :]
            found[name] = width, height, [tuple(c / 255 for c in p) for p in zip(*texreduce.decode(effects[head], data, width, height))]
        at += struct.unpack_from(">I", effects, at + 4)[0]
    return found


def resize(picture, width, height, sharp=False):
    """Resizes by area averaging, or with a Lanczos filter to keep thin outlines sharp."""
    def weights(old, new):
        ratio, out = old / new, []
        for i in range(new):
            if sharp:
                centre, reach = (i + 0.5) * ratio, 3 * max(1.0, ratio)
                first, last = max(0, int(centre - reach + 0.5)), min(old, int(centre + reach + 0.5))
                row = []
                for k in range(first, last):
                    x = (k + 0.5 - centre) / max(1.0, ratio) * math.pi
                    row.append(1.0 if abs(x) < 1e-9 else math.sin(x) / x * math.sin(x / 3) / (x / 3))
            else:
                a, b = i * ratio, (i + 1) * ratio
                first, last = int(a), min(old, math.ceil(b - 1e-9))
                row = [min(b, k + 1) - max(a, k) for k in range(first, last)]
            total = sum(row)
            out.append((first, [w / total for w in row]))
        return out

    old_width, old_height, texels = picture
    count = len(texels[0])
    across, columns = [], weights(old_width, width)
    for y in range(old_height):
        line = texels[y * old_width : (y + 1) * old_width]
        across += [[sum(p[c] * w for p, w in zip(line[first:], row)) for c in range(count)] for first, row in columns]
    out = []
    for first, row in weights(old_height, height):
        for x in range(width):
            out.append([sum(across[(first + k) * width + x][c] * w for k, w in enumerate(row)) for c in range(count)])
    return width, height, out


def finish(texels):
    return [tuple(min(255, max(0, int(c * 255 + 0.5))) for c in p) for p in texels]


def sparkles(files):
    """Builds the sparkle texture: 3 particles (rows) in 4 colours (columns)."""
    names = ("mr_glow01_i", "mr_kirakira00_ia", "E3_SMG_Logo00_i")
    found = read_particle_pictures(read_archive(files / "ParticleData" / "Effect.arc")["particles.jpc"], names)
    atlas = [(0.0,) * 4] * (128 * 128)
    for row, name in enumerate(names):
        width, height, texels = found[name]
        light = resize((width, height, [(p[3] if name.endswith("_ia") else p[0],) for p in texels]), 28, 28, True)[2]
        for column, colour in enumerate(((0.1059, 0.6188, 0.9898), (0.95, 0.72, 0.25), (0.85, 0.45, 0.8), (0.3, 0.8, 0.6))):
            for k, (v,) in enumerate(light):
                v = min(1.0, max(0.0, v))
                w = v ** (0.9 if row else 1.6)
                t = min(1.0, max(0.0, (w - 0.25) / 0.55))
                t = t * t * (3 - 2 * t)
                a = min(1.0, v**0.75 * 1.058)
                atlas[(row * 32 + 2 + k // 28) * 128 + column * 32 + 2 + k % 28] = (*((c * (1 - t) + t) * a for c in colour), a)
    return finish([[min(1.0, c / max(p[3], 1e-5)) for c in p[:3]] + [p[3]] for p in resize((128, 128, atlas), 64, 64, True)[2]])


def galaxy_logo(files):
    """Builds the logo's textures, keyed by texture name. Values are from 0 to 255."""
    layout = read_archive(files / "LayoutData" / "TitleLogo.arc")
    pictures = {n: read_layout_picture(layout[f"mytitle{n}.tpl"]) for n in ("logo", "logotm", "logobloom", "mask", "space", "speculum")}
    stars = ("mr_kirakira03_i", "mr_kirakira01_ia", "mr_specring02")
    stars = [read_particle_pictures(read_archive(files / "ParticleData" / "Effect.arc")["particles.jpc"], stars)[n] for n in stars]
    out = {}

    def lifted(c):  # applies the layout's black colour
        return c + (1 - c) * 20 / 255

    # Letters with the TM sign on top and an additive glow, in premultiplied alpha.
    width, height, letters = pictures["logo"]
    letters = [[lifted(c) * p[3] for c in p[:3]] + [p[3]] for p in letters]
    sign_width, sign_height, sign = resize(pictures["logotm"], 22, 14, True)
    for y in range(min(sign_height, height - 243)):
        for x in range(sign_width):
            p, m = letters[(243 + y) * width + 406 + x], min(1.0, max(0.0, sign[y * sign_width + x][0]))
            p[:3] = [c * (1 - m) + m for c in p[:3]]
            p[3] += m * (1 - p[3])
    light_width, light_height, light = pictures["speculum"]
    for y in range(light_height):
        for x in range(light_width):
            p, m = letters[(124 + y) * width + 132 + x], light[y * light_width + x][0] ** 2
            p[:3] = [min(1.0, c + m) for c in p[:3]]
            p[3] += m * (1 - p[3])
    _, _, small = resize((width, height, letters), 256, 128, True)
    out["gctr"] = finish([[c / max(p[3], 1e-5) for c in p[:3]] + [p[3]] for p in small])

    out["space"] = finish([[lifted(c) for c in p[:3]] + [1.0] for p in resize(pictures["space"], 256, 32)[2]])
    out["lhole"] = finish([[0, 0, 0, 1 - p[0]] for p in resize(pictures["mask"], 128, 32)[2]])
    out["bloom"] = finish([[0, 0, 0, p[0]] for p in resize(
        (*pictures["logobloom"][:2], [(p[0] * (40 + 215 * p[0]) / 255,) for p in pictures["logobloom"][2]]), 128, 64)[2]])

    # The two gold stars and the ring. The fourth slot is unused.
    cells = []
    for i, picture in enumerate(stars):
        cell = resize(picture, 32, 32)[2]
        if i < 2:
            cell = [[g / 255 * (1 - p[0]) + p[0] for g in (111, 39, 0)] + [p[3] if i else p[0]] for p in cell]
        else:
            cell = [[c * p[3] for c in p[:3]] + [1.0] if 0 < k % 32 < 31 and 0 < k // 32 < 31 else [0.0] * 4 for k, p in enumerate(cell)]
        cells.append(cell)
    cells.append([[0.0] * 4] * 1024)
    out["kira"] = finish([cells[x // 32][y * 32 + x % 32] for y in range(32) for x in range(128)])
    return out


# ##############################################################################################
# # Recipe                                                                                     #
# ##############################################################################################
class Recipe:
    """Reader for banner_*.bin: magic, header size, JSON header, then the data blocks."""

    def __init__(self, data):
        if data[:4] != RECIPE_MAGIC:
            raise BannerError("the banner's recipe is damaged.")
        data = zlib.decompress(data[4:])
        size = struct.unpack_from("<I", data)[0]
        self.header = json.loads(data[4 : 4 + size])
        self.body = data[4 + size :]

    def part(self, name, kind=None):
        offset, size = self.header["parts"][name]
        data = self.body[offset : offset + size]
        return data if kind is None else struct.unpack(f"<{size // struct.calcsize(kind)}{kind}", data)


def make_banner(recipe, files):
    """Returns the finished CGFX file. files is the disc's "files" folder."""
    recipe = Recipe(recipe)
    banner = bytearray(recipe.part("file"))
    models = {}
    for i, mesh in enumerate(recipe.header["points"]):
        which, group, number, normal = (recipe.part(f"points{i}.{k}", "H") for k in ("model", "group", "position", "normal"))
        matrices = recipe.part(f"points{i}.matrices", "d")
        matrices = [matrices[k : k + 21] for k in range(0, len(matrices), 21)]
        points, normals = [], []
        sources = []
        first = {}
        for k in sorted(set(which)):
            archive, member = recipe.header["models"][k]
            if k not in models:
                members = read_archive(files / "ObjectData" / archive)
                if member not in members:
                    raise BannerError(f"{archive} has no {member}.")
                models[k] = read_points(members[member])
            first[k] = (len(points), len(normals))
            points += models[k][0]
            normals += models[k][1]
        for k, g, p, n in zip(which, group, number, normal):
            sources.append((g, first[k][0] + p, first[k][1] + n))
        placed = place_points(sources, matrices, mesh["unit"], mesh["normal_unit"], points, normals)
        for values, key, at, kind in zip(placed, ("moved", "turned"), (mesh["at"], mesh["normals_at"]), "hh"):
            values = [v + d for v, d in zip(values, recipe.part(f"points{i}.{key}", "h"))]
            struct.pack_into(f"<{len(values)}{kind}", banner, at, *values)
    member = recipe.header["flight"]
    place_turns(recipe, read_turns(read_archive(files / "ObjectData" / "MarioAnime.arc")[member]), banner)

    def put(spec, pixels):
        data = encode(pixels, spec["width"], spec["height"], spec["format"])
        if len(data) != spec["size"]:
            raise BannerError(f"the picture {spec['name']} came out at the wrong size.")
        banner[spec["at"] : spec["at"] + len(data)] = data

    archive, member = recipe.header["models"][0]
    textures = read_textures(read_archive(files / "ObjectData" / archive)[member])
    for i, spec in enumerate(recipe.header["pictures"]):
        put(spec, paint(recipe, i, spec, textures))

    import builder_banner_planets

    def load(name):
        members = read_archive(files / "ObjectData" / f"{name}.arc")
        return builder_banner_planets.load_model(members[f"{name.lower()}.bdl"])

    for spec in recipe.header["planets"]:
        put(spec, builder_banner_planets.planet_picture(spec["name"], spec, load))

    put(recipe.header["dust"], sparkles(files))
    if recipe.header["logo"]:
        pictures = galaxy_logo(files)
        for spec in recipe.header["logo"]:
            put(spec, pictures[spec["name"]])
    return bytes(banner)
