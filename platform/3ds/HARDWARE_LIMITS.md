# Wii effects the 3DS GPU cannot reproduce exactly

The PICA200 (Citro3D) has no equivalent of 2 Wii GX features the game relies on. This file
lists what each one does on the Wii, what the 3DS port draws instead, why, and what could
bring the result closer later. The New 3DS and the Old 3DS have the same GPU. Other GX features
the PICA does have in another form are handled in the renderer and are not listed: more than 6
TEV stages or 3 textures (several draws), destination alpha counting (stencil), EFB copies
(render to texture and captures).

What is off or reduced for speed or memory is in
[DETAILS.md, section 11](../../docs/DETAILS.md#11-new-3ds-and-old-3ds).

## 1. The depth buffer as a texture

**Wii.** `JUTTexture::capture(..., GX_TF_Z8, ...)` copies the top 8 bits of the EFB depth into a
texture, and a TEV stage reads it as a weight.

| User | Wii effect | 3DS today |
|---|---|---|
| `DepthOfFieldBlur` | blur mixed in by distance (far objects blurred, near ones sharp) | 3 rectangles of the blurred screen at depths along the ramp, each kept by the depth test to what lies beyond it: the blur grows in 3 steps |
| `ScreenBlurEffect` | previous frame blended, weighted by depth | previous frame blended uniformly |

**Why.** Citro3D's display transfer only converts colour formats, and a texture unit cannot
take the depth buffer as a depth format.

**Possible later (not verified on hardware).** The D24S8 depth buffer uses the same 8x8 tiled
layout as textures and render targets. Pointing an RGBA8 texture at its VRAM address would
give the depth's top byte in the G channel (bytes in memory: depth bits 0-7, 8-15, 16-23, then
stencil. RGBA8 texels are A, B, G, R). The values would still need remapping: the 3DS depth
is reversed (clip z in [-w, 0], 0 = far) and not distributed like GX's. It needs one test on
the console before any work.

## 2. Indirect textures

**Wii.** An indirect stage reads a texture and uses it to offset the texture coordinates of a
later TEV stage. This gives water refraction, heat haze, normal-map lighting and wavy screens.

**Why.** The PICA has no indirect stage: texture coordinates come only from the vertex shader
(or the fixed texture coordinate generator), never from another texture inside the same pass.

| User | Wii effect | 3DS today |
|---|---|---|
| J3D materials with indirect stages (`n3d` `FLAG_INDIRECT`) | distorted textures | approximated: the displaced texture is a blend of 2 to 4 samples, chosen by the indirect texture's value, and of 2 while the game runs behind, except for reflections, whose samples also sit further apart (`rvlDistortionPlan` and `setupDistortion` in `gx/native.cpp`). Where texture units or combiner stages run out, the average displacement alone. |
| 2 of those models: the black hole (`BlackHole.arc`) and the sky of Good Egg's secret room (`DimensionAir.arc`) | the picture bent as by a lens, by up to half a texture | followed point by point: each triangle on screen is cut into 64 (black hole) or 16 (sky), the CPU reads the indirect texture at each corner, and the coordinates move as GX would move them there (`lensCutsOf` in `gx/native.cpp`, `gx/native_clip.cpp`) |
| the crystals Mario breaks and the other models with `IndBendCrystal` (`CrystalCage*`, `CrystalBox*`, `LavaShellTower`, `LavaBreakColumn`, `MarioFreezeIce`, `SpinningBox`, `Rock`'s ice) | each facet shows its own piece of the screen behind | the same: the indirect texture is 4 flat quarters, so the texture matrix is sent once a quarter and each vertex names its own. Triangles over more quarters are cut once, and kept (`facetValues` in `gx/native.cpp`, "Facets that move the picture" in `gx/native_clip.cpp`) |
| `OceanRing*`, `OceanBowl` | the scene behind the water, tinted and bent, with small glints | the scene behind is there and tinted (`WaterRender3DS`), but not bent, and there are no glints |
| `WaterRoad`, `WhirlPool` | the scene behind, bent by the water | the water's own textures, without the scene behind |
| `NormalMapBase` (and `SimpleNormalMapObj`, `NormalMapTestObj`) | per-pixel normal-map lighting | the model drawn by the native renderer, without the normal map |
| `SpiderThread` | thread shading | drawn without the indirect term |
| `WaterCameraFilter` | underwater screen distortion | the colour and the distortion, with the offsets taken on the CPU at the corners of a 40x30 grid over the screen |
| JPA particles and nw4r layout materials with indirect stages | heat haze, wavy panes, launch star ripple | particles (`gx/particle.cpp`): each quad becomes a grid of up to 16x16 cells, and of 4x4 at the least when it is small on screen. The CPU reads the indirect texture at every grid point and moves texture coordinate 0 as GX would. Past 6144 grid vertices in a frame, the rest blend 2 samples or move by the average. Layout materials with 1 texture and 1 indirect stage, such as the smoke picture (`lyt_material.cpp`), blend 2 samples. Other layout materials are drawn without the offset. |

**Possible later.**
- Refraction of the water: the grid already used for the underwater screen, the particles and
  the 2 lens models could move the scene behind the water too. The result is smoother than the
  Wii's per-pixel offset, and it costs CPU time per frame.
- `NormalMapBase`: the PICA fragment lighting has bump mapping (a normal-map texture perturbing
  the normal per pixel). This is the closest native match, but it needs the object's lights
  translated into PICA fragment lights.

## Related limits that are not the GPU's

- **Mii 3D heads** (`MiiFacePartsHolder`, file select): drawn from the console's own face parts,
  `CFL_Res.dat` in a system title (`platform/3ds/rvl/rfl.cpp`). When it cannot be read, the heads
  and icons stay invisible.
- **THP movies**: converted to H.264 and played by the New 3DS's video decoder
  (`platform/3ds/host/movie.c`). The Old 3DS has no such decoder, so there `MoviePlayingSequence`
  skips each movie as the game itself skips FinalBattle.
- **ODH (Wii Message Board photos)**: the capture works, but the 3DS has no Message Board to
  receive it.
