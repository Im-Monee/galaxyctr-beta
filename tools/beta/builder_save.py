"""The Save File Converter: a Wii save of the game (GameData.bin) turned into a GalaxyCTR save.

The 3DS game writes its save with the Wii's layout (platform/3ds/rvl/nand.cpp), field by field
as the game's code does (src/Game/System, the serialize functions), with two differences:
  - every number is little-endian, the 3DS's order, where the Wii writes big-endian.
  - the names hashed with Japanese letters (MR::getHashCode over Shift-JIS bytes) hash their
    bytes as unsigned on the 3DS's ARM and as signed on the Wii, so the event flags and values
    with such names are saved under another hash (FLAG_NAMES, VALUE_NAMES).
So each chunk's numbers are turned around one by one, the two kinds of hashes are mapped, and
the file's checksum is made again. convert(data, WII, PORT) and back give the same bytes.

The file: a header (checksum, version 2, 19 user files, size) and the user files' names and
offsets (SaveDataFileAccessor). Each used user file is [1, chunk count, 0, 0] and its chunks,
each a signature, a hash, a size and the chunk's own data (BinaryDataChunkHolder)."""
import struct

WII, PORT = ">", "<"
VERSION = 2
USER_FILES = 19

# The event flags (GameEventFlagTable.cpp) and values (GameEventValueChecker.cpp) the save keeps
# by the hash of a Japanese name. The other names are ASCII and hash the same on both.
FLAG_NAMES = ("ハチマリオ初変身", "テレサマリオ初変身", "ホッパーマリオ初変身", "ファイアマリオ初変身",
              "アイスマリオ初変身", "フライングマリオ初変身", "無敵マリオ初変身", "ライフアップキノコ解説",
              "１ＵＰキノコ解説", "サーフィンチュートリアル", "タマコロチュートリアル", "[同期]ピーチ城浮上後",
              "[同期]バトラー情報Ａ", "[同期]スターピースレクチャー", "[同期]クッパスタープラント発見")
VALUE_NAMES = ("ペンギンレース[オーシャンリング]/hi", "ペンギンレース[オーシャンリング]/lo",
               "テレサレース[ファントム]/hi", "テレサレース[ファントム]/lo",
               "テレサレース[デスプロムナード]/hi", "テレサレース[デスプロムナード]/lo",
               "サーフィン[トライアル]/hi", "サーフィン[トライアル]/lo",
               "サーフィン[チャレンジ]/hi", "サーフィン[チャレンジ]/lo", "絵本既読章")


def name_hash(name, signed):
    """MR::getHashCode: hash = c + hash * 31 over the Shift-JIS bytes, c signed on the Wii."""
    value = 0
    for c in name.encode("cp932") if isinstance(name, str) else name:
        if signed and c >= 0x80:
            c -= 0x100
        value = (c + value * 31) & 0xFFFFFFFF
    return value


def hash_map(names, mask, src, dst):
    return {name_hash(n, src == WII) & mask: name_hash(n, dst == WII) & mask for n in names}


# The content headers' attributes (BinaryDataContentHeaderSerializer): the size of each number.
ATTRIBUTE_UNITS = {name_hash(n, False) & 0xFFFF: unit for n, unit in (
    ("mGalaxyName", 2), ("mPowerStarFlag", 1), ("mFirstPlayFlag", 1), ("mMaxCoinNum", 2),
    ("mTimeAnnounced", 8), ("mTimeSent", 8), ("mSentBytes", 4))}
UNIT_FORMATS = {1: "B", 2: "H", 4: "I", 8: "Q"}


class SaveError(ValueError):
    pass


def convert(data, src=WII, dst=PORT):
    """The save in data, written in src order, rewritten in dst order (WII or PORT)."""
    out = bytearray(data)

    def read(fmt, offset):
        return struct.unpack_from(src + fmt, data, offset)[0]

    def turn(fmt, offset, value=None):
        """Writes the number at offset in dst order, or value in its place. Returns the
        number as src read it."""
        old = read(fmt, offset)
        struct.pack_into(dst + fmt, out, offset, old if value is None else value)
        return old

    if len(data) < 16:
        raise SaveError("The file is too small to be a save of Super Mario Galaxy.")
    _, version, count, size = struct.unpack_from(src + "4I", data, 0)
    if (version, count) != (VERSION, USER_FILES) or not 16 + count * 16 <= size <= len(data):
        other = struct.unpack_from(dst + "2I", data, 4) == (VERSION, USER_FILES)
        raise SaveError("This is already a GalaxyCTR save." if other and src == WII else
                        "This is not a save of Super Mario Galaxy (GameData.bin).")
    if read("I", 0) != checksum(data[4:size], src):
        raise SaveError("The save is damaged: its checksum does not match.")
    for offset in range(4, 16, 4):
        turn("I", offset)
    places = []
    for index in range(count):
        entry = 16 + index * 16
        places.append(turn("I", entry + 12))
    places.append(size)
    flags = hash_map(FLAG_NAMES, 0x7FFF, src, dst)
    values = hash_map(VALUE_NAMES, 0xFFFF, src, dst)

    def content_header(at):
        """Turns a content header at 'at'.
        (header size, record size, [(offset, length, unit)])."""
        attributes, record = turn("H", at), turn("H", at + 2)
        found = []
        for number in range(attributes):
            name, offset = turn("H", at + 4 + number * 4), turn("H", at + 6 + number * 4)
            if name not in ATTRIBUTE_UNITS:
                raise SaveError("The save has an attribute this converter does not know "
                                f"({name:04X}).")
            found.append((offset, ATTRIBUTE_UNITS[name]))
        found.sort()
        ends = [offset for offset, _ in found[1:]] + [record]
        layout = [(o, end - o, unit) for (o, unit), end in zip(found, ends)]
        return 4 + attributes * 4, record, layout

    def turn_record(at, layout):
        for offset, length, unit in layout:
            for place in range(at + offset, at + offset + length - unit + 1, unit):
                turn(UNIT_FORMATS[unit], place)

    for start, end in zip(places, places[1:]):
        if start + 4 > end or data[start] != 1:
            continue  # an empty slot
        at = start + 4
        for _ in range(data[start + 1]):
            signature = struct.pack(">I", read("I", at)).decode("latin1")
            turn("I", at)
            turn("I", at + 4)
            chunk_size = turn("I", at + 8)
            body, length = at + 12, chunk_size - 12
            if chunk_size < 12 or at + chunk_size > end:
                raise SaveError("The save is damaged: a part of it is cut short.")
            if signature == "PLAY":  # u8 story, u32 star bits, u16 lives
                turn("I", body + 1)
                turn("H", body + 5)
            elif signature == "FLG1":  # u16: hash of the name (15 bits), on or off
                for place in range(body, body + length - 1, 2):
                    flag = read("H", place)
                    turn("H", place, flag & 0x8000 | flags.get(flag & 0x7FFF, flag & 0x7FFF))
            elif signature == "PCE1":  # the hungry Lumas' star bits, u16 each
                for place in range(body, body + length - 1, 2):
                    turn("H", place)
            elif signature == "SPN1":  # Launch Star paths: galaxies, then scenarios
                galaxy = body + 1
                for _ in range(data[body]):
                    turn("H", galaxy)
                    galaxy_size = turn("H", galaxy + 2)
                    scenario = galaxy + 6
                    for _ in range(data[galaxy + 4]):
                        scenario += turn("H", scenario)
                    galaxy += galaxy_size
            elif signature == "VLE1":  # u16 hash of the name, u16 value
                for place in range(body, body + length - 3, 4):
                    name = read("H", place)
                    turn("H", place, values.get(name, name))
                    turn("H", place + 2)
            elif signature == "GALA":  # galaxy count, a content header, a record each
                galaxies = turn("H", body)
                header, record, layout = content_header(body + 2)
                for number in range(galaxies):
                    turn_record(body + 2 + header + number * record, layout)
            elif signature == "SYSC":  # a content header, one record
                header, _, layout = content_header(body)
                turn_record(body + header, layout)
            elif signature == "MISC":  # u8 flag, OSTime (the same clock on both)
                turn("Q", body + 1)
            elif signature not in ("CONF", "MII "):  # bytes only
                raise SaveError("The save has a part this converter does not know "
                                f"({signature}).")
            at += chunk_size
    struct.pack_into(dst + "I", out, 0, checksum(out[4:size], dst))
    return bytes(out)


def checksum(data, order):
    """MR::calcCheckSum over the u16 words: (their sum << 16) | the sum of the inverted words."""
    words = struct.unpack_from(f"{order}{len(data) // 2}H", data)
    total = sum(words) & 0xFFFF
    inverted = sum(~w & 0xFFFF for w in words) & 0xFFFF
    return total << 16 | inverted


def check_port_save(data):
    """The 3DS game's own checks on a converted save: every flag and value hash is one of its
    (the self-check below, from the repository: the decomp's tables are not in the builder)."""
    import re
    from pathlib import Path

    root = Path(__file__).resolve().parents[2] / "src" / "Game" / "System"

    def names(file, pattern):
        text = (root / file).read_text(encoding="utf-8")
        return [n.encode("cp932") for n in re.findall(pattern, text)]

    flag_names = names("GameEventFlagTable.cpp", r'\{"([^"]+)", GameEventFlag::')
    value_names = names("GameEventValueChecker.cpp", r'\{"([^"]+)", ')
    flag_hashes = {name_hash(n, False) & 0x7FFF for n in flag_names}
    value_hashes = {name_hash(n, False) & 0xFFFF for n in value_names}
    convert(data, PORT, WII)  # the layout reads back
    _, _, count, size = struct.unpack_from("<4I", data, 0)
    places = [struct.unpack_from("<I", data, 16 + i * 16 + 12)[0] for i in range(count)] + [size]
    for start, end in zip(places, places[1:]):
        if start + 4 > end or data[start] != 1:
            continue
        at = start + 4
        for _ in range(data[start + 1]):
            signature, _, chunk_size = struct.unpack_from("<4s2I", data, at)
            body, length = at + 12, chunk_size - 12
            if signature == b"1GLF":
                for (flag,) in struct.iter_unpack("<H", data[body:body + length]):
                    assert flag & 0x7FFF in flag_hashes, hex(flag)
            if signature == b"1ELV":
                for name, _ in struct.iter_unpack("<2H", data[body:body + length]):
                    assert name in value_hashes, hex(name)
            at += chunk_size


if __name__ == "__main__":
    # Self-check: python3 builder_save.py <Wii GameData.bin> [<GalaxyCTR GameData.bin> ...]
    import sys

    wii = open(sys.argv[1], "rb").read()
    port = convert(wii)
    assert convert(port, PORT, WII) == wii, "a round trip changes the save"
    check_port_save(port)
    for path in sys.argv[2:]:
        mine = open(path, "rb").read()
        check_port_save(mine)
        assert convert(convert(mine, PORT, WII), WII, PORT) == mine
    try:
        convert(port)
        raise AssertionError("a converted save was taken as a Wii save")
    except SaveError:
        pass
    print(f"ok: {len(port)} bytes, {sum(a != b for a, b in zip(wii, port))} changed")
