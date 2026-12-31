#!/usr/bin/env python3
"""Renders the four planets in the 3D banner's window from the disc's models.

  Gateway Galaxy   HeavensDoorMysteriousPlanet
  Good Egg Galaxy  DiskGardenPlanet, DorayakiFortressPlanet, and Dino Piranha's planet with its egg

It's a small software renderer that only uses the standard library. Each planet is rendered bigger
than its texture and then scaled down, so the edges are smooth.
"""

import math
import random
import struct
import sys
from pathlib import Path

# Rotation (a matrix, or yaw/pitch/roll in degrees), render size and lighting of each planet. crop is
# the part of the render that ends up in the texture. The lighting is ambient and diffuse from one
# direction, plus a rim light.
PLANETS = {
    "pGarden": dict(
        model="DiskGardenPlanet", turn=(38, 20, 15), size=520, saturation=1.35, contrast=0.30, dim=1.0,
        light=((0.55, 0.80, 0.30), (0.62, 0.60, 0.62), (1.45, 1.25, 0.95), 0.6, (1, 0.95, 0.8), 0.12)),
    "pDino": dict(
        model="DinoPackunBattlePlanet", turn=(262, 4, -50), size=300, zoom=0.92, saturation=1.15, contrast=0.15, dim=1.0,
        light=((-0.35, 0.55, 0.55), (0.62, 0.58, 0.60), (0.75, 0.68, 0.58), 1.1, (1, 0.97, 0.92), 0.4)),
    "pDisc": dict(
        model="DorayakiFortressPlanet", turn=(345, 19, -17), size=520, saturation=1.25, contrast=0.35, dim=1.12,
        light=((-0.30, 0.95, -0.08), (0.26, 0.26, 0.30), (1.15, 1.05, 0.85), 0.9, (0.9, 1, 0.8), 0.12)),
    "pGrass": dict(
        model="HeavensDoorMysteriousPlanet", size=900, zoom=0.62, down=45, saturation=1.45, contrast=0.35, dim=1.0,
        turn=((-0.1985086, -0.9392070, -0.2801509), (0.9714020, -0.1505435, -0.1836159), (0.1302784, -0.3085885, 0.9422317)),
        centre=(-1, -3, 15), radius=2104.0, distance=4153.7206, window=True,
        light=((-0.22, 0.93, 0.30), (0.40, 0.43, 0.46), (1.20, 1.15, 0.98), 0.55, (0.8, 1, 0.7), 0.12)),
}


# ##############################################################################################
# # Models                                                                                     #
# #                                                                                            #
# # Loads a J3D model (BDL) in its rest pose: joints (JNT1), hierarchy (INF1), vertex matrices #
# # (DRW1, EVP1), triangles (SHP1), and the first texture of each material.                    #
# ##############################################################################################
def multiply(a, b):
    """Multiplies two 3x4 matrices."""
    return [[a[r][0] * b[0][c] + a[r][1] * b[1][c] + a[r][2] * b[2][c] + (a[r][3] if c == 3 else 0.0) for c in range(4)] for r in range(3)]


def rotation(x, y, z):
    """Returns the rotation Rz * Ry * Rx. Angles are in radians."""
    cx, sx, cy, sy, cz, sz = math.cos(x), math.sin(x), math.cos(y), math.sin(y), math.cos(z), math.sin(z)
    return [[cz * cy, cz * sy * sx - sz * cx, cz * sy * cx + sz * sx],
            [sz * cy, sz * sy * sx + cz * cx, sz * sy * cx - cz * sx],
            [-sy, cy * sx, cy * cx]]


class Shape:
    """A mesh: name, blend mode, triangle indices, corners (position, normal, colour, uv) and texture."""


def names_at(model, table):
    out = []
    for i in range(struct.unpack_from(">H", model, table)[0]):
        start = table + struct.unpack_from(">H", model, table + 4 + 4 * i + 2)[0]
        out.append(model[start : model.index(b"\0", start)].decode("shift-jis", "replace"))
    return out


def load_model(model):
    # The converter's model reader is not on the builder's path by default.
    folder = str(Path(__file__).resolve().parents[1] / "3ds" / "native")
    if folder not in sys.path:
        sys.path.insert(0, folder)
    import n3d
    import texreduce

    def u(kind, offset):
        return struct.unpack_from(">" + kind, model, offset)

    blocks = {tag: at for tag, (at, _) in n3d.blocks(model).items()}
    vertices = n3d.VertexArrays(model, blocks["VTX1"], u("I", blocks["VTX1"] + 4)[0])

    joints = blocks["JNT1"]
    local = []
    for i in range(u("H", joints + 8)[0]):
        at = joints + u("I", joints + 12)[0] + 64 * i
        scale, turn, move = u("3f", at + 4), u("3h", at + 16), u("3f", at + 24)
        r = rotation(*(a * math.pi / 32768 for a in turn))
        local.append([[r[a][b] * scale[b] for b in range(3)] + [move[a]] for a in range(3)])

    # INF1 commands: 1 opens a level, 2 closes it, 0x10 joint, 0x11 material, 0x12 shape.
    world, uses = [None] * len(local), []
    stack, joint, material = [], -1, -1
    at = blocks["INF1"] + u("I", blocks["INF1"] + 20)[0]
    while True:
        kind, number = u("HH", at)
        at += 4
        if kind == 0:
            break
        if kind == 1:
            stack.append((joint, material))
        elif kind == 2:
            joint, material = stack.pop()
        elif kind == 0x10:
            world[number] = multiply(world[joint], local[number]) if joint >= 0 else local[number]
            joint = number
        elif kind == 0x11:
            material = number
        elif kind == 0x12:
            uses.append((number, material))

    # Vertex matrices: a single joint, or a weighted blend of several.
    mixed = []
    if "EVP1" in blocks:
        evp = blocks["EVP1"]
        counts, numbers, weights, inverses = (evp + o for o in u("4I", evp + 12))
        k = 0
        for i in range(u("H", evp + 8)[0]):
            total = [[0.0] * 4 for _ in range(3)]
            for _ in range(model[counts + i]):
                number, weight = u("H", numbers + 2 * k)[0], u("f", weights + 4 * k)[0]
                flat = u("12f", inverses + 48 * number)
                one = multiply(world[number], [flat[0:4], flat[4:8], flat[8:12]])
                total = [[total[r][c] + one[r][c] * weight for c in range(4)] for r in range(3)]
                k += 1
            mixed.append(total)
    drw = blocks["DRW1"]
    kinds, numbers = u("II", drw + 12)
    matrices = []
    for i in range(u("H", drw + 8)[0]):
        number = u("H", drw + numbers + 2 * i)[0]
        matrices.append(mixed[number] if model[drw + kinds + i] else world[number])

    tex = blocks["TEX1"]
    textures = {}

    def texture(i):
        if i not in textures:
            head = tex + u("I", tex + 12)[0] + 32 * i
            width, height = u("HH", head + 2)
            palette = head + u("I", head + 12)[0]
            data = model[head + u("I", head + 28)[0] :]
            if model[head] in (8, 9):
                r, g, b, a = decode_palette(model[head], data, width, height, model[head + 9], model[palette:], u("H", head + 10)[0])
            else:
                r, g, b, a = texreduce.decode(model[head], data, width, height)
            textures[i] = [width, height, model[head + 6], model[head + 7], [(r[k] / 255, g[k] / 255, b[k] / 255, a[k] / 255) for k in range(width * height)]]
        return textures[i]

    mat = blocks["MAT3"]
    offsets = u("30I", mat + 12)
    names = names_at(model, mat + offsets[2])
    shp = blocks["SHP1"]
    shapes = []
    for number, material in uses:
        out = Shape()
        entry = mat + offsets[0] + 0x14C * u("H", mat + offsets[1] + 2 * material)[0]
        out.name, out.blend = names[material], model[entry] == 4
        colour = u("H", entry + 8)[0]
        colour = [c / 255 for c in u("4B", mat + offsets[5] + 4 * colour)] if colour != 0xFFFF else [1.0] * 4
        stage = u("H", entry + 0x84)[0]
        out.texture = None if stage == 0xFFFF else texture(u("H", mat + offsets[15] + 2 * stage)[0])

        head = shp + u("I", shp + 12)[0] + 40 * number
        groups = u("H", head + 2)[0]
        described, first_matrix, first_group = u("3H", head + 4)
        at = shp + u("I", shp + 24)[0] + described
        attributes = []
        while u("I", at)[0] != 0xFF:
            attributes.append(u("II", at))
            at += 8
        used = [a for a, _ in attributes]
        slots, seen = [0] * 10, {}
        out.corners, out.triangles = [], []
        cache = {}

        def moved(kind, matrix, index):
            key = kind, matrix, index
            if key not in cache:
                x, y, z = vertices.read(kind, index)[:3]
                cache[key] = tuple(m[0] * x + m[1] * y + m[2] * z + (m[3] if kind == 9 else 0.0) for m in matrices[matrix])
            return cache[key]

        for g in range(groups):
            _, count, first = u("HHI", shp + u("I", shp + 36)[0] + 8 * (first_matrix + g))
            for k in range(count):
                slot = u("H", shp + u("I", shp + 28)[0] + 2 * (first + k))[0]
                if slot != 0xFFFF:
                    slots[k] = slot
            size, start = u("II", shp + u("I", shp + 40)[0] + 8 * (first_group + g))
            at = shp + u("I", shp + 32)[0] + start
            end = at + size
            while at < end and model[at]:
                op, count = model[at] & 0xF8, u("H", at + 1)[0]
                at += 3
                strip = []
                for _ in range(count):
                    c = {}
                    for attribute, how in attributes:
                        if how == 3:
                            c[attribute] = u("H", at)[0]
                            at += 2
                        else:
                            c[attribute] = model[at]
                            at += 1
                    key = (slots[c.get(0, 0) // 3], c[9], c.get(10), c.get(11), c.get(13))
                    if key not in seen:
                        seen[key] = len(out.corners)
                        out.corners.append((
                            moved(9, key[0], key[1]),
                            moved(10, key[0], key[2]) if 10 in used else (0.0, 0.0, 1.0),
                            [v / 255 for v in vertices.read(11, key[3])] if 11 in used and 11 in vertices.arrays else colour,
                            vertices.read(13, key[4]) if 13 in used and 13 in vertices.arrays else None))
                    strip.append(seen[key])
                if op == 0x98:
                    for k in range(count - 2):
                        out.triangles.append((strip[k + (k & 1)], strip[k + 1 - (k & 1)], strip[k + 2]))
                elif op == 0xA0:
                    out.triangles += [(strip[0], strip[k], strip[k + 1]) for k in range(1, count - 1)]
                elif op == 0x90:
                    out.triangles += [tuple(strip[k : k + 3]) for k in range(0, count - 2, 3)]
        if out.triangles:
            shapes.append(out)
    return shapes


def decode_palette(fmt, data, width, height, kind, palette, count):
    """Decodes C4 and C8 textures with an IA8, RGB565 or RGB5A3 palette."""
    colours = []
    for value in struct.unpack_from(f">{count}H", palette):
        if kind == 0:
            colours.append((value & 255,) * 3 + (value >> 8,))
        elif kind == 1:
            colours.append(((value >> 11) * 255 // 31, (value >> 5 & 63) * 255 // 63, (value & 31) * 255 // 31, 255))
        elif value >> 15:
            colours.append(((value >> 10 & 31) * 255 // 31, (value >> 5 & 31) * 255 // 31, (value & 31) * 255 // 31, 255))
        else:
            colours.append(((value >> 8 & 15) * 17, (value >> 4 & 15) * 17, (value & 15) * 17, (value >> 12 & 7) * 255 // 7))
    out, at, tall = [(0, 0, 0, 0)] * (width * height), 0, 8 if fmt == 8 else 4
    for tile_y in range(0, height, tall):
        for tile_x in range(0, width, 8):
            for y in range(tile_y, tile_y + tall):
                for x in range(tile_x, tile_x + 8):
                    value = data[at >> 1] >> (0 if at & 1 else 4) & 15 if fmt == 8 else data[at]
                    at += 1
                    if x < width and y < height:
                        out[y * width + x] = colours[min(value, count - 1)]
    return zip(*out)


# ##############################################################################################
# # Colour adjustments                                                                         #
# #                                                                                            #
# # The planets are tiny on screen, so some colours are simplified to make them easier to      #
# # recognize. Their shapes aren't changed.                                                    #
# ##############################################################################################
def recolour(texture, change):
    return texture[:4] + [[tuple(change(k, p[:3])) + (p[3],) for k, p in enumerate(texture[4])]]


def prepare(name, shapes, load):
    if name == "pDisc":
        for s in shapes:
            if s.name == "GrassMaskMat_v":
                width, height, texels = s.texture[0], s.texture[1], s.texture[4]
                mean = [sum(p[c] for p in texels) / len(texels) for c in range(3)]
                source = random.Random(3)
                noise = [[source.random() for _ in range(64)] for _ in range(64)]

                def grass(k, p):
                    x, y = k % width * 64 / width, k // width * 64 / height
                    i, j, fx, fy = int(x), int(y), x % 1, y % 1
                    a = noise[j][i] * (1 - fx) + noise[j][(i + 1) % 64] * fx
                    b = noise[(j + 1) % 64][i] * (1 - fx) + noise[(j + 1) % 64][(i + 1) % 64] * fx
                    n = 0.72 + 0.56 * (a * (1 - fy) + b * fy)
                    return [(mean[c] * 0.55 + p[c] * 0.12) * (0.75, 0.86, 0.55)[c] * n for c in range(3)]

                s.texture = recolour(s.texture, grass)
            elif s.name in ("BlockEdgeMat_v", "NoizeMat_v") and s.texture:
                s.texture = recolour(s.texture, lambda k, p: [p[c] * 0.5 + sum(p) / 3 * (0.60, 0.48, 0.36)[c] for c in range(3)])
    elif name == "pDino":
        for s in load("DinoPackunEggShell"):
            if "Crack" in s.name:
                continue
            s.name = "egg"
            s.corners = [((p[0] * 1.02 + 10, p[1] * 1.02 + 1090, p[2] * 1.02 + 20), normal, colour, uv)
                         for p, normal, colour, uv in s.corners]  # moves the egg onto its nest
            s.texture = recolour(s.texture, lambda k, p: [(p[c] * 0.25 + sum(p) / 3 * 0.75) * 1.5 for c in range(3)])
            shapes.append(s)
    return shapes


def tint(planet, name, points):
    """Returns the colour factors of a material, a function of the height, or None."""
    if planet == "pGrass":
        return (1.62, 1.42, 1.02) if name == "Kabe00_v" else None
    if planet == "pDisc":
        return (0.85, 0.80, 0.85) if name in ("BlockEdgeMat_v", "NoizeMat_v") else None
    if planet == "pDino":
        return None if name == "egg" else (1.15, 0.92, 0.72)
    if name in ("ConcreteMat_v", "WoodMat_v"):
        return lambda y: [1 + v * min(1, max(0, (y + 500) / 400)) for v in (0.9, 0.25, -0.38)]
    under = ("StoneWall2Mat_v", "StoneWall3Mat_v", "BrickUnderCastle_v", "SoilMat_v", "Soil_v", "Wood_v", "WoodPanelMat1_v")
    return (0.50, 0.60, 0.74) if name in under and points < -200 else None


# ##############################################################################################
# # Rendering                                                                                  #
# ##############################################################################################
def draw(planet, view, shapes):
    """Renders the planet. Returns size * size texels as (r, g, b, a), or None for empty ones."""
    size = view["size"]
    turn = view["turn"]
    if not isinstance(turn[0], tuple):
        yaw, pitch, roll = (math.radians(a) for a in turn)
        cy, sy, cp, sp, cr, sr = math.cos(yaw), math.sin(yaw), math.cos(pitch), math.sin(pitch), math.cos(roll), math.sin(roll)
        a = [[cy, 0, sy], [sp * sy, cp, -sp * cy], [-cp * sy, sp, cp * cy]]
        turn = [[cr * a[0][k] - sr * a[1][k] for k in range(3)], [sr * a[0][k] + cr * a[1][k] for k in range(3)], a[2]]
    if "centre" in view:
        centre, radius, distance = view["centre"], view["radius"], view["distance"]
    else:
        places = [c[0] for s in shapes for c in s.corners]
        centre = [(min(p[k] for p in places) + max(p[k] for p in places)) / 2 for k in range(3)]
        radius = max(math.dist(p, centre) for p in places)
        distance = radius / math.sin(math.radians(12.5))
    focus = size / 2 / math.tan(math.asin(radius / distance)) * view.get("zoom", 0.9)
    toward, ambient, diffuse, rim, rim_colour, wrap = view["light"]
    length = math.sqrt(sum(v * v for v in toward))
    toward = [v / length for v in toward]

    image, depth = [None] * (size * size), [1e18] * (size * size)
    for blend in (False, True):
        for s in shapes:
            if s.blend != blend:
                continue
            total = sum(s.corners[c][0][1] for t in s.triangles for c in t) / (3 * len(s.triangles))
            colouring = tint(planet, s.name, total)
            textured = s.texture is not None and s.corners[0][3] is not None
            ready = []
            for place, normal, colour, uv in s.corners:
                x, y, z = (place[k] - centre[k] for k in range(3))
                px, py, pz = (r[0] * x + r[1] * y + r[2] * z for r in turn)
                far = distance - pz
                nx, ny, nz = (r[0] * normal[0] + r[1] * normal[1] + r[2] * normal[2] for r in turn)
                length = math.sqrt(nx * nx + ny * ny + nz * nz) or 1.0
                facing = (nx * toward[0] + ny * toward[1] + nz * toward[2]) / length
                lit = min(1.0, max(0.0, (facing + wrap) / (1 + wrap)))
                edge = max(0.0, 1 - abs(nz / length)) ** 2.2 * min(1.0, max(0.0, facing * 0.9 + 0.25)) * rim
                own = colouring(place[1]) if callable(colouring) else colouring or (1, 1, 1)
                near = 1 / far if far > 0 else 0.0
                # Attributes are divided by depth for perspective-correct interpolation.
                ready.append((size / 2 + px * near * focus, size / 2 + view.get("down", 0) - py * near * focus, near,
                              *(colour[k] * (ambient[k] + diffuse[k] * lit + edge * rim_colour[k]) * own[k] * near for k in range(3)),
                              colour[3] * near, *((uv[0] * near, uv[1] * near) if textured else (0.0, 0.0))))
            if textured:
                tw, th, wrap_s, wrap_t, texels = s.texture
            for ia, ib, ic in s.triangles:
                a, b, c = ready[ia], ready[ib], ready[ic]
                if not (a[2] and b[2] and c[2]):
                    continue
                area = (b[0] - a[0]) * (c[1] - a[1]) - (c[0] - a[0]) * (b[1] - a[1])
                if abs(area) < 1e-9:
                    continue
                x0, x1 = max(0, math.ceil(min(a[0], b[0], c[0]) - 0.5)), min(size - 1, math.floor(max(a[0], b[0], c[0]) - 0.5))
                y0, y1 = max(0, math.ceil(min(a[1], b[1], c[1]) - 0.5)), min(size - 1, math.floor(max(a[1], b[1], c[1]) - 0.5))
                for y in range(y0, y1 + 1):
                    for x in range(x0, x1 + 1):
                        dx, dy = x + 0.5 - a[0], y + 0.5 - a[1]
                        wb = (dx * (c[1] - a[1]) - (c[0] - a[0]) * dy) / area
                        wc = ((b[0] - a[0]) * dy - dx * (b[1] - a[1])) / area
                        wa = 1 - wb - wc
                        if wa < 0 or wb < 0 or wc < 0:
                            continue
                        far = 1 / (a[2] * wa + b[2] * wb + c[2] * wc)
                        i = y * size + x
                        if far >= depth[i]:
                            continue
                        wa, wb, wc = wa * far, wb * far, wc * far
                        alpha = a[6] * wa + b[6] * wb + c[6] * wc
                        tr = tg = tb = 1.0
                        if textured:
                            u = math.floor((a[7] * wa + b[7] * wb + c[7] * wc) * tw)
                            v = math.floor((a[8] * wa + b[8] * wb + c[8] * wc) * th)
                            tr, tg, tb, ta = texels[repeat(v, wrap_t, th) * tw + repeat(u, wrap_s, tw)]
                            alpha *= ta
                        if not blend and alpha <= 0.5:
                            continue
                        colour = [(a[k] * wa + b[k] * wb + c[k] * wc) * t for k, t in ((3, tr), (4, tg), (5, tb))]
                        if blend:
                            alpha = min(1.0, alpha)
                            under = image[i] or (0.0, 0.0, 0.0, 0.0)
                            image[i] = tuple(under[k] * (1 - alpha) + colour[k] * alpha for k in range(3)) + (max(under[3], alpha),)
                        else:
                            image[i] = (*colour, 1.0)
                            depth[i] = far
    return image


def repeat(at, how, size):
    """Applies the texture's wrap mode: clamp, repeat or mirror."""
    if how == 1:
        return at % size
    if how == 0:
        return min(size - 1, max(0, at))
    at %= 2 * size
    return at if at < size else 2 * size - 1 - at


def window_edge(x, y):
    """Returns the window's opacity at a point of the 800x480 screen: 0 outside, 1 from 14 pixels inside."""
    across = 288 - 38 * abs((y - 259) / 146) ** 2.3 - abs(x - 400)
    bend = 8 * (1 - ((x - 400) / 250) ** 2)
    down = min(y - (114 + bend), (405 - bend) - y)
    d = 18 - math.hypot(max(18 - across, 0), max(18 - down, 0)) if across < 18 and down < 18 else min(across, down)
    t = min(1.0, max(0.0, d / 14))
    return t * t * (3 - 2 * t)


def shrink(image, view, crop, screen, width, height):
    """Crops, tones and scales the render to width x height. Values are from 0 to 255."""
    size = view["size"]
    x0, y0, x1, y1 = crop
    sums = [[0.0] * 4 for _ in range(width * height)]
    fx, fy = width / (x1 - x0), height / (y1 - y0)
    saturation, contrast, dim = view["saturation"], view["contrast"], view["dim"]

    def shares(at, factor, limit):
        a, b = at * factor, (at + 1) * factor
        first = int(a)
        if b <= first + 1 or first + 1 >= limit:
            return ((first, b - a),)
        return (first, first + 1 - a), (first + 1, b - first - 1)

    columns = [shares(x - x0, fx, width) for x in range(x0, x1)]
    for y in range(max(0, y0), min(size, y1)):
        rows = shares(y - y0, fy, height)
        for x in range(max(0, x0), min(size, x1)):
            p = image[y * size + x]
            if p is None:
                continue
            c = [min(1.0, max(0.0, v)) for v in p[:3]]
            grey = c[0] * 0.3 + c[1] * 0.59 + c[2] * 0.11
            alpha = p[3]
            if view.get("window"):
                alpha *= window_edge(screen[0] + (x + 0.5) * screen[2], screen[1] + (y + 0.5) * screen[2])
            for k in range(3):
                v = min(1.0, max(0.0, grey + (c[k] - grey) * saturation))
                c[k] = min(1.0, (v * (1 - contrast) + contrast * v * v * (3 - 2 * v)) * dim) * alpha
            for row, wy in rows:
                for column, wx in columns[x - x0]:
                    s, w = sums[row * width + column], wx * wy
                    s[0] += c[0] * w
                    s[1] += c[1] * w
                    s[2] += c[2] * w
                    s[3] += alpha * w
    return [tuple(min(255, round(v / max(s[3], 1e-3) * 255)) for v in s[:3]) + (min(255, round(s[3] * 255)),) for s in sums]


def planet_picture(name, spec, load):
    """Renders one planet texture. load(name) returns the meshes of a model on the disc."""
    view = PLANETS[name]
    shapes = prepare(name, load(view["model"]), load)
    return shrink(draw(name, view, shapes), view, spec["crop"], spec["screen"], spec["width"], spec["height"])
