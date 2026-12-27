"""Gives the program a size that lets the console map it in large pages of memory.

place_program.py IN.elf OUT.elf    (the "place" rule of configure.py, after the link)

The processor remembers where 64 pages of memory are. For any other page it reads the tables the
system keeps in memory, up to 2 slow reads each time. The system gives a piece of memory pages of
1 MB or 64 KB, in place of 4 KB, only where the address the program sees and the real one agree in
their last 20 or 16 bits (Luma3DS relies on it: sysmodules/rosalina file_loader.c, loader paslr.c).
A CIA's program is put at the very end of the application's memory (3dbrew, Memory layout), so its
size decides: 0.25.58 was 5 MB and 1 page, all of it in pages of 4 KB.

The code, the constants and the data must fill whole megabytes. The first variables that start as
zero go into the file to fill the last one, so no memory is lost: only the file grows, and it is
packed compressed. The variables left after them fill whole pieces of 64 KB (under 64 KB lost).
platform/3ds/host/system.c does the same for the heaps.
"""
import struct
import sys

PAGE, LARGE, SECTION = 0x1000, 0x10000, 0x100000
PT_LOAD, READ_WRITE = 1, 6
HEADER = struct.Struct("<8I")  # type, offset, address, address, bytes in the file, in memory, flags, align


def up(value, unit):
    return (value + unit - 1) // unit * unit


def place(elf):
    """The program file with its writable part made to end on a whole megabyte."""
    assert elf[:7] == b"\x7fELF\x01\x01\x01", "not a 32-bit little-endian ELF"
    table, = struct.unpack_from("<I", elf, 28)
    size, count = struct.unpack_from("<2H", elf, 42)
    places = [table + i * size for i in range(count)]
    loads = [(at, *HEADER.unpack_from(elf, at)) for at in places
             if struct.unpack_from("<I", elf, at)[0] == PT_LOAD]
    assert loads and loads[-1][7] == READ_WRITE, "the last part is not the writable one"
    start = loads[0][3]
    assert start % SECTION == 0, "the program does not begin on a whole megabyte"
    at, kind, offset, address, real, in_file, in_memory, flags, align = loads[-1]

    end = address + in_memory
    data_end = start + up(up(address + in_file, PAGE) - start, SECTION)
    if data_end >= end:  # not enough variables to fill it: everything goes into the file
        data_end = up(end, SECTION)
        end = data_end
    else:
        end = data_end + up(end - data_end, LARGE)
    out = bytearray(elf)
    # The part moves to the end of the file, at the same place in a page (as loaders need it).
    out += bytes((address - len(out)) % PAGE)
    new_offset = len(out)
    out += elf[offset:offset + in_file] + bytes(data_end - address - in_file)
    HEADER.pack_into(out, at, kind, new_offset, address, real, data_end - address, end - address, flags, align)
    print("program: %d MB of code and data from 0x%X, then %d KB of variables (%d KB more than before)" %
          ((data_end - start) // SECTION, start, (end - data_end) // 1024, (end - address - in_memory) // 1024))
    return bytes(out)


def check():
    """A small program: what is loaded stays the same, and both sizes come out whole."""
    code, data = b"\x01" * 0x2345, b"\x02" * 0x678
    for variables in (0x100, 0x180000, 0x2F0123):
        head = bytearray(b"\x7fELF\x01\x01\x01" + bytes(45))
        struct.pack_into("<I", head, 28, 52)
        struct.pack_into("<2H", head, 42, 32, 2)
        head += HEADER.pack(1, 0x1000, 0x100000, 0x100000, len(code), len(code), 5, 0x1000)
        head += HEADER.pack(1, 0x4000, 0x103000, 0x103000, len(data), len(data) + variables, 6, 0x1000)
        elf = bytes(head).ljust(0x1000, b"\0") + code.ljust(0x3000, b"\0") + data
        out = place(elf)
        _, offset, address, _, in_file, in_memory, _, _ = HEADER.unpack_from(out, 84)
        assert out[:84] == elf[:84] and out[116:len(elf)] == elf[116:]
        assert offset % PAGE == address % PAGE and address == 0x103000
        assert out[offset:offset + in_file] == data + bytes(in_file - len(data)) == out[offset:]
        assert (address + in_file) % SECTION == 0 and (in_memory - in_file) % LARGE == 0
        assert len(data) + variables <= in_memory < len(data) + variables + SECTION + LARGE


if __name__ == "__main__":
    if sys.argv[1:] == ["--check"]:
        check()
    else:
        with open(sys.argv[1], "rb") as source:
            placed = place(source.read())
        with open(sys.argv[2], "wb") as target:
            target.write(placed)
