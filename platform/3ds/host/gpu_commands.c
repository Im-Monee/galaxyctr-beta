// ##############################################################################################
// # Faster GPU command writing                                                                 #
// #                                                                                            #
// # Every draw writes its registers and the shader's changed values into the frame's command   #
// # buffer through 3 library functions, a third of a draw's work on the Old 3DS outside the    #
// # game's own code (tools/3ds/tests/draw). This file stands in for them and writes the same   #
// # words:                                                                                     #
// #   GPUCMD_Add (libctru), through the linker's --wrap (configure.py). The library's serves   #
// #   what the short path below does not.                                                      #
// #   C3D_DrawElements (Citro3D), called by gfx.c as hostGpuDrawElements.                      #
// #   Citro3D's uniforms.c, whole: the linker takes a symbol from here before the library.     #
// #   Its scan of 96 changed flags reads 16 at a time.                                         #
// #                                                                                            #
// # The uniforms part is altered from Citro3D (https://github.com/devkitPro/citro3d),          #
// # Copyright (C) 2014-2018 fincs, zlib license.                                               #
// ##############################################################################################
#include <3ds.h>
#include <citro3d.h>

#include <string.h>

// ##############################################################################################
// # Register writes                                                                            #
// ##############################################################################################
void __real_GPUCMD_Add(u32 header, const u32* param, u32 count);

// A command is its first value, its header, then the other values, padded to an even count.
void __wrap_GPUCMD_Add(u32 header, const u32* param, u32 count) {
    const u32 offset = gpuCmdBufOffset;
    if (param == NULL || count - 1 >= 255 || gpuCmdBuf == NULL ||
        offset + count + 2 > gpuCmdBufSize) {
        __real_GPUCMD_Add(header, param, count);
        return;
    }
    u32* out = gpuCmdBuf + offset;
    out[0] = param[0];
    out[1] = header | (count - 1) << 20;
    if (count == 1) {
        gpuCmdBufOffset = offset + 2;
        return;
    }
    memcpy(out + 2, param + 1, (count - 1) * sizeof(u32));
    u32 end = offset + count + 1;
    if (end & 1) {
        gpuCmdBuf[end++] = 0;
    }
    gpuCmdBufOffset = end;
}

// ##############################################################################################
// # A draw                                                                                     #
// #                                                                                            #
// # Citro3D's C3D_DrawElements writes 11 or 15 registers, each through GPUCMD_Add: half of all #
// # the calls of a draw. These are the same words in one go. The first draw of a list stays    #
// # the library's (gfx.c, drawElements), which notes that the list drew: its end then flushes  #
// # the picture.                                                                               #
// ##############################################################################################
void C3Di_UpdateContext(void);  // Citro3D's: sends the state that changed

#define WRITE(reg, bytes) ((reg) | (bytes) << 16)  // the header of a single value
// A strip or a fan leaves out the 2 lines of the lists at each end of the draw.
#define DRAW(primitive, LISTS_ON, LISTS_OFF)                                                    \
    {primitive, WRITE(GPUREG_PRIMITIVE_CONFIG, 2), 1, WRITE(GPUREG_RESTART_PRIMITIVE, 15),      \
     0, WRITE(GPUREG_INDEXBUFFER_CONFIG, 15), 0, WRITE(GPUREG_NUMVERTICES, 15),                 \
     0, WRITE(GPUREG_VERTEX_OFFSET, 15), LISTS_ON                                               \
     0, WRITE(GPUREG_START_DRAW_FUNC0, 1), 1, WRITE(GPUREG_DRAWELEMENTS, 15),                   \
     1, WRITE(GPUREG_START_DRAW_FUNC0, 1), LISTS_OFF                                            \
     1, WRITE(GPUREG_VTX_FUNC, 15), 0, WRITE(GPUREG_PRIMITIVE_CONFIG, 8),                       \
     0, WRITE(GPUREG_PRIMITIVE_CONFIG, 8)}
#define LISTS(on) on, WRITE(GPUREG_GEOSTAGE_CONFIG, 2), on, WRITE(GPUREG_GEOSTAGE_CONFIG2, 2),
static const u32 kList[30] = DRAW(GPU_GEOMETRY_PRIM, LISTS(0x100), LISTS(0));
static const u32 kStrip[22] = DRAW(0, , );

// place: where the indices are, from the base of the buffers.
void hostGpuDrawElements(int primitive, u32 count, u32 place) {
    if ((s32)place < 0) {
        return;  // not in the memory the GPU reads
    }
    C3Di_UpdateContext();
    if (gpuCmdBufOffset + 30 > gpuCmdBufSize) {
        return;
    }
    u32* const out = gpuCmdBuf + gpuCmdBufOffset;
    if (primitive == GPU_TRIANGLES) {
        memcpy(out, kList, sizeof(kList));
        gpuCmdBufOffset += 30;
    } else {
        memcpy(out, kStrip, sizeof(kStrip));
        out[0] = primitive;
        gpuCmdBufOffset += 22;
    }
    out[4] = place | (u32)C3D_UNSIGNED_SHORT << 31;
    out[6] = count;
}

// ##############################################################################################
// # Shader values (Citro3D's uniforms.c)                                                       #
// ##############################################################################################
C3D_FVec C3D_FVUnif[2][C3D_FVUNIF_COUNT];
C3D_IVec C3D_IVUnif[2][C3D_IVUNIF_COUNT];
u16 C3D_BoolUnifs[2];
// Aligned: read by words.
bool C3D_FVUnifDirty[2][C3D_FVUNIF_COUNT] __attribute__((aligned(4)));
bool C3D_IVUnifDirty[2][C3D_IVUNIF_COUNT] __attribute__((aligned(4)));
bool C3D_BoolUnifsDirty[2];

static struct {
    bool dirty;
    int count;
    float24Uniform_s* data;
} sConstants[2];  // the bound program's own constants
static bool sFVEverDirty[2][C3D_FVUNIF_COUNT];

typedef u32 __attribute__((may_alias)) FlagWord;

void C3D_UpdateUniforms(GPU_SHADER_TYPE type) {
    const u32 offset =
        type == GPU_GEOMETRY_SHADER ? GPUREG_GSH_BOOLUNIFORM - GPUREG_VSH_BOOLUNIFORM : 0;
    bool* dirty = C3D_FVUnifDirty[type];
    if (sConstants[type].dirty) {
        for (int i = 0; i < sConstants[type].count; i++) {
            float24Uniform_s* u = &sConstants[type].data[i];
            GPUCMD_AddIncrementalWrites(GPUREG_VSH_FLOATUNIFORM_CONFIG + offset, (u32*)u, 4);
            dirty[u->id] = false;
        }
        sConstants[type].dirty = false;
    }

    // Each run of changed vectors: its first register, then the vectors.
    for (u32 i = 0; i < C3D_FVUNIF_COUNT;) {
        const FlagWord* flags = (const FlagWord*)(dirty + i);
        if ((i & 15) == 0 && (flags[0] | flags[1] | flags[2] | flags[3]) == 0) {
            i += 16;
            continue;
        }
        if (!dirty[i]) {
            i++;
            continue;
        }
        const u32 first = i;
        for (; i < C3D_FVUNIF_COUNT && dirty[i]; i++) {
            dirty[i] = false;
            sFVEverDirty[type][i] = true;
        }
        GPUCMD_AddWrite(GPUREG_VSH_FLOATUNIFORM_CONFIG + offset, 0x80000000 | first);
        GPUCMD_AddWrites(GPUREG_VSH_FLOATUNIFORM_DATA + offset,
                         (const u32*)&C3D_FVUnif[type][first], (i - first) * 4);
    }

    if (*(const FlagWord*)C3D_IVUnifDirty[type] != 0) {
        for (u32 i = 0; i < C3D_IVUNIF_COUNT; i++) {
            if (C3D_IVUnifDirty[type][i]) {
                GPUCMD_AddWrite(GPUREG_VSH_INTUNIFORM_I0 + offset + i, C3D_IVUnif[type][i]);
                C3D_IVUnifDirty[type][i] = false;
            }
        }
    }

    if (C3D_BoolUnifsDirty[type]) {
        GPUCMD_AddWrite(GPUREG_VSH_BOOLUNIFORM + offset, 0x7FFF0000 | C3D_BoolUnifs[type]);
        C3D_BoolUnifsDirty[type] = false;
    }
}

// Everything sent so far goes again. The integer vectors do not, as in Citro3D (it clears their
// flag where it means to set it).
void C3Di_DirtyUniforms(GPU_SHADER_TYPE type) {
    C3D_BoolUnifsDirty[type] = true;
    if (sConstants[type].count) {
        sConstants[type].dirty = true;
    }
    for (int i = 0; i < C3D_FVUNIF_COUNT; i++) {
        C3D_FVUnifDirty[type][i] |= sFVEverDirty[type][i];
    }
}

void C3Di_LoadShaderUniforms(shaderInstance_s* si) {
    const GPU_SHADER_TYPE type = si->dvle->type;
    if (si->boolUniformMask) {
        C3D_BoolUnifs[type] = (C3D_BoolUnifs[type] & ~si->boolUniformMask) | si->boolUniforms;
    }
    if (type == GPU_GEOMETRY_SHADER) {
        C3D_BoolUnifs[type] &= ~BIT(15);
    }
    C3D_BoolUnifsDirty[type] = true;
    for (int i = 0; i < 4; i++) {
        if (si->intUniformMask & BIT(i)) {
            C3D_IVUnif[type][i] = si->intUniforms[i];
            C3D_IVUnifDirty[type][i] = true;
        }
    }
    sConstants[type].dirty = true;
    sConstants[type].count = si->numFloat24Uniforms;
    sConstants[type].data = si->float24Uniforms;
}

void C3Di_ClearShaderUniforms(GPU_SHADER_TYPE type) {
    sConstants[type].dirty = false;
    sConstants[type].count = 0;
    sConstants[type].data = NULL;
}
