/* Given to the linker as one more input (the link rule of configure.py). */
ASSERT(_start == 0x100000, "The program must begin with _start: see tools/3ds/hot_functions.ld")
