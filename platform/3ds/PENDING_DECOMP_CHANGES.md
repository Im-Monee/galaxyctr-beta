# Changes to the decompiled code

Changes the 3DS port needs in `src/`, `include/` or `libs/`. They live only on the private
`3ds-port` branch, and each one keeps the Wii build bit-identical (verified against
`build.sha1` after every change).

## Pending

- **Mii heads on 3DS**: `MiiFacePartsHolder::drawExtra()` skips the Wii RFL GX material setup
  and draws each head through `RFLDrawOpa`. The 3DS implementation reads the system
  `CFL_Res.dat` component archive through the host FS bridge and submits the real face, hair,
  forehead, nose, nose-line, beard and glasses model sections as native Citro3D triangles.
  The face-provided hair, nose/glasses and goatee anchors are applied before the shared Wii
  scale. The selected `MiiData` controls the face, hair, nose, beard and glasses indices,
  sizes, positions, hair variant, skin colour and hair colour. Eyes, eyebrows, mouth, mole,
  makeup and wrinkles are decoded into a transparent CFL face canvas and drawn on the
  corresponding face-canvas model. The first implementation covers the normal expression
  with CPU ETC1/ETC1A4 decoding. Expression-specific masks and exact dual-colour CFL
  compositing remain approximated. The shared model origin is lowered on 3DS to match the
  Wii file-select placement. The CPU decoder's 128x128 temporary buffer and 64x64 canvas use static
  storage because the 3DS thread stack cannot hold the former. This avoids a stack fault while
  composing the decals. The ETC1A4 decoder keeps its 8-byte alpha plane separate from the
  following 8-byte ETC1 colour block and indexes alpha relative to each block. Eye and eyebrow
  placement reads their full 32-bit packed MiiData fields rather than truncating them to 16 bits.
  All fields after the eye pair use the packed MiiData offsets from libctru, including nose,
  mouth, mustache, beard, glasses and mole.

## Temporary (remove once the sound archive is fully converted)

- `src/JSystem/JAudio2/JAUSectionHeap.cpp` `isWaveLoaded`: returns true for a wave bank that
  does not exist, so the game does not wait forever for the waves the partial sound archive
  leaves out.

## Done

- **Citro3D values and state of the hand-written 3DS draws match the Wii** (2026-10-22, Claude). GX values
  now go through one table (`platform/3ds/include/GXToCitro3D.hpp`, the GX register translation's
  tables): depth comparisons reversed, blend equation/factors, cull (`GX_CULL_BACK` is
  `GPU_CULL_FRONT_CCW`, as the native renderer).
  - Depth: `DrawUtil.cpp` shadow volumes (`GX_GEQUAL`), `ClipFieldFillDraw.cpp` (`GX_ALWAYS`), `KirairaChain.cpp`
    and `ElectricRailMoving.cpp` (`GX_LEQUAL`, world-space view mode), `MarioActorSpecialDraw.cpp` (`GX_GREATER`),
    `WaterRender3DS.hpp`. `DrawUtil.cpp` `clearZBuffer` writes the far plane at z = 0 (z = 1 was clipped).
  - Blend: `MarioSearchLight.cpp`, `StarPointerBlur.cpp`, `MarioActorSpecialDraw.cpp`, `ImageEffectLocalUtil.cpp`,
    `ShadowVolumeDrawer.cpp` (add, then reverse subtract), `VolumeModelDrawer.cpp`, `MarioShadow.cpp`.
  - Cull: `SnowFloor.cpp`, `SnowFloorTile.cpp`, `OceanRingPipeOutside.cpp`, `AstroDomeOrbit.cpp`,
    `ShadowSurfaceDrawer.cpp`, `BigBubbleGoalArea.cpp`.
  - `ClipFieldFillDraw.cpp`: the Wii's pixel projection and fill blend mode. `WhirlPoolAccelerator.cpp` and
    `SpinDriverPathDrawer.cpp`: their `GX_GREATER 0` alpha compare.
  - `ElectricRail.cpp` `ElectricRailShadowDrawer::drawShape` sends only vertices (the pass state is
    `ShadowVolumeDrawer::draw`'s, as on the Wii).
  - `DirectDraw.cpp`: every draw takes the setters' state (blend, alpha compare, depth, scissor). Z is
    written only through an enabled Z test (as `GXSetZMode`). `drawJ2DPictureTriangles` blends further
    textures as J2DPicture's stages (previous x (1 - k) + texture x k, then the vertex colour).
  - Particles (`JPABaseShape.cpp`): `setGX` sets blend, Z mode and alpha compare. Prm/env TEV colours
    and the shape's colour/alpha modes are drawn by `TDDraw::drawParticleTriangles`. The billboards
    passed one colour where six were read.

- **3DS frame end runs the native renderer's per-frame work** (`src/Game/System/MainLoopFramework.cpp`):
  `endRender` calls `rvl3DSEndFrame()` before `hostGfxEndFrame`. The GX parser that used to run it at
  the frame copy is no longer entered, so the native and texture caches never aged and the per-frame
  log never ran. (2026-10-22, Claude)
- **Layouts, J2D and 2D particles use their own projection and matrices on 3DS** (2026-10-22, Claude):
  - `src/Game/Util/DrawUtil.cpp` `setupDrawForNW4RLayout` loads the layout's orthographic projection
    (the Wii's `GXSetProjection`), culling and depth test off.
  - `src/nw4r/lyt/lyt_pane.cpp` `Pane::LoadMtx` loads the pane matrix as the DirectDraw view matrix
    (the Wii's `GXLoadPosMtxImm`).
  - `src/nw4r/lyt/lyt_material.cpp` `Material::SetupGX` sets the material's alpha compare and blend mode.
  - `src/JSystem/J2DGraph/J2DOrthoGraph.cpp` `setPort`/`setLookat`, `J2DGrafContext.cpp` `fillBox` and
    `J2DPicture.cpp` draw with the graph's projection and their own matrix (DirectDraw view mode 3).
  - `src/JSystem/JParticle/JPAEmitterManager.cpp` (+ `JPAEmitterManager.hpp` `JPASetDirectProjection`)
    and `src/Game/Effect/ParticleDrawExecutor.cpp` `draw2D`: the 2D groups keep the orthographic
    projection, and `closeDirect` no longer runs after every emitter (it put the camera view back, so
    every emitter but the first was transformed twice).
  - `src/Game/Util/DirectDraw.cpp`: view mode 3 keeps the caller's matrices, `closeDirect` resets
    only the 3D modes, `setDirectScissor` stores x0, y0, x1, y1 as `HostGfxState` expects.
  Before, the layout quads used whatever camera projection and view an unrelated draw had left: a
  pane at z = 0 with an identity view got clip w = 0 (the "native UI quad rejected" log lines).

- **3DS startup no longer initializes the Wii GX FIFO** (`src/Game/System/GameSystem.cpp`):
  `GameSystem::initGX` returns before allocating the Wii FIFO or calling `GXInit` on 3DS.
  The `GXInit.c` translation unit remains in the target only because it owns the shared
  `__GXData` compatibility state still consumed by the parser and SDK texture/state helpers.
  No 3DS startup path enters the Wii FIFO initialization.
- **3DS draw-sync recovery no longer re-enters the Wii FIFO** (`src/Game/System/DrawSyncManager.cpp`,
  `src/Game/System/MainLoopFramework.cpp`): reset handling, draw-done waits and the GX abort alarm
  are native-target no-ops. The Wii callback, alarm, FIFO reset and abort command sequence remain
  unchanged for the original build. Frame presentation still uses the existing native host end-frame
  path.
- **3DS frame clear and presentation use the host render target** (`platform/3ds/host/host.h`,
  `platform/3ds/host/gfx.c`, `src/Game/System/MainLoopFramework.cpp`): clear operations begin and
  clear the Citro3D target directly, while XFB exchange/copy is skipped and `hostGfxEndFrame`
  presents the target at `endRender`. This removes the Wii EFB-copy protocol from the 3DS frame
  lifecycle while retaining GX FIFO processing for legacy command streams that have not yet been
  migrated.
- **J3D display-list drawing is explicitly disabled on 3DS** (`src/JSystem/J3DGraphBase/J3DShape.cpp`,
  `src/JSystem/J3DGraphBase/J3DPacket.cpp`, `src/JSystem/J3DGraphBase/J3DShapeDraw.cpp`,
  `src/Game/System/ShapePacketUserData.cpp`, `src/Game/Player/J3DModelX.cpp`): native `.n3d`
  packets remain the only model draw path. Direct Wii display-list entry points return without
  submitting GX commands on 3DS. The original implementations remain unchanged for Wii.
- **Remaining legacy draw callers no longer submit GX on 3DS** (`src/JSystem/JUtility/JUTVideo.cpp`,
  `src/JSystem/JParticle/JPABaseShape.cpp`, `src/Game/System/Overwrite.cpp`,
  `src/Game/Enemy/KirairaChain.cpp`, `src/Game/MapObj/ElectricRail.cpp`,
  `src/Game/MapObj/ElectricRailMoving.cpp`, `src/Game/MapObj/NormalMapBase.cpp`):
  single-buffer XFB copy, the rotational particle shape, JPA compatibility display lists,
  Kiraira's display-list rope, electric-rail display-list shadows, and normal-map shape setup
  use the existing native implementation where available or return explicitly on 3DS.
  Object-level auditing confirms no 3DS object retains unresolved references to
  `GXCallDisplayList`, `GXCopyDisp`, `GXDrawDone`, or display-list/FIFO setup APIs.
- **Camera/progression projection setters no longer write GX state on 3DS** (`src/Game/Util/CameraUtil.cpp`,
  `src/Game/Scene/ScenarioSelectScene.cpp`): native projection state remains owned by the Citro3D
  direct renderer. The original GX projection writes remain available on Wii. `JUTVideo` also
  avoids registering the Wii draw-done callback on 3DS.
- **Direct draw utility services are native-only on 3DS** (`src/Game/Util/DirectDraw.cpp`,
  `src/Game/Util/DirectDrawUtil.cpp`, `src/Game/Util/DrawUtil.cpp`): shared camera,
  projection, primitive setup, texture, model and legacy GX utility paths are excluded from
  the 3DS translation units. The existing Citro3D direct helpers are used where available.
  Unsupported EFB-copy, J3D setup and framebuffer utility operations are explicit no-ops
  rather than hidden GX fallbacks.
- **Procedural-geometry limitations are recorded for the next compositing pass**:
  `BezierSurface` still omits Wii normal/texture-generator interpolation, arbitrary J3D
  shadow-volume meshes remain skipped on 3DS, and the EFB/raster-scroll/dark-mask services
  of `MarioActorSpecialDraw` remain explicit workarounds. These are visual-parity gaps,
  not hidden GX fallbacks.
- **Screen effects and compositing are native-only in the 3DS target** (`src/Game/Screen`):
  the shared capture/blur/bloom, depth-of-field, screen-alpha, star-pointer blur, Home
  Button, ODH capture and THP GX entry points no longer emit GX. Existing direct overlays
  remain available where already converted. Wii EFB-copy, TEV/indirect blur, depth-alpha
  capture, video YUV conversion and ODH JPEG capture are explicit 3DS skips pending a
  framebuffer-native implementation. This preserves the zero-GX invariant but does not
  claim visual parity for those effects.
- **Star Pointer depth peek uses the native 3DS render target** (`src/Game/Screen/StarPointerDirector.cpp`):
  the 3DS path calls `hostGfxPeekEfb` directly and runs the depth callback immediately,
  replacing Wii draw-sync/`GXPeekZ` without entering the GX parser. Color EFB capture,
  alpha/depth texture capture, THP YUV conversion and ODH JPEG capture remain open.
- **Star Pointer blur uses native textured strips** (`src/Game/Screen/StarPointerBlur.cpp`):
  the Wii two-pass texture strip is rebuilt as horizontal and vertical Citro3D triangle
  strips using the existing direct 2D submitter. Pointer depth probing and layout
  behaviour are unchanged. The texture remains subject to the native JUT texture bridge.
- **Framebuffer capture services use the native render target** (`src/Game/Screen/CaptureScreenDirector.cpp`,
  `src/Game/Screen/ScreenAlphaCapture.cpp`, `src/Game/Screen/GalaxyMapController.cpp`,
  `src/Game/Screen/ImageEffectLocalUtil.cpp`): color and alpha capture requests no
  longer return before invoking the native JUT texture bridge, and image-effect
  overlays submit through DirectDraw. Tile requests currently capture the native
  target as a whole because the host texture bridge owns the render-target crop.
- **ODH JPEG capture uses native CPU readback** (`platform/3ds/host/gfx.c`,
  `src/Game/Screen/OdhConverter.cpp`): the requested 488x328 render-target region is
  read back and encoded by the existing ODH RGB565 encoder without GX copy commands.
- **THP YUV video uses a native conversion path** (`src/Game/Screen/THPDraw.c`,
  `src/Game/Screen/THPDrawNative.cpp`): decoded YUV420 frames are converted to RGBA
  on the CPU, uploaded through a JUT texture and drawn with DirectDraw. Wii GX setup
  and TEV conversion remain unchanged.
- **NormalMapBase submits converted native model packets** (`src/Game/MapObj/NormalMapBase.cpp`):
  the 3DS path no longer drops the object. It enumerates the model's converted `.n3d`
  material packets and submits representable shapes through `rvlNativeBegin`/
  `rvlNativePacket`, preserving model transforms, animation, and the actor's resolved
  `ActorLightInfo`. The Wii indirect normal-map TEV lighting is still not equivalent:
  normal/gradient/indirect textures, BTK transforms, light matrices, thresholds, and
  back-light modes require a dedicated native pass rather than the ordinary material
  conversion.
- **Mario Search Light uses a native 2D beam fallback** (`src/Game/Player/MarioSearchLight.cpp`):
  the 3DS path preserves the swim/jet/talk/cooldown gates and fade timing, then submits
  a depth-disabled translucent projected beam rectangle through `TDDraw`. The Wii
  stencil-like front/back cone intersection remains unavailable, so this is an explicit
  visual approximation rather than a GX fallback.
- **Talk depth peek uses the native 3DS render target** (`src/Game/NPC/TalkDirector.cpp`):
  the 3DS path uses `hostGfxPeekEfb` and reconstructs the world position with the active
  camera matrices, replacing Wii draw-sync and `GXPeekZ`. `JUTTexture::capture` is also
  explicitly disabled on 3DS until a native texture ownership path is added. Screen
  effects therefore cannot silently enter the GX copy implementation.
- **Legacy DOL texture capture is disabled on 3DS** (`src/Game/System/Overwrite.cpp`,
  `src/Game/Player/MarioShadow.cpp`): `captureDolTexture` and its copy-filter setup no
  longer emit GX. The Mario shadow alpha-copy result remains a documented visual gap until
  native EFB-to-texture ownership is implemented.
- **Removed 2026-10-22 (Claude):** the scenario/zone-list, `GalaxyStatusAccessor` and
  `StageDataHolder` null guards added on 2026-10-20. They only hid the consequence of a CIA built
  with the non-existent stage `BeachBowlGalaxy:1` (Beach Bowl is `HeavenlyBeachGalaxy`). The files
  are back to their committed state.
- **Ring beam shadow strips use DirectDraw** (`src/Game/Enemy/RingBeam.cpp`, 3DS):
  the four shadow-volume triangle strips now submit world-space vertices through the
  Citro3D direct strip helper. Wii immediate-mode setup and submission remain unchanged.
- **FireBall light colour uses `Color8`** (`src/Game/Enemy/FireBall.cpp`):
  the light colour constant no longer depends on the Wii GX colour type. Its channel values
  and point-light behaviour are unchanged.
- **Boss point-light colours use `Color8`** (`src/Game/Boss/TripodBossCore.cpp`):
  the three point-light requests now use the engine's platform-independent colour type
  instead of the Wii GX colour type. This removes a non-rendering GX dependency from the
  Boss sources without changing the colour values or light behaviour.
- **JParticle submits use Citro3D** (`src/Game/Effect/ParticleDrawExecutor.cpp`,
  `src/JSystem/JParticle/*`, `include/Game/Util/DirectDraw.hpp`,
  `src/Game/Util/DirectDraw.cpp`, `libs/JSystem/include/JSystem/JParticle/JPAResourceManager.hpp`):
  the 3DS particle executor and JPA shape paths now submit billboard, point, line and stripe
  geometry through the direct Citro3D backend. Particle point/line sizing, emitter TEV
  registration, child-shape setup, extended-texture setup, clip-mode restoration and
  resource TEV/array/indirect setup are excluded from the 3DS target. They cannot invoke
  the GX backend after native geometry submission. Wii GX state, array, TEV and indirect
  setup remains available only to the non-3DS build.
- **J3D DrawBuffer is native-only on 3DS** (`src/Game/System/DrawBuffer.cpp`,
  `platform/3ds/gx/native.cpp`, `platform/3ds/host/debug.c`):
  the 3DS draw buffer always routes model packets through the `.n3d` Citro3D renderer,
  and model registration is no longer gated by the debug `native=1` option. Unsupported
  packet features are counted and skipped by the native path instead of falling back to
  GX display lists. `native=2/3/4` remains available for material diagnostics.
- **J3D palette textures use the native Citro3D decoder** (`platform/3ds/gx/native.cpp`):
  C4, C8 and C14X2 textures are accepted by the native material path because
  `rvl3DSGetNativeTIMGTexture` expands their palettes to RGBA8. They no longer trigger a
  GX fallback.
- Native submit failures now propagate to the J3D packet path, so a rejected native draw is not
  reported as a successful native submission or silently counted as rendered.
- **Native J3D packets no longer reject model LOD flags** (`platform/3ds/gx/native.cpp`):
  LOD selection is resolved by the active J3D packet before native submission, so models
  carrying `J3DMdlFlag_EnableLOD` use their converted shape/material tables instead of
  being discarded before the packet renderer runs.
- **J2D base rectangles and pictures use the direct Citro3D path on 3DS**
  (`src/JSystem/J2DGraph/J2DGrafContext.cpp`, `src/JSystem/J2DGraph/J2DOrthoGraph.cpp`,
  `src/JSystem/J2DGraph/J2DPicture.cpp`, `include/Game/Util/DirectDraw.hpp`,
  `src/Game/Util/DirectDraw.cpp`): colored fill boxes, port setup, scissor setup,
  orthographic matrix setup, `draw`, `drawOut` and `drawTexCoord` no longer emit GX commands
  on 3DS. The direct picture path preserves corner colours, alpha modulation, mirroring,
  rotated coordinates and the explicit picture transform. Up to three picture textures are
  composed by native Citro3D stages. A fourth texture is submitted by an explicit native
  alpha-blended pass because the host interface exposes three texture coordinates. The
  native scissor state is applied to direct geometry, and `setTevMode` is a 3DS no-op so
  it cannot re-enter the GX backend.
- **J3D special cases use native workarounds** (`src/Game/System/ShapePacketUserData.cpp`,
  `src/Game/System/Overwrite.cpp`, `src/Game/Player/J3DModelX.cpp`,
  `platform/3ds/gx/native.cpp`):
  CPU-skin vertices now retain their source VTX1 position index in `.n3d`. The native path
  reads the current `J3DVertexBuffer` arrays after `J3DSkinDeform` and uploads them with the
  packet base matrix. Matrixless shapes use the packet base matrix, missing matrix tables use
  the base matrix, and LOD packets use the active J3D shape selection. Packed U8/S8/U16/S16
  position and normal arrays are decoded according to their declared GX component type rather
  than being treated as signed 16-bit data. The associated GX display-list calls are excluded
  from the 3DS target.
- **Native material conversion reports texture-unit overflow** (`tools/3ds/native/mat.py`):
  materials that require more than the three texture units exposed by the native packet format
  now fail conversion instead of silently binding an unassigned texture source. Existing
  `FLAG_INEXACT` records retain their previous approximation/statistics meaning and remain
  rejected by the runtime for compatibility with already-generated files. They still require
  native multi-pass decomposition before this coverage item can be considered complete.
- **Native packets reject truncated materials** (`platform/3ds/gx/native.cpp`):
  materials exceeding the six-stage/three-unit native limits are counted as material fallbacks
  and skipped before upload. Deliberate `FLAG_INEXACT` approximations remain renderable. This
  prevents valid approximated materials from disappearing while the native multipass
  representation is being implemented. The packet never re-enters the Wii GX path on 3DS.
- **Native packets reject malformed shape tables** (`platform/3ds/gx/native.cpp`):
  unknown shape modes and groups with more than ten matrix entries are counted as shape
  fallbacks instead of being silently clamped to the native palette size.
- **Native model registration validates `.n3d` tables** (`platform/3ds/gx/native.cpp`):
  header offsets, count arithmetic, shape modes/strides, group-table locations and material
  stage/unit limits are checked before allocating or retaining the registration block. Invalid
  files are rejected without partially initialized model state.
- Shape vertex strides are checked against the attribute mask during registration, including
  position format, source-position, normal/colour, UV and texture-matrix fields. Malformed
  vertex records cannot reach the decoder.
- Group records are checked after loading as well: matrix count and vertex/index count limits
  are enforced before the model is retained, while zero-sized groups remain accepted for
  assets whose primitive decoder intentionally emits no triangles.
- The loader uses the source file size to validate every table and vertex/index payload range.
  Aligned but out-of-file offsets are rejected before any native draw can read them.
- Triangle index counts must be multiples of three, and each decoded index is checked against
  its group's vertex count before the index is rebased into the native arena.
- Group matrix references are checked against the J3D model draw-matrix table. Only the
  `0xFFFF` carry-forward sentinel may bypass that range check.
- A group cannot begin with `0xFFFF`: the converter resolves carry-forward entries before
  serialization, so an unresolved first entry is malformed and rejected by registration.
- Native packet failures now propagate even after an earlier group was submitted. Partial
  geometry is never reported as a fully successful packet. The 3DS display-list path remains
  disabled, so this does not reintroduce a GX fallback.
- Matrix submission checks both animation sources before dereferencing them. Missing
  `J3DMtxBuffer` or draw matrices are reported as unsupported packet data instead of crashing
  or using an incomplete transform.
- Native packet entry now validates the packet, shape, model, model-data and base-matrix
  pointers before reading any J3D state.
- Native group uploads invalidate the cached `Upload` record before rebuilding it, close the
  source file on every allocation/range failure, and reject missing CPU-skinned normal data.
  Failed transient or persistent uploads cannot be reused as successful submissions.
- Native material validation also rejects texgen tables larger than the eight entries supported
  by the serialized material and deferred texture-matrix decoder.
- Native packet submission verifies that its `rvlNativeBegin()` model context is initialized,
  live and belongs to the packet's model. Out-of-order or stale packet calls are rejected
  instead of using global draw state from another model.
- Concat-view packets now reject a missing animation matrix table instead of silently drawing
  with the packet base matrix, which could produce visibly incorrect joint transforms.
- CPU-skinning setup now validates position/normal component types and fractional-bit ranges
  before decoding. Unknown formats no longer fall through to signed-16 decoding or undefined
  shifts.
- Material snapshots and native begin now reject missing J3D TEV/color blocks, out-of-range
  material indices and invalid material nodes before reading animated colors, constants or
  texture matrices.
- Native begin rejects models without model data before consulting the registered `.n3d`
  resource table.
- The 3DS RVLFaceLib bridge now retains per-character model matrices and expressions,
  validates model lifecycle and draw settings, and exposes `RFLGetExpression`. These values
  are ready for the native Mii geometry submit instead of being discarded by empty stubs.
- EFB capture now rejects null destination addresses and coefficient buffers at both the GX
  cache boundary and host copy boundary. Invalid copies cannot leave a consumer with a
  success-shaped texture mapping.
- 3DS depth-of-field now uses the native texture blur helper over the captured frame instead
  of compositing an unfiltered copy. The remaining difference from Wii is the absence of
  depth-weighted multi-target reconstruction.
- 3DS bloom now also uses the native multi-sample blur helper for its additive composite. The
  remaining approximation is that Wii's luminance threshold and two-level blur chain are not
  yet represented as separate native render targets.
- Native THP YUV conversion now handles odd frame dimensions with ceil-divided chroma
  addressing and rejects non-positive draw rectangles.
- Native ODH capture validates framebuffer/encoded-image limits, rejects oversized encoder
  results, and returns numeric zero for an unavailable image size instead of a null pointer
  converted to `u32`.
- Material records are checked for valid active texture-map/coordinate pairs and explicit
  `0xFFFF/0xFF` sentinels on unused units before registration. Active texture indices are also
  checked against the J3D model's actual texture table. A missing texture table is accepted only
  when the material has no active texture units.
- The currently generated native asset set contains 7 models and 7780 material records, all
  within the single-pass limits. The converter still rejects future overflow assets explicitly.
  No overflow material is silently packaged or rendered.
- Native draw failures are now separated from light-configuration diagnostics: a rejected host
  submit is counted as `FB_SUBMIT`, while `FB_LIGHTS` remains reserved for an actual
  non-representable actor-light configuration.
- Actor-light channel masks are checked before submission. Colour channels may request only
  the two physical `ActorLightInfo` lights, while alpha channels may additionally request the
  dedicated alpha slot. Other GX light slots are rejected as `FB_LIGHTS` instead of silently
  dropping their contributions.
- The native shader exposes six light uniform slots. `ActorLightInfo` supplies at most two
  physical lights for each colour/alpha channel, so a representable actor-light submission
  stays within that budget. `buildGpuTransform` remains the final guard for any future light
  source extension.
- **The native converter preserves matrix-table overflow for validation** (`tools/3ds/native/n3d.py`):
  SHP1 groups are no longer truncated to ten matrices while decoding. An asset exceeding the
  `.n3d` group limit now fails conversion with an explicit error before a file is written.
- **Native asset conversion fails on incomplete output** (`tools/3ds/native/build_native.py`):
  conversion failures are still written to `report.txt`, but the converter now exits nonzero
  after reporting them. Build automation cannot mistake a partially converted native asset set
  for complete coverage.
- **Residual gameplay rendering utilities are native-only on 3DS** (`src/Game/Util`,
  `src/Game/Map`, `src/Game/MapObj`, `src/Game/Player`, `src/Game/LiveActor`,
  `src/Game/Enemy`, `src/Game/Boss`): the remaining direct geometry, water, shadow,
  footprint, fur, snow, search-light, ribbon and special-draw paths either use the
  existing Citro3D helpers or explicit 3DS workarounds. A per-source 3DS preprocessing
  audit found no active GX function calls in these directories. Wii implementations
  remain in the non-3DS branches.
- **J3DModelX delegates packet-owned draws to native J3D** (`src/Game/Player/J3DModelX.cpp`):
  when a standard `J3DModel` owner exists, its packet is submitted through the native
  Citro3D renderer. Standalone J3DModelX display-list-only draws are skipped on 3DS rather
  than entering GX.
- **Shadow volume model fallbacks are explicit on 3DS** (`src/Game/LiveActor/ShadowVolumeFlatModel.cpp`,
  `VolumeModelDrawer.cpp`): arbitrary J3D display-list volume meshes use a native bounding-box
  approximation rather than invoking `MR::drawSimpleModel`/GX. Parametric box, line, sphere,
  oval and cylinder shadows continue through the direct Citro3D geometry helpers.
- **Collision shadow alpha passes use direct Citro3D geometry** (`src/Game/Player/MarioShadow.cpp`):
  the two Wii destination-alpha texture passes now write the equivalent alpha mask from the
  available parametric collision-shadow box instead of becoming unconditional no-ops.
- **Bezier surface strips use direct Citro3D geometry** (`src/Game/Util/BezierSurface.cpp`,
  `src/Game/Ride/BigBubble.cpp`): triangle strips are expanded to triangle submits on 3DS,
  avoiding immediate GX geometry. The native workaround intentionally ignores Wii-only normal/
  texture-generator state. The generated positions remain identical.
- **Mario special draw GX services are excluded on 3DS** (`src/Game/Player/MarioActorSpecialDraw.cpp`):
  screen-box EFB capture, raster-scroll framebuffer copies, dynamic display-list material
  updates, and the dark-mask alpha-buffer path return explicitly on 3DS. Procedural spin
  lines, sphere masks, and wall-blend rectangles use DirectDraw state where supported.
- **J3D reset generators and collision-shadow GX paths are excluded on 3DS**
  (`src/JSystem/J3DGraphBase/J3DSys.cpp`, `src/Game/Player/MarioShadow.cpp`):
  J3D draw/state reset methods no longer emit Wii GX command streams, texture-cache
  initialization is skipped, and collision-shadow modes that require destination-alpha
  or immediate-mode geometry return explicitly. Parametric volume shadows continue
  through the existing DirectDraw box helper. Wii behavior is unchanged.
- **Unsupported search-light and bubble material generators are explicit 3DS skips**
  (`src/Game/Player/MarioSearchLight.cpp`, `src/Game/MapObj/BigBubbleDrawer.cpp`):
  the Wii destination-alpha/TEV search-light pass and BigBubble's legacy material
  setup no longer submit GX on 3DS. Native model draws remain owned by the regular
  J3D path. The Wii implementations are unchanged.
- **Remaining Wii-only state generators are explicit 3DS skips**
  (`src/Game/NPC/MiiFacePartsHolder.cpp`, `src/Game/MapObj/FallOutFieldDraw.cpp`,
  `src/JSystem/JUtility/JUTTexture.cpp`, `src/JSystem/JUtility/JUTPalette.cpp`):
  Mii TEV/material setup, FallOutField destination-alpha compositing, and GX texture/TLUT
  object loading no longer emit GX on 3DS. Native texture decoders continue to consume
  the resource metadata directly. The original Wii paths remain unchanged.
- **Wii draw-done signaling is excluded on 3DS** (`src/JSystem/JUtility/JUTVideo.cpp`):
  `drawDoneStart` no longer enters the emulated Wii FIFO.

## Rendering paths on 3DS (state on Oct 24 2026)

This section replaces the 2026-10-21 list of "remaining active Wii-compatible rendering paths": since block 8 the 3DS target links no GX or GD function, and the GX interpreter (`processor`, `fifo`, `pixel`, `texture`, `pe`, `capture`, legacy `draw`) is deleted.
- J3D models draw natively from pre-converted `.n3d` files (`platform/3ds/gx/native.cpp`, `native_submit.cpp`, `native_clip.cpp`). Packets the native path cannot draw are skipped and counted in the log ("skipped unsupported packets"). They do not fall back to GX.
- Direct geometry (particles, lines, screen effects, procedural surfaces) draws through `TDDraw` (`src/Game/Util/DirectDraw.cpp`) and `hostGfxDraw`.
- nw4r layouts and glyphs use their TEV compiled into Citro3D combiners (block 3, `tev_compile.cpp`). `CharWriter` keeps its own native glyph path.
- Mii heads are drawn as the Mii's icon on a square (block 12): `src/RVLFaceLib` is not in the target.
- Limits the PICA cannot reproduce (depth as a texture, indirect textures) are in `platform/3ds/HARDWARE_LIMITS.md` (block 13).

## Native rendering migrations completed in the 2026-10-21 pass

- **nw4r glyphs use native textured triangles** (`src/nw4r/ut/ut_CharWriter.cpp`,
  `src/Game/Util/DirectDraw.cpp`, `platform/3ds/rvl/jut_texture.cpp`): supported
  3DS glyph quads now use the native texture decoder and colored triangle
  submission, preserving per-corner colors and the Wii path.
- **nw4r layout quads use the native texture path** (`src/nw4r/lyt/lyt_common.cpp`,
  `src/nw4r/lyt/lyt_material.cpp`): supported single-texture layout pictures are
  submitted as native triangles with vertex colors. Complex multi-stage/indirect
  TEV materials remain on the compatibility path.
- **Native J3D texture-matrix coverage was expanded** (`platform/3ds/gx/native.cpp`):
  material snapshots now cover the supported J3D matrix range through slot 7 and
  deferred POS/NRM/environment texture-matrix user data uses available native
  state. When a packet has user data but no calculated `J3DTexMtxObj`, the native
  path builds a temporary matrix object from the current material snapshot rather
  than dropping the packet. CPU-skinned models still require source vertex mappings
  absent from `.n3d`.
- **Native procedural strip submission was tightened** (`src/Game/Util/BezierSurface.cpp`):
  3DS strips use bounded native strip buffers with vertex-count validation.
- **DirectDraw state fidelity was improved** (`src/Game/Util/DirectDraw.cpp`):
  native line and textured-quad paths now honor explicit alpha-test and blend
  equation/factor state.
- **Native asset discovery is incremental** (`tools/3ds/convert_smg_files.py`,
  with `tools/3ds/native/build_native.py` as the project-side equivalent):
  `convert_smg_files.py --source smg\files --discover-native --native smg\native`
  scans already-converted little-endian archives, compares every discovered J3D
  model with the existing `.n3d` tree, and writes `smg\native\missing-native.txt`.
  It does not require the original Dolphin dump and never attempts unsafe reverse
  conversion of converted archives. Full conversion from original Wii files remains
  available separately.
- **Native extraction also accepts already converted J3D models**: the file converter detects
  the little-endian J3D signature produced by `build_files.py`, restores only the CPU-readable
  J3D tables to Wii layout, and then passes the model to the `.n3d` converter. Vertex arrays,
  display lists, texture pixels, and palettes are not byte-swapped indiscriminately. This
  allows native generation from an existing converted `smg\files` tree without the Dolphin
  originals.
- **The converter menu exposes all local native workflows**: local conversion, native-only
  generation from an existing converted tree, and missing-native discovery. The command-line
  equivalents are `--native-only` and `--discover-native`.
- **The converter now opens a local Tkinter GUI without arguments**:
  it provides `smg\files` and `smg\native` directory fields, Browse buttons, operation
  buttons, a log/progress view, and a recovery dialog for original, complete, and mixed
  conversion states. Each operation has an English caption, and the source validation checks
  required game directories, non-empty content, expected archive extensions, and recognizable
  Wii/3DS archive headers instead of accepting an arbitrary folder. The obsolete FTP mode has
  been removed. Validation runs on a worker thread, reports determinate progress while
  enumerating files and sampling archive headers, and keeps the Tkinter window responsive.
- **Native matrixless shapes now use the packet base matrix**:
  `J3DShpFlag_NoMtx` is handled explicitly in `platform/3ds/gx/native.cpp`, matching the
  original `J3DShape::drawFast` behavior instead of attempting to read joint matrices.
- **Native LOD models use the active packet**: models with `J3DMdlFlag_EnableLOD` are submitted
  through the native path using the shape and matrix selection already resolved by J3D.
- **Miis from Mii Maker's database** (`platform/3ds/rvl/rfl.cpp`, `platform/3ds/host/main.c`): the
  official RVLFaceLib database is Mii Maker's `CFL_DB.dat` (shared extdata 0xF000000B), read once,
  so `MiiSelect` lists and pages the Miis exactly as the Wii lists the Mii Channel's. The system
  Mii Selector applet is no longer opened (its call in `MiiSelect::appear` is gone, the file is as
  the original). Heads are drawn from the console's `CFL_Res.dat` with Citro3D, icons by a CPU
  rasteriser from the same parts. `MiiSelect::collectValidMiiIndex` keeps its 3DS reset of the
  counts.
- **Mirror plane read big-endian** (`src/Game/LiveActor/MirrorCamera.cpp`, `#ifdef __3DS__`):
  `setMirrorMapInfo` takes the mirror plane from the first position and normal of the mirror
  model. Those arrays are big-endian for the GX layer, so they are now read big-endian. Before,
  the plane had a garbage position and orientation (wrong or missing reflections).
- **`MR::downFracVtx` halves big-endian positions** (`src/Game/Util/ModelUtil.cpp`, `#ifdef __3DS__`):
  it lowers a model's position fraction by one bit and halves every s16 coordinate in place.
  The array is big-endian for the GX layer, so the halving now reads and writes big-endian.
  Before, every coordinate was destroyed (Dino Piranha's planet in EggStarGalaxy drawn as a box).
- **Fur layers read the GPU's big-endian data** (`src/Game/Util/FurShader.cpp`, `#ifdef __3DS__`):
  `CShader::calc` reads the model's positions, normals and texture coordinates and writes the
  pushed-out layer positions. `makeIndexData` / `checkBorderVtx` read vertex indices from the
  display lists. Those arrays stay big-endian for the GX layer, so they are now read and
  written big-endian. Before, every fur layer had garbage positions (Dino Piranha's planet in
  EggStarGalaxy drawn as a box).
- **Display lists read big-endian** (`J3DShapeDraw.cpp`): vertex counts in model display
  lists are read and written byte by byte.
- **`GXColor` read as a word** (`GXTev.c`, `GXLight.c`, `GXPixel.c` through
  `GX_COLOR_AS_U32` / `GX_COLORS10_*` in `GXRegs.h`, and `J3DTevStage::load` in
  `J3DTevs.hpp`): the colour bytes are assembled explicitly instead of read as a u32.
- **Functions with only an assembly body** (`TVec3::dot`, `JMAFastSqrt`,
  `JMAHermiteInterpolation`, `J3DCalcZValue`, `PSVECKillElement`, the s16
  `J3DHermiteInterpolation`): C versions that perform the same operations. GCC treats a
  missing return as unreachable, which made functions fall through into the next one.
- **`void` functions with only an assembly body** (`TVec3::operator=`,
  `JMath::gekko_ps_copy3/6/12/16`, `JMAQuatLerp`'s dot product, `JMAVECScaleAdd`,
  `JMAVECLerp`, `J3DPSMtx33Copy`, `J3DPSMtx33CopyFrom34`, `J3DMtxBuffer::setNrmMtx`,
  `J3DTexMtxInfo::setEffectMtx`, `J3DTextureSRTInfo::operator=`, `MR::vecScaleAdd`,
  `MR::PSvecBlend`): an `#else` with the same operations in C. Without it they did nothing.
- **ARAM transfers** (`Overwrite.cpp`, `JKRAramPiece::startDMA`): the Wii refuses a transfer
  whose main-RAM address is below `0x80000000`. On the 3DS main RAM is there, so only a null
  address is refused. The ARAM itself is the Wii SDK's own dummy ARAM in MEM2
  (`src/RVL_SDK/aralt/aralt.c`, now built for the 3DS. It includes `<string.h>` there because
  it is compiled as C). Before, ARAM functions were empty stubs, the audio ARAM heap had a null
  base and every stream and wave allocation failed.
- **Sound IDs** (`JAISound.hpp`, `JAISoundID`): the section/group/wave parts overlay the u32
  composite. On a little-endian CPU they are declared in reverse so that the composite keeps
  the section in its top byte. Without it every sound ID pointed at the wrong table entry (the
  title waited forever for its music, so the logo never appeared).
- **Word/byte/bitfield views fixed after an audit of unions and bitfields** (3DS only):
  `GXTev.c` (`GXSetTevOp` tables are bitfield structs read as words: packed from the fields.
  Text was drawn with garbage TEV stages), `MarioEffect.cpp` (FlagWord bytes reversed so
  mByte0 is the top byte of the table's word), `MarioSound.cpp` (the first flag byte taken
  from the word's top byte), `RushEndInfo.hpp` (damage type bitfield declared in reverse to
  match the `(_20 >> 24) & 15` reads), `JAUSoundAnimator.hpp` (flag bits of the converted .bas
  word declared in reverse). Left for block J: `JAUAudible.hpp` / `JAUAudibleParam.hpp`
  (bitfields over the audible switch word, also read as bytes).
- **J3DModelX flags tested as a word** (`J3DModelX.cpp`, `drawIn`): the extra display lists
  are chosen by testing bits 0-15 of the `mFlags` bitfield read as a u32. Metrowerks allocates
  bitfields from the top bit, so on the 3DS bit i is field (31 - i). Without it the shadow
  mode (`_1E`) display list never ran and Mario's shadow pass left a black square in the
  top-right corner of the screen.
- **Texture numbers read from display lists big-endian** (`J3DTevs.cpp`, `getTexNoReg`): BDL
  models keep the texture number in a BP command of their (big-endian) display list. Read as a
  native u32 it came out as the register number (e.g. 148), so materials loaded garbage
  textures. Every BDL model was affected.
- **Material and ambient colours as words** (`J3DMatBlock.cpp`, `loadMatColors` /
  `loadAmbColors`): the colours are assembled R-G-B-A instead of read as a native u32.
- **Depth-clear texture as bytes** (`MainLoopFramework.cpp`, `clearZTexData`): the Z24X8
  texture that resets the depth buffer was a `u32` array, whose bytes come out reversed on a
  little-endian CPU. On the 3DS it is written as the same bytes in GX order.
- **Collision files relocated once** (`KCollision.cpp`, `isBinaryInitialized`): the Wii
  marks a relocated `.kcl` by its first pointer being negative (0x8xxxxxxx). On the 3DS the
  check compares the first field with the file's address instead. Without it a collision file
  shared by several objects was relocated again and again, and the game wrote to wild
  addresses (seen in EggStarGalaxy and in the title scene).
- **Ghost race data read big-endian** (`GhostPacket.cpp`): the u32, s16 and TVec3s reads
  assemble their bytes in big-endian order. The `.gst` files stay unchanged.
- **Returning the address of a temporary** (`SimpleEffectObj.hpp`, `MorphItemObjNeo.hpp`,
  `EffectObjGravityDust.cpp`, `FloaterFloatingForce.hpp`, `MarioCollision.cpp`,
  `TVec2::subInline`): a static copy (or a copy by value) is returned. GCC returns null.
- **`FunctionAsyncExecutor::isEnd` / `waitForEnd` with a removed name**: the Wii read the
  stale entry past the end of the list. The 3DS reports "ended" and returns.

- **Linked lists with hard-coded node offsets** (nw4r `lyt/arcResourceAccessor.h`,
  `group.h` x2, `layout.h`, `pane.h`, `types.h`). Metrowerks places the vtable pointer after
  the data members and GCC places it first. The decomp already used `offsetof` for
  Metrowerks and `0` otherwise. The 3DS now uses the `offsetof` branch too.
  `JUTConsole`'s list (debug console) is unchanged.
- **`nw4r::ut::Color` from a number** (`libs/nw4r/include/nw4r/ut/Color.h`): on the 3DS
  the u32 conversions use shifts so `0xRRGGBBAA` means the same as on the Wii. The builder
  converts the layout vertex and text colours (declared u32) to match.
- **GPU sync messages** (`src/Game/System/DrawSyncManager.cpp`): pointers are recognised
  as `>= 0x10000` on the 3DS instead of `>= 0x80000000`.
- **Sound type IDs** (`libs/JSystem/include/JSystem/JAudio2/JAUSoundTable.hpp`): the
  type is read as the top byte of the item word (`>> 24`) on the 3DS, where it is not the
  word's first byte.
- **Sequence operands** (`libs/JSystem/include/JSystem/JAudio2/JASSeqReader.hpp`): read
  big-endian byte by byte on the 3DS, so sequence bytecode stays as on the disc.

- **GX command stream capture** (`libs/RVL_SDK/include/revolution/gx/GXRegs.h`, `GXVert.h`):
  on the 3DS, writes to the write-gather pipe go to a buffer (`platform/3ds/include/rvl_gx_fifo.h`)
  that `platform/3ds/gx` interpreted in early builds (the interpreter is gone: nothing writes this stream now). `GXWGFifo` becomes a C++ object whose members append to it.
- **Register bit insertion** (`GXRegs.h` `FAST_FLAG_SET`, `GXFDLShortcut.h` `FAST_GPFLAGSET`):
  these were empty for non-Metrowerks compilers, which left every GX register at zero. The
  3DS uses a portable version of `rlwimi`.
- **Paired-single FIFO writers** (`src/RVL_SDK/gx/GXTransform.c`, `GXLight.c`): portable C
  versions next to the assembly. The light colour is written byte by byte to keep the order.
- **Hardware register addresses** (`revolution/os.h`): `OSPhysicalToUncached` maps the Wii's
  register blocks to a dummy buffer on the 3DS.

- **HOME Menu module** (`src/Game/System/HomeButtonMenuWrapper.cpp`): the Wii loads the HOME
  Menu as a PowerPC module, which cannot run on the 3DS. Its entry points are empty functions.
- **Stack slot reuse**: the game keeps pointers into buffers whose block has ended
  (`LayoutManager::LayoutManager`), which Metrowerks tolerates. The 3DS build passes
  `-fstack-reuse=none` instead of changing the code.

## Handled without changing the decomp

- `nw4r::lyt::TexMap::ReplaceImage` binds a TPL again whenever `descriptorArray < 0x80000000`.
  `platform/3ds/rvl/tpl.cpp` makes `TPLBind` idempotent instead.
- MSL prints a null `%s` as an empty string (newlib prints "(null)"). `LayoutHolder::count`
  relies on it. `platform/3ds/rvl/printf.cpp` reproduces MSL behaviour for the sprintf family.
- The DSP is emulated in `platform/3ds/rvl/dsp.cpp`, replying to commands as the real one does.

## Inventory by file

Every decomp file changed on the port branches, by kind of change. Development scripts (not
published) regenerate the raw list, show changes outside `__3DS__`/`__MWERKS__` conditionals
and check that every changed file is named here. Unguarded changes are allowed only when they
keep the Wii build byte-identical.

- **Weak symbols for definitions GCC sees twice** (nerves defined in headers, SDK functions the
  game overrides): `Nerve.hpp` (`NEW_NERVE_WEAK`), `BenefitItemObj.hpp`, `MorphItemObjNeo.hpp`,
  `MarioActor.hpp`, `Trapeze.hpp`, `JASBank.cpp`, `JASWaveArcLoader.cpp`, `JPABaseShape.cpp`.
- **Standard C++ that GCC requires** (Wii-neutral): dependent names and template arguments
  (`JASGadget.hpp`, `TMatrix.hpp`, `TVec.hpp`), explicit specializations declared before use
  (`JMATrigonometric.hpp`, `DemoStartRequestHolder.cpp`, `MapPartsBreaker.cpp`), allocation
  operators taking `size_t` (`JKRHeap.hpp`, `JASHeapCtrl.hpp`), `friend` syntax
  (`LinkList.h`), member function pointers written `&Class::f` (`GalaxyMapController.cpp`,
  `ResourceHolderManager.cpp`), float literals `0.0f` instead of `0f`
  (`MainLoopFramework.cpp`), `nullptr` returned for a pointer (`DemoUtil.cpp`), `va_end`
  with its argument and `va_copy` (`IntermissionScene.cpp`, `JUTException.cpp`,
  `ReplaceTagProcessor.cpp`), name clashes with the C library (`TalkBalloon.cpp`), missing
  includes (`TUtil.hpp`, `JKRAram.hpp`), attribute placement (`Inline.hpp`, `types.h`),
  Metrowerks intrinsics replaced by portable code (`runtime.h`, `arithmetic.h`,
  `OSFastCast.h`, `OSTime.h`, `os.h`, `MathUtil.hpp`).
- **Jumps over initializations**: braces around `case` bodies and labels, added by
  a script of the development repository (`XanimeResource.cpp`, `ChangeBgmCube.cpp`, `KCollision.cpp`,
  `MarioActor.cpp`, `MarioWarp.cpp`, `SurfRay.cpp`, `GameEventFlagChecker.cpp`,
  `JMapInfo.cpp`, `JKRMemArchive.cpp`).
- **Undefined behaviour in the original that GCC exploits**: two vectors accessed as an array
  through a union, now one array (`Mario.hpp`, `MarioEnforce.cpp`, `MarioInit.cpp`). Conditions
  on member function pointers that are always true (`MapPartsRailPosture.cpp`, `Sandstorm.cpp`).
  Plus the returned temporaries and assembly-only helpers listed under "Done"
  (`SimpleEffectObj.hpp`, `FloaterFloatingForce.hpp`, `EffectObjGravityDust.cpp`,
  `MarioCollision.cpp`, `MathUtil.cpp`, `J3DMtxBuffer.hpp`, `J3DDrawBuffer.hpp`,
  `J3DStruct.hpp`, `J3DStruct.cpp`, `J3DShapeMtx.cpp`, `J3DAnimation.cpp`, `JMath.hpp`,
  `JMath.cpp`, `TVec.hpp`).
- **C versions of assembly-only functions**: `J3DTransform.cpp` (inverse transpose, normal
  matrix scaling, projection concat, matrix array concat), `J3DMtxBuffer.cpp`
  (`calcWeightEnvelopeMtx`), `StarPointerDirector.cpp` (`forceOutsideScreenEdge`, not yet
  decompiled in Petari: the C version translates the original assembly for GCC only).
  `os.h` (`OSf32tos16` / `OSf32tou8`: without the paired-single store they returned an
  uninitialised value, so every layout colour and alpha animation gave 0: invisible text and
  HUD).
- **Metrowerks-only code hidden from GCC** (pragmas, code-layout helpers): `math_types.hpp`,
  `HashUtil.cpp`, `LayoutUtil.cpp`, `GalaxyMap.cpp`.
- **Platform entry and system differences**: `GameSystem.cpp` (`smgMain` called by the 3DS
  `main`), `dsptask.cpp` (DSP task addresses), `db_assert.cpp` (no PowerPC stack walk),
  `HomeButtonMenuWrapper.cpp`, `DrawSyncManager.cpp`, `FunctionAsyncExecutor.cpp` (also: a task is
  marked ended before its waiter is woken, else the late store hit the next task's info and a
  scene was reported initialized while still placing objects),
  `ParticleEmitterHolder.cpp` (out-of-line definition GCC needs), `MainLoopFramework.cpp`
  (the triple-buffer wait polls for the retrace interrupt, which the port only delivers at OS
  calls. Without it the main thread could spin forever).
- **Endianness and the GX command stream** (details under "Done"): `GXRegs.h`, `GXVert.h`,
  `GXFDLShortcut.h`, `GXTransform.c`, `GXLight.c`, `GXPixel.c`, `GXTev.c`, `J3DTevs.hpp`,
  `J3DShapeDraw.cpp`, `JASSeqReader.hpp`, `JAUSoundTable.hpp`, `JAUSectionHeap.cpp`,
  `JKRArchive.hpp` (bitfield order), `JKRUnitHeap.cpp` (the unit bitmap, written by bytes, is
  searched by big-endian words: without the swap units were handed out twice), `Color.h`, `GhostPacket.cpp`, and the nw4r list offsets
  (`arcResourceAccessor.h`, `group.h`, `layout.h`, `pane.h`, `types.h`).
- **No Wii Remote screens on the 3DS** (owner's request, 3DS only): `LogoScene.cpp` skips the
  wrist strap reminder (boot goes straight to the title, its layout is not loaded).
  `PlayerActionGuidance.cpp` (spin and rolling-ball tutorials), `SurfingGuidance.cpp` (tilt
  tutorial) and `StarPointerDirector.cpp` (pointer guidance) do not show their Wii Remote
  pictures.
- **Debug hooks for the port's test tools** (3DS only, under `__3DS__`):
  `GameSequenceProgress.cpp` (debug.txt `stage=`: start a stage instead of the title when the
  boot screens end), `HeapMemoryWatcher.cpp` (logs the heap sizes when a scene heap is
  created, and which heap ran out before the out-of-memory panic).

- **Sky debug switch** (`src/Game/Util/ObjUtil.cpp`, `MR::connectToSceneSky` / `connectToSceneAir`,
  `#ifdef __3DS__`): debug.txt "sky=0" keeps sky actors out of the scene (the title's sky model was ~95% of its
  draws. The clear colour shows instead, as in Wii stages without a sky). "air=0" does the same for air
  (atmosphere) actors. The sky was hidden by default for a while. Since 2026-10-16 it is drawn by default again
  (owner's request, for the announcement video).

- **Frame phase timing** (`src/Game/System/GameSystem.cpp`, `GameSystem::frameLoop`, `#ifdef __3DS__`):
  six `rvlGXFramePhase` marks (a tick read each) split the frame into draw / endRender / update / calcAnim /
  endFrame+wait for the "Frame phases" log line next to every "GX frame" line. No behaviour change.

- **Stall phase diagnostics** (`src/Game/System/GameSystem.cpp`, `src/Game/System/MainLoopFramework.cpp`,
  `platform/3ds/gx/processor.cpp`, `platform/3ds/host/debug.c`, `#ifdef __3DS__`): track the current game frame
  phase in a volatile diagnostic value. The VBlank watchdog logs it after 300 retraces without a rendered frame.
  CIA 0.4.2 reported the broad `end render` phase. 0.4.3 adds subphases for `endGX`, framebuffer copy and
  `calcCombinationRatio`. CIA 0.4.4 marks the `endGX` setup, console draw, assertion flush and `GXFlush` separately.
  CIA 0.4.5 logs the GX parser's current FIFO offset, opcode, display-list depth, command count and draw/parser
  stage if the watchdog catches a freeze in `GXFlush`. CIA 0.4.7 adds primitive/VAT/vertex-size/count and draw
  pipeline substage (setup, decode, GPU submit or CPU submit). CIA 0.4.8 adds a 256-entry RAM trace ring for frame
  phases, GX commands, per-vertex progress, cache/range work, arena allocation, Citro3D frame begin and draw submit.
  The watchdog dumps recent entries for stalls in any frame phase. CIA 0.4.9 uses `C3D_FRAME_NONBLOCK` and drops a
  frame if the previous Citro3D queue remains busy, so the main thread does not wait indefinitely there. Busy and
  resumed states are logged. 3DS-only diagnostic/recovery behavior. Wii rendering is unchanged and the trace ring
  writes no SD log entries on the hot path.

- **Retrace callback during JUTVideo construction** (`src/JSystem/JUtility/JUTVideo.cpp`, `#ifdef __3DS__`):
  `VISetPreRetraceCallback`/`VISetPostRetraceCallback` can restore interrupts and synchronously deliver a pending
  3DS VBlank before `JUTVideo::createManager` assigns `sManager` (the assignment occurs after the constructor).
  The callbacks now return while `sManager` is null. The first callback after construction proceeds normally. This
  prevents a data abort at `sManager->mPreCallback` (`FAR=0x24`) and leaves Wii behavior unchanged.

- **Scene category timing** (`src/Game/Scene/SceneFunction.cpp`, `CategoryList::execute` / `entryDrawBuffer*` /
  `drawOpa` / `drawXlu`, `#ifdef __3DS__`): a scoped timer per call feeds the "Game categories" line of the
  profile log (debug.txt profile=1. Without it the timer only checks a flag). No behaviour change.

- **Audio: missing instrument bank** (`src/Game/AudioLib/OverwriteJAudio.cpp`, `JASTrack::channelStart`,
  `#ifdef __3DS__`): when a note cannot start and the track's bank is null, the note is dropped (logged) instead of
  running the debug check that calls through the null bank (jump to address 0). Happens while the 3DS sound archive
  has no instrument banks (tools/3ds/builder/baa.py WAVE_BANKS).
- **Audio: wave archive load logging** (`OverwriteJAudio.cpp` `JASWaveArc::setFileName` / `load`,
  `src/JSystem/JAudio2/JASWaveArcLoader.cpp` `loadToAramCallback`, `#ifdef __3DS__`): log lines for a wave archive
  file not found, a load refused, and each load to ARAM (start, done, failed). No behaviour change.

- **Wave data wait polls interrupts** (`src/Game/Scene/GameScene.cpp`, `GameScene::init`, `#ifdef __3DS__`): the
  empty `while (!isLoadDoneScenarioWaveData()) {}` loop calls `rvlPollInterrupts()`. The port delivers interrupts
  only at OS calls. Without it the disc read completion of the wave archive being loaded never arrives.

- **Audio mixer bus bitfield order** (`libs/JSystem/include/JSystem/JAudio2/JASChannel.hpp`, `JASChannel::MixConfig`,
  `#ifdef __3DS__`): the bitfields are declared in reverse so `upper` is the high byte of `whole` as on the Wii
  (the output bus index into TChannel::setBusConnect's 12-entry table). Read as the low byte it indexed far past
  the table: every note channel got garbage bus ids (FF64...) and was silent. JAISound's u8 flag unions were checked:
  only single fields are used, never the whole byte.

- **J3D model draw knock-out** (`src/Game/System/DrawBuffer.cpp`, `DrawBufferShapeDrawer::draw`, `#ifdef __3DS__`):
  debug.txt `j3dskip=1` returns at once (no model drawn) to time what the J3D models cost. Off by default.

- **Native J3D drawing, block N** (`#ifdef __3DS__`, debug.txt `native=1`, off by default):
  - `src/Game/System/ResourceHolder.cpp`, `ResourceHolder::createAndRegisterObject`: after a .bdl/.bmd becomes a
    J3DModelData, `rvlNativeRegister` loads its converted .n3d (sdmc:/smg/native, tools/3ds/native) when native=1.
  - `src/Game/System/ResourceHolderManager.cpp`, `ResourceHolderManager::createResourceHolder`: tells the port the
    archive path (`rvlNativeSetArchive`) while the holder creates its models (the archives are in memory: no disc
    entry number).
  - `src/Game/System/DrawBuffer.cpp`, `DrawBufferShapeDrawer::draw`: with native=1 the packets are drawn by
    `rvlNativePacket` (platform/3ds/gx/native.cpp) without the material and shape display lists. A packet it does
    not take (billboards, per-joint texture matrices, CPU skinning, palette textures) is drawn as before, after the
    material display list. Lights are still loaded by ActorLightCtrl::loadLight.
  - `src/Game/LiveActor/DisplayListMaker.cpp`, `DisplayListMaker::diff`: after each material's diff (the shared
    J3DMaterial then holds this model instance's animated values), `rvlNativeSnapshot` keeps a copy of them for the
    native drawing of that instance (only when native=1).
  - `platform/3ds/host/gfx.c`: native indexed submits have a per-frame budget (currently 2048). Once reached,
    remaining native packets are dropped without falling back into GX, preventing a pathological scene from
    filling the Citro3D command queue before `C3D_FrameEnd`.
  - The deferred Citro3D texture deletion queue was increased from 256 to 4096 entries. Native J3D texture
    cache eviction can churn while the GPU queue is busy. Silently dropping deferred deletions exhausted VRAM
    and made subsequent native texture lookups fail.
  - The direct native J3D texture cache was increased from 64 to 256 entries so the initial Atollo scene can
    retain its material textures instead of repeatedly decoding and uploading them during scene assembly.
  - Native J3D `ResTIMG` palette textures now use their embedded `mPaletteDataOffset`, palette count and
    palette format during RGBA8 conversion instead of being rejected before upload. This removes the
    systematic native material fallback seen when the scene uses C4/C8/C14X2 textures.


- **Mario Foo beam e trail direct drawing** (`src/Game/Player/MarioFoo.cpp`, `#ifdef __3DS__`):
  the beam and ribbon quads retain the Wii geometry and texture coordinates but submit triangulated,
  textured quads through `TDDraw::drawTexturedTintedTriangles`. The Wii TEV/GX path remains unchanged.

- **Citro3D submit and presentation (3DS host only)** (`platform/3ds/host/gfx.c`, CIA 0.4.10): turns on GSPGPU performance logging and logs the first returns of `C3D_FrameBegin` and `C3D_FrameEnd`. While the queue is busy it samples the P3D and PPF deltas, the Citro3D times and `gspIsPresentPending(GSP_SCREEN_TOP)`, to tell GPU completion, display transfer and the top screen's swap apart. Diagnostics only, the Wii path is unchanged. libctru's perflog has documented synchronisation limits, so its deltas are read together with the other signs.


- **First PICA command buffer dump** (`platform/3ds/host/gfx.c`, CIA 0.4.11): before `C3D_FrameEnd`, the first frame's GPUCMD buffer is saved once to `sdmc:/smg/c3d_first_frame.bin` (a CMD1 header, the capacity and length in words, then the raw stream), to study a command list that never completed P3D. Diagnostics of the 3DS host only, no effect on the Wii. Removed on 23 Dec 2026: it wrote to the card at every start.

- **Citro3D uniform indices fixed** (`platform/3ds/host/gfx.c`, CIA 0.4.12): `shaderInstanceGetUniformLocation` returns IDs based at `0x60` for the integers and `0x68` for the booleans, and `C3D_IVUnifSet` and `C3D_BoolUnifSet` already subtract that base. The port subtracted it a second time, which gave negative indices: `pretransformed` stayed false in draws of already transformed vertices, and the light loop's ID could write outside Citro3D's arrays. The duplicate subtractions are gone. 3DS host renderer only, no effect on the Wii.
### Native J3D animated texture matrices

The 3DS native `.n3d` material path now snapshots all eight J3D texture-matrix
slots when `__3DS__` is active.  The previous snapshot loop covered only slots
0-3 even though the native material format and submit path support slots 0-7.
Animated complex materials using TEXMTX4-7 therefore used the identity matrix.
Wii code keeps the original four-slot snapshot behavior and is not changed.
- Frame lifecycle on 3DS no longer emits unconditional Wii GX cache/pixel-format commands:
  `MainLoopFramework::preGX()` is native-only no-op, and `endGX()` flushes the emulated FIFO only
  when legacy GX state or commands are pending. Native Citro3D frames therefore avoid the GX FIFO,
  while fallback command ordering remains available.
- 3DS direct drawing now tracks its view mode: closing a 2D direct draw no longer reads the 3D
  `CameraContext` just to restore camera state during early startup.
- The 3DS GX FIFO now copies each pending command batch before parsing it, preventing parser
  callbacks from overwriting their input. Overflow processing is guarded against recursion and
  the pending FIFO grows dynamically when legacy commands exceed its initial capacity.
- Main FIFO overflow now grows the capture buffer without parsing a partial command. This keeps
  multi-byte GX commands intact until an explicit flush point.
- GX FIFO writes are serialized because asynchronous scene initialization can emit GX commands
  concurrently with the main thread on 3DS. Each complete value is appended under the FIFO lock.
- The main FIFO starts at 1 MiB and is capped at 16 MiB. Complete command batches are
  flushed automatically at 512 KiB, keeping the capture buffer and its temporary processing
  copy bounded while preserving headroom for scene heaps.
- GX parsing remains on the main/render thread. Asynchronous executor jobs may append
  serialized commands, but do not call the parser or Citro3D from their worker thread.
- **Removed 2026-10-22 (Claude):** the low-memory null guards added during CIA 0.8.x
  (DinoPackun/DinoPackunVs2 including the extra `mVsCount` member, `NerveExecutor`,
  `ModelManager`, the `MR::start*` animation helpers, `LightFunction`, `LightDirector`,
  `LightDataHolder`, `LightZoneDataHolder`). They chased symptoms of exhausted scene heaps. The
  root cause, the global preload of every galaxy's scenario archive, is addressed instead
  (per-screen archive loading). The files are back to their committed state.
- GX FIFO parsing is now restricted to the thread that initialized the FIFO (the main/render
  thread). Async workers may serialize GX bytes into the FIFO, but cannot invoke the
  Citro3D/Wii GX parser while another thread is producing commands.
- Added central runtime counters for legacy GX command-stream draws, vertices, and display-list
  calls. The counters are logged with the GX frame profile before disabling the fallback renderer,
  so remaining UI, particle, special-drawer, and other legacy paths can be identified separately
  from native J3D draws.
- Disabled the 3DS runtime GX fallback: frame writes outside display-list construction are
  discarded, `rvlGXProcess()` no longer interprets command streams, and pending-work checks never
  schedule the legacy renderer. Native Citro3D paths are now the only runtime renderer on 3DS.
  Legacy UI, particles, RFL, and special GX drawers require explicit native implementations.
- Layout UI already has a native Citro3D quad path. 3DS `GXLoadTexObj` and `GXLoadTlut` now
  skip Wii texture-register setup so `nw4r::lyt::Material::SetupGX` reaches that native path
  without dereferencing disabled GX texture state.
- Layout UI materials without a texture now use a native vertex-colour triangle path instead of
  falling through to `GXBegin`. The texture-backed path also uses the real native texture
  conversion in normal builds, while the Wii implementation remains unchanged.
- Native 2D direct draws now force the affine clip-space `w` component to one. Wii-compatible
  matrix producers may leave the fourth projection row unspecified, but Citro3D cannot accept
  the resulting zero homogeneous coordinate.
- The 3DS layout quad entry point is now unconditional under `__3DS__`, including color-only
  materials with zero texture generators. Those quads use the native vertex-color path and never
  reach the Wii `GXBegin` implementation.
- `nw4r::ut::CharWriter` now skips GX texture/state setup on 3DS. Its existing glyph triangle
  submission is the sole native font path. The Wii GX setup and immediate quad path remain
  unchanged.
- `ElectricRailShadowDrawer` now submits the rail shadow extrusion as native triangles on 3DS.
  The Wii display-list construction and submission path remains unchanged.
- `JUTTexture::capture()` now uses the native host EFB-copy bridge on 3DS. Captured textures are
  owned by the 3DS texture bridge and are invalidated with their `JUTTexture`. Wii GX texture
  copies remain unchanged. The current bridge copies the full top-screen render target, so
  effect-specific crop/coordinate remapping remains a follow-up limitation.
- `ScreenBlurEffect` now consumes the native captured render target on 3DS and composites it as a
  native screen quad. This is a native fallback for the Wii depth-aware blur: it preserves the
  effect's visible overlay without entering GX, while depth-aware multi-pass filtering remains
  unsupported until native crop/remap support is added.
- JPA particle matrix-generation and projection helpers are now no-ops on 3DS, matching the
  existing native particle submitters in `JPABaseShape`. Particle billboard, rotation, point,
  line, and stripe draws therefore cannot enqueue GX matrix or display-list commands.
- `GXCallDisplayList` is explicitly discarded on the 3DS target. Display lists remain available
  for Wii construction and compatibility, but no runtime 3DS draw can re-enter the legacy GX
  processor through a display-list call.
- `BloomEffect::postDraw()` now captures the current native top-screen target and composites it
  with Citro3D additive blending on 3DS. This is intentionally a single-pass approximation of
  the Wii threshold plus multi-pass blur chain. It removes the previous no-op while the native
  crop/remap and intermediate-target pipeline is completed.
- `NormalMapBase::draw()` submits converted native packets on 3DS and passes the actor's resolved
  light information to the native renderer. The Wii custom normal/gradient/indirect texture
  graph, BTK transforms, thresholds, and back-light modes are still not equivalent and remain
  an explicit native-rendering gap. No Wii GX setup is emitted by this path.
- `BloomEffectSimple::draw()` uses the same native single-pass additive capture as `BloomEffect`
  instead of returning immediately on 3DS. Thresholding and the Wii multi-pass blur remain
  approximations until native intermediate textures and crop/remap are available.
- `DepthOfFieldBlur::draw()` (0.18.3): the blur only beyond the area's distance, by depth-tested rectangles (`TDDraw::drawTextureTapsAtDepth`). It was on the whole screen. Before that:
- `DepthOfFieldBlur::draw()` now captures and composites the native top-screen target on 3DS
  instead of returning immediately. This preserves a controlled DOF-like overlay without
  touching GX. The Wii depth mask, blur pass, and focus-distance interpolation still require
  native depth/crop intermediate targets for a faithful implementation.
- `ElectricRailMoving::draw()` now submits its rail strips through `TDDraw::drawDirectStrip()`
  on 3DS. The Wii display-list and GX strip paths remain unchanged.
- The final special-drawer audit confirms `MarioActorSpecialDraw` and `WaterCameraFilter` keep
  their GX-only operations behind Wii guards and already use native direct drawing where needed.
  `KirairaChain` remains an explicit 3DS no-op because its Wii model display-list path has no
  native chain-material equivalent yet. `MarioShadow` volume drawing is native on 3DS. Its
  trailing Wii destination-alpha reset is now also excluded from the 3DS target.
- (Superseded: these files were deleted later, see "Block 8" below.) The 3DS build intentionally still compiled `platform/3ds/gx/draw.cpp`, `pixel.cpp`,
  `texture.cpp`, `pe.cpp`, and `processor.cpp` as compatibility shims. Symbol-level inspection
  confirms they are not native draw entry points. `rvlGXProcess()` is empty, FIFO processing
  discards pending commands, and `GXCallDisplayList()` returns immediately on 3DS. Removing the
  objects would risk breaking SDK state-generation and diagnostic links without reducing the
  active native rendering path.
- `KirairaChain::draw()` now renders a native oriented strip through the simulated rope points
  on 3DS. This preserves the chain's dynamic silhouette and depth-tested visibility while
  intentionally approximating the Wii chain link material, whose display-list geometry is not
  available to the native material translator.
- `NormalMapBase` has been audited against the native `.n3d` material reader. The native path
  supports ordinary normals, texture units, model transforms, and actor-light inputs, but not
  this actor's Wii-specific normal texture, gradient texture, indirect light matrices, BTK
  transforms, thresholds, and custom TEV combiner as one material. The 3DS draw deliberately
  submits only the representable native packet and does not re-enter the GX fallback.

## Phase 4 end (Oct 22 2026): remaining invisible GX geometry

- `J3DModelX.hpp/.cpp`: `J3DModelXVisibleDraw` scope. Inside it `directDraw(nullptr)` draws the model's own packets natively. Used by `MarioActor::drawMarioModel` (body, cap, hands), `GhostPlayer` and `FlexibleSphere`. Shadow, reflection, blur and indirect uses stayed undrawn until stencil/multipass (now drawn: blocks 4 and 11).
- `FlexibleSphere.cpp`: `shapeCallBack`'s texture matrix through `rvlNativeSetTexMtxOverride`.
- `ClipArea.cpp`: volume counted in destination alpha only (front: add, back: reverse subtract), alpha write mask, reversed depth test. `ClipAreaShape.cpp` includes `GXImmediate3DS.hpp`, so `GXLoadPosMtxImm` is `TDDraw::loadDirectPosMtx` before `drawSimpleModel`.
- `Overwrite.cpp`: superseded by "Particles drawn as the Wii draws them" (Oct 28 2026) below.
- `BigBubbleDrawer.cpp`: GX material helpers Wii-only.
- Platform: `intrinsics.cpp` also exports `__frsqrte` with C linkage.
- Not ported in phase 4: `MarioShadow` volumes (since done with the stencil, block 4) and the `NormalMapBase` indirect normal map (PICA has no indirect textures. The model draws with its material, block 13).

## Block 3 (Oct 22 2026): nw4r layout materials with their TEV

- `lyt_material.cpp`: `Material::SetupNativeTev` (3DS) gives the Wii `SetupGX` as data: channel and material colour, swap tables, TEV registers and konst colours, the material's TEV stages or nw4r's default stages for its texture count (plus the C0/C1 and raster stages), compiled into Citro3D combiners by `rvlTevCompile` (`platform/3ds/gx/tev_compile.cpp`, the same rules as `pixel.cpp` through `tev_terms.h`). Textures come from `rvl3DSGetNativeTexture`, coordinates from the texgen source and SRT matrix. The 3DS `SetupGX` calls it. The dead `__3DS__` blocks inside the Wii branch are gone.
- `common.h` / `lyt_common.cpp`: `detail::NativeQuadMaterial` and `SetNativeMaterial` replace `SetNativeTexture`/`ClearNativeTexture`. `DrawQuad` draws its two triangles with the material's combiners, UVs per unit and material colour.
- `DirectDraw.hpp/.cpp`: `TDDraw::drawStateTriangles` (clip transform, given Citro3D state plus the direct blend/depth/alpha-test state).
- Platform: `tev_terms.h` constants of 0/255 are flagged zero/one (simpler lerps). A lerp between two constants driven by the previous result is split into modulate + add/subtract (one constant per combiner).
- Not covered: TextBox (CharWriter) keeps its own path.

## Block 6 (Oct 22 2026): no J3D display lists generated on 3DS

- `J3DPacket.cpp`: `J3DDisplayListObj::newDisplayList`/`newSingleDisplayList` allocate nothing, `single_To_Double` copies nothing. `beginDL`/`endDL` point GD at a scratch buffer (a writer left running cannot touch freed or file memory).
- `J3DMaterial.cpp`: `makeDisplayList_private`, `patch` (after setting the packet's diff flag) and `diff` write nothing. The native renderer reads the material blocks (`DisplayListMaker::diff` still snapshots them per model).
- `J3DShape.cpp`: `makeVcdVatCmd` only runs `makeVtxArrayCmd`'s vertex format/flag part (the vertex types and fractions are read by native skinning). No GD commands.
- `J3DModelData.cpp`: `indexToPtr` does not patch texture pointers into display lists.
- `MarioActorDraw.cpp`: `createTextureDL` leaves an empty holder. `MarioShadow.cpp`: `CollisionShadow::createDL` builds nothing.
- Known gap (already present): Mario's texture switches done through `J3DModelX` texture display lists (`_1C8`) are not represented natively.
- Not changed: geometry display lists from the files (`J3DShapeDraw`, read by `FurShader`), `addTexMtxIndexInDL`. The GD/J3DGD code itself stays compiled until phase 7.

## Block 7 (Oct 22 2026): GX state calls out of the 3DS game code

On 3DS every GX call already had no effect (the FIFO interpreter discards it). They are now out of the 3DS target, so that the GX SDK can be unlinked (block 8). All under `#ifndef __3DS__` (or `#ifdef __3DS__ … #else … #endif` where a 3DS branch returned early and the Wii code followed it):
- Bodies made Wii-only: `LightFunction` light loads (lights reach native draws as `ActorLightInfo`), `ElectricRailShadowDrawer::loadModelDrawMtx`, `ElectricRailHolder::initDraw`, FlexibleSphere `shapeCallBack`, `FallOutFieldDraw::setUpFillScreen/setUpEdgeAndClearAlpha`, `MiiFacePartsHolder::setTevOpa/setTevXlu`, `ShapePacketUserData::init/loadTexMtx`, `CollisionShadow::draw1/sendVtx/sendZsortedVtx`, `DrawSyncManager::pushBreakPoint`, `MainLoopFramework::prepareCopyDisp`, `JPAGenTexCrdMtxAnm`, nw4r `SetIndTexMtx` and `SetVertexFormat`, and the NormalMapBase GX material functions (`loadTexMtxBtk`, `updateLightMtx`, `shapeAnalyzeDraw`, `loadDiffuseGradTex`, `loadNormalTex`, `drawMaterialSetting`, `drawSetting`, `setTevForObject(_Material)`, `setTevForDebug`, `drawSettingForDebug`, `indirectCapture`, `loadDirectLightTex`, `drawSettingForCapture`).
- Single statements made Wii-only: GameScene `drawMirror`/`draw3D` colour/alpha update, dst alpha and dither. GhostPlayer and MarioActorDraw (`drawMarioModel`, `drawReflectModel`) update/dst-alpha/z-offset. `CollisionShadow::drawAndCaptureTex` projection/viewport/scissor/update state. DrawSyncManager breakpoints and draw-sync callback. MainLoopFramework flushes and clear-Z texture object. Overwrite JPA projection texture matrices. LayoutUtil cull/Z. TextBox alpha compare. ResourceHolderManager's GD current-list restorer.
- Wii code after a returning 3DS branch put under `#else`: ClipArea, `MarioActor::createTextureDL`, `CollisionShadow::createDL`, `J3DModelData::indexToPtr`, `J3DMaterial::makeDisplayList_private/diff`, `J3DDisplayListObj::beginDL/endDL`, `J3DShape::makeVcdVatCmd`, `CharWriter` print, DirectDraw `close`/`setup`, nw4r `DrawQuad`, `TexMap::Get`.
- Data paths given a 3DS form (JUTTexture3DS.hpp, jut_texture.cpp): `rvl3DSTexBufferSize` replaces `GXGetTexBufferSize` in `JUTTexture(int, int, GXTexFmt)`. `JUTTexture::initTexObj` now records the texture in its `GXTexObj` (`rvl3DSInitTexObj/LOD`) and nw4r `TexMap::Get/Set` read and write that record, so `TexMap(texture.getTexObj())` (LayoutUtil, LayoutManager, MiiSelectIcon) gets the real texture (before, the object was left empty on 3DS).

## Block 8 (Oct 22 2026): the GX interpreter and the GX/GD SDK leave the 3DS target

- Platform: `platform/3ds/gx/{processor,fifo,pixel,texture,pe,capture,draw}.cpp` and `gx_capture.h` deleted. `tools/3ds/configure.py` no longer builds `src/RVL_SDK/gx` or `src/RVL_SDK/gd`. `native_submit.cpp` holds the native draw submission (the native part of the former `buildGpuTransform`), the profile counters, the frame-phase and category timers and `rvl3DSEndFrame` (the "GX frame" log line keeps its form for the test suite). `gx_state.h`/`gx_internal.h` keep only the native renderer's declarations. `jut_texture.cpp`: screen captures are recognised by its own capture registry. `os_core.cpp`: cache flushes no longer notify a GX vertex cache. `vi.cpp` defines `GXNtsc480Int` (JUTException). `debug.c` no longer reports a GX parser state.
- Decomp (all `__3DS__`): `MainLoopFramework::endGX` flushes nothing. J3D bodies made Wii-only because they only write display lists or FIFO commands: in `J3DMatBlock.cpp` the colour/texgen/TEV/indirect/PE blocks' `load`, `patch*`, `diff*` (TEV blocks' `diffTevReg`, `diffTevStage`, `diffTexCoordScale`, `diffTevStageIndirect` included), `ptrToIndex`, `indexToPtr_private`. In `J3DTevs.cpp` `J3DLightObj::load`, `loadTexCoordGens`, `loadTexNo`, `patchTexNo_PtrToIdx`, `J3DTexMtx::loadTexMtx/loadPostTexMtx`. In `J3DShapeMtx.cpp` the matrix `load*`/`loadNrmMtx` functions and the concat-view `load`s (`J3DDifferedTexMtx::loadExecute` keeps computing matrices for native.cpp, without loading them). `J3DSys::loadPosMtxIndx/loadNrmMtxIndx`. `J3DLoadCPCmd`. The whole of `J3DGD.cpp`. `J3DDisplayListObj::beginDL/endDL/endPatch` do nothing.

## Block 9 (Oct 22 2026): faithful bloom

- `BloomEffect.cpp` (3DS): `preDraw` keeps the scene in `_24` and clears the screen as on the Wii. `postDraw` runs the Wii's chain in frame-buffer tiles (reduction, brightness mask with `_20`, blurs on the rings of `sL1RadAndOfs`/`sL2RadAndOfs` from the `initBlurMtx` matrices, intensity, scene back plus bloom). `initDraw`, `drawTexture` and `blurTexture` have 3DS bodies. `BloomEffectSimple::draw` likewise (mask channel from `mMaskFilter`, threshold `mThreshold`).
- `ImageEffectLocalUtil.cpp` (3DS): `capture` copies the rectangle the Wii copies (from the tile, the texture's size, doubled for the mipmap argument. The last argument clears it). `drawTexture` multiplies the colour by the intensity (alpha for type 2). `blurTexture` samples the Wii's circle of offsets.
- `DirectDraw.hpp/.cpp` (3DS): `TDDraw::drawTextureTaps` (up to three offset samples summed with a weight) and `TDDraw::drawTextureBrightPass` (luminance or channel mask as a steep ramp, x16, the combiners having no comparison). `drawTexturedQuadDirect` samples screen captures through their mapping (they are stored on their side).
- Platform: `rvl3DSCaptureJUTTextureRegion` and `rvl3DSMapJUTTextureCoord` (jut_texture.cpp) keep each capture's coordinate mapping.

## Block 4 (Oct 23 2026): shadows with the stencil

Where the Wii counts or masks in the destination alpha, the 3DS frame buffer alpha holds the native materials' alpha, so the count goes in the stencil (`GPU_RB_DEPTH24_STENCIL8`, cleared with the depth at each frame start).
- Platform: `HostGfxState` gains a stencil test. `hostGfxSetStencilAmbient` gives draws that set none a stencil (gfx.c). `TDDraw::setDirectStencil` (DirectDraw). `RvlGXDelta` (GXDelta3DS.hpp, gx_delta.cpp): GX state changes as data, applied by the native renderer over a material (`rvlNativeSetDelta`. Cull, Z, alpha compare, blend and updates, destination alpha, a single TEV stage compiled with `rvlTevCompile`, TEV registers, channel control and colours, fog, a texture map's image, stencil). `rvlNativeSetViewport` (projection folded with a `GXSetViewport` rectangle, scissor). `rvlNativeDrawSimpleModelSlots` (a matrix per position-matrix slot). Native materials whose texture image is a screen capture's (`rvl3DSGetNativeTIMGCapture`) sample it through its mapping (texfinal rows).
- `J3DModelX.cpp`: `drawIn` builds the sixteen mode lists of the constructor as `RvlGXDelta`s (same calls and values. Lists 3, 10, 15 use the stencil. 6-9 unsupported, draw skipped) and merges the dynamic list and the material texture list (both hold an `RvlGXDelta` on 3DS). Special modes draw without a `J3DModelXVisibleDraw` scope.
- `GameScene::draw3D`: the destination-alpha-0 window (start of the 3D scene to the lens flare token) resets the stencil wherever something is drawn (`hostGfxSetStencilAmbient`).
- `ShadowVolumeDrawer::draw`: back faces increment, front faces decrement the stencil (saturating, as the clamped alpha), colour off. The shared `setupShadowVolumeDraw` state stays for the next drawer (no `closeDirect`).
- `DrawUtil.cpp`: `fillSilhouetteColor` fills black 0x80 (SRCALPHA/INVSRCALPHA) where the stencil is not 0, resetting it.
- `VolumeModelDrawer::draw`: the real mesh (`MR::drawSimpleModel`) in the Wii's four passes (clear, back faces mark, front faces clear, colour added once) with the stencil. The bounding box approximation is gone.
- `ShadowVolumeFlatModel`: `loadModelDrawMtx` computes the root and drop joint matrices into their slots and `drawShape` draws the mesh with them (was skipped).
- `MarioShadow.cpp` (`CollisionShadow`): `drawAndCaptureTex` saves the frame buffer corner, draws the model from the light (mode lists 1 and 14 plus a colour change: colour and alpha alike, as the I8 texture reads), masks it with the circle, copies it into `_300` (`rvl3DSCaptureJUTTextureRegion`) and restores the corner. `draw1` projects the polygons (GEQUAL, alpha > 1, black by the texture's alpha). `draw2` marks the floor inside the box in the stencil (`drawVolumeBox`) and blackens it under the texture. `draw3` is drawn as `draw2` with the sorted, offset polygons (the Wii's per-polygon alpha refinement is not reproduced). `drawVolume` uses mode list 10.

## Block 10 (Oct 23 2026): screen captures with their rectangles

- `DirectDraw.cpp`: every function that samples a `JUTTexture` (textured, coloured, tinted, colour-lerp, masked, J2D picture, particle triangles, and the immediate path's textures) goes through `rvl3DSMapJUTTextureCoord`, so screen captures (stored on their side) are sampled right. `drawTextureTaps` sums the taps' alpha as their colour. New `TDDraw::drawTextureStages` (a texture over a rectangle with given combiner stages, optionally on the far plane).
- `ClipArea::draw`: the shape colour reaches the vertex colour as 0xRRGGBBAA (it was passed as 0xAABBGGRR, so the count added 0), and the volume keeps `setupShadowVolumeDraw`'s `GX_GEQUAL` (it was `GX_LEQUAL`, which counts nothing for a closed volume) and state for the next areas. `ClipAreaHolder` (3DS) clears the alpha in the pre-draw: the Wii's earlier draws leave it at 0 (destination alpha 0).
- `FallOutFieldDraw::draw`: the Wii's steps with the same captures, tiles and blend modes (mask from the clip areas' alpha as a x64 ramp, its 5-tap sum, the edge colour blended, the fill on the far plane). The TEV each step sets is given as combiner stages. `capture(texture, 0, 1, ...)` is taken as division 1, tile 0 (Broadway's divide by zero gives 0).
- `MarioActorSpecialDraw.cpp`: `captureScreenBox` copies the box and clears it (colour 0, depth far), `writeBackScreenBox` puts it back where the reflection left the alpha at 0 (INVDSTALPHA, DSTALPHA) at depth 0.9999. `drawRasterScroll` and `drawColdWaterDamage` redraw each row shifted from one copy of the screen. `drawDarkMask` marks the noise texture's pixels in the stencil (the texture is re-read each frame), which J3DModelX's list 15 tests. Not done: `drawWallShade` (noise shade on the wall during the bee's wall walk) and the bee wall-walk destination-alpha box in `drawScreenBlend` keep their former 3DS forms.

## Block 11 (Oct 23 2026): Mario's reflection, blur and indirect model

The display lists Mario's models call after their material hold, on 3DS, the same GX changes as an `RvlGXDelta` (block 4), which `J3DModelX::drawIn` applies:
- `MarioActorSpecialDraw.cpp`: `updateAlphaDL` (texture colour with alpha from TEVREG2, blended), `updateSimpleAlphaDL` (destination alpha), `updateReflectAlphaDL` (stage-0 alpha from TEVREG2: the draw's final alpha), `updateLightDL` (ambient and material colour of COLOR0A0, linear fog with the Wii's start/end. Channel 1 not used natively), `createRainbowDL` (the blur's TEVREG0 colours. Buffers sized for the delta).
- `MarioActorDraw.cpp`: `createTextureDL` records the eye-lid texture swap (`GDSetTexImgPtr` of map 0) as a delta, so `swapTexture` reaches the native draw (closes the gap noted in block 6). `drawIndirectModel` draws in a `J3DModelXVisibleDraw` scope like `drawMarioModel`.
- With the mode lists of block 4, `drawReflectModel` (lists 5, 2, 11 with the reflection view and the alpha list), `drawModelBlur` (list 12 with the rainbow colours over the blur matrices) and the indirect model draw natively. Not reproduced: `GXSetZScaleOffset(1, 0.00001)` of the reflection's depth pass, and `J3DModelX`'s shape replacement (`_12C`).

## Block 12 (Oct 23 2026): Mii heads, THP movies, ODH

- `MiiFacePartsHolder::drawExtra`: no face library draw settings or TEV on 3DS. Each head is drawn through `MiiFaceParts::drawOpa` with no setting, which reaches `RFLDrawOpa` (`platform/3ds/rvl/rfl.cpp`): the Mii's icon on a square facing the camera, at the head's place (the face library's part shapes and textures are not available to a 3DS application).
- `MoviePlayingSequence::exePlayStart`: there is no THP video decoder yet (plan K), so the movie never starts playing and the sequence would wait forever (new file prologue, final battle, endings). It forces the wipe closed and goes to `EndWait`, as `trySkip` does for FinalBattle.
- ODH: unchanged (the capture works. There is no Message Board on 3DS).

## Block 13 (Oct 23 2026): hardware limits

`platform/3ds/HARDWARE_LIMITS.md`: the depth buffer as a texture (`DepthOfFieldBlur`, `ScreenBlurEffect`) and indirect textures (water refraction, `NormalMapBase`, fur, heat haze, indirect J3D/JPA/layout materials), with what the 3DS draws instead and possible later approximations. No code change.

## Fixes (Oct 23 2026, Good Egg test)

- `FurDrawer::createFurMap`: the IA8 texels are byte-swapped on 3DS, so they hold alpha then intensity as the Wii's big-endian `u16` stores them (the intensity was read as the alpha: every fur layer opaque, Good Egg's Dino Piranha planet a green block).
- `GameScene::isValidScenarioOpeningCamera`: false when the debug `stage=` option starts the stage (`opening=1` keeps the camera), for faster tests.

## Fixes (Oct 23 2026, CIA 0.11.0: lights and Mario's shadow)

- `LightFunction::loadActorLightInfo` (3DS): records the loaded light (`rvlNativeLoadLight`, `platform/3ds/gx/native.cpp`), as GX keeps the loaded lights.
- `DrawBufferShapeDrawer::draw` (3DS): calls each packet's light loader where the Wii does and draws every packet with the light loaded last (`rvlNativeLoadedLight`). Packets without a light of their own (map planets, Good Egg's pipe) were drawn with no light at all: the rim effect of their materials (alpha channel lit by light 2, its inverse added as white) whitened them.
- `CollisionShadow::drawAndCaptureTex` (3DS): the circle that masks Mario's silhouette goes from 0xC0 at the centre to 0 at the edge, as the Wii's vertex colours (it was 0xC0 everywhere: a hard-edged, uniformly dark shadow).
- `ut::CharWriter::PrintGlyph` (3DS): the glyph's combiner follows `SetupGX`: the colour mapping (`SetupGXWithColorMapping`: texture from the min to the max colour, times the vertex colour) and the intensity setup of I4/I8 fonts (vertex colour, texture alpha). `TDDraw::drawNativeTexturedTriangles` takes the mode and the two colours. Text boxes with black/white colours (the life meter's number: yellow to orange with a dark outline) were drawn with the glyph's own white and grey.
- `ShadowVolumeSphere`, `ShadowVolumeOval`, `ShadowVolumeCylinder`, `ShadowVolumeOvalPole::drawShape` (3DS): the volume model, as on the Wii (`ShadowVolumeModel::drawShape`, a native draw transformed by the GPU), instead of spheres and cylinders of 24 segments built and transformed on the CPU in both passes (the shadow volume category cost about 94 ms a frame in Good Egg, CIA 0.10.15).
- `J3DModelX.cpp` (`drawIn`, 3DS branch): packets are drawn with `rvlNativeLoadedLight()`, the light loaded last, as GX keeps lights as global state. `SceneExecutor` loads the player's light before `DrawType_Player`. With no light, the rim-light alpha channel was unlit, its inverse was added as white, and Mario's red turned pink (CIA 0.11.8 photo). `Plant.cpp` leaves (`rvlNativeDrawShape`, platform side) use the light loaded last too.
- `J3DModelX.cpp` (`drawIn`, 3DS branch): the native draw begins with the material packet's material (`matPacket->mpMaterial`), as the Wii calls that packet's display list. `MarioActor::copyMaterial` lends the face model (MarioFace) Mario's "Face" material this way. With the face model's own material, texture 0 of Mario's texture table (MarioBody.0, the blue overalls) covered Mario's face. On the platform side, `rvlNativeBegin` reads the record from the .n3d of the model that owns the material (`findMaterialOwner`).

## Performance (Oct 24 2026, CIA 0.12.5)

- `DirectDraw.cpp` (3DS `TDDraw` draws: `drawPrimitiveDirect`, `drawParticleTriangles` and the other textured/coloured triangle draws, 11 functions): the stack vertex array is cleared only for the vertices used (`count`). Before, the whole array was zero-initialised on every call: 8 KB for 192 vertices, 22 KB for 514. A particle quad uses 6 vertices, and about 240 such draws a frame cleared about 2 MB.

## Fixes (Oct 24 2026, CIA 0.12.9: particle textures)

- `JPAResourceManager` (`libs/JSystem/include/JSystem/JParticle/JPAResourceManager.hpp`, 3DS): `getJUTTexture` returns null past `mTexNum`. `load` records the texture it binds to GX_TEXMAP0/1 in `sLoadedTexture` (defined in `JPAResourceManager.cpp`), as GX keeps the bound textures as state, and skips an index past the array.
- `JPAResource::setCTev` (3DS): loads the child shape's texture (GX_TEXMAP1), as the Wii does at its end.
- `JPABaseShape.cpp` particle draws (3DS: billboard, rotated billboard, direction, rotated direction, point and the stripe): they take the texture the Wii samples (`particleTexture`: the last one bound to GX_TEXMAP0, or GX_TEXMAP1 for child particles, status 0x80). Before, they indexed the textures with the particle's own `mTexAnmIdx`. That gave texture 0 for shapes without a texture animation and child particles, and read past the manager's array for some particles: a data abort in `rvl3DSGetJUTTexture` during Good Egg's play, CIA 0.12.8.

## Performance (Oct 24 2026, CIA 0.12.11-0.12.12: actor clipping distance, shadows)

- `ClippingJudge` (`ClippingJudge.hpp/.cpp`, 3DS members `mActorFrustums`, `mActorScale`, `isJudgedToClipActor`, `updateActorScale`) and `ClippingActorInfo::isJudgedToClip` (3DS): actor clipping uses its own volumes. No level reaches past `hostDebugFarClip()` metres (300, `farclip=` in debug.txt, 0 gives the Wii distances). On the Wii the "far max" level (planets, most map objects, `setClippingFarMax`, FarClip -1) reaches the camera's far plane (8 km) and levels 1 to 3 reach 400 to 600 m. Every level is scaled by the host's detail level (`hostPerfDetail`, since CIA 0.14.6: 40-100%, falling while the game runs behind the clock), never under 50 m. A clipped actor does not move, animate, draw or emit effects. `mFrustum` and `mClipFrustums` keep the Wii distances, so the game's on-screen tests (`isJudgedToClipFrustum`, `isJudgedToClipFrustum100m/300m`) are unchanged. Sky and Sun have clipping off and stay.
- `ShadowControllerHolder` (`ShadowController.cpp`, 3DS): the 40 m shadow far clip (`mFarClip`, camera Z) is always on. The Wii turns it on only in AstroGalaxy and the Peach castle stages. A shadow past it casts no collision ray and is not drawn.

## Performance (Oct 24 2026, CIA 0.12.13: dropped frames not drawn)

- `GameSystem::frameLoop` (3DS): `draw()` runs only when `hostGfxFrameDropped()` says the frame will be shown. A frame begun in the vertical blank the last one ended in (the game catching up after a slow frame) is dropped by the host, which shows one frame per vertical blank. The game used to build all of its draws first, 14-17 ms of CPU in Good Egg, and 165 of 2400 frames in the CIA 0.12.10 log were dropped. `endRender`, `update` and `calcAnim` run as before.

## Performance and fixes (Oct 24 2026, CIA 0.12.14: flowers, ocean sphere)

- `PlantGroup::initAfterPlacement` (3DS): flower and grass groups clip at 50 m (`setClippingFar50m`) instead of 100 m. Each member is a model of its own, 7 a group by default. In the CIA 0.12.13 log their draw buffer (NoSilhouettedMapObjWeakLight, CutBushModelObj) cost 2-2.5 ms a frame in Good Egg.
- `OceanSphere` (3DS `draw`, `drawSphere`): the sphere is drawn. The 3DS branch built every strip's vertices (~1 ms a frame, draw type OceanSphere) and never sent them. `draw` runs the Wii's passes:
  - the environment-mapped back with `loadMaterialBack`: C0 · (1 - texture), opaque, cull front.
  - The face with `loadMaterialFace`, translated to three PICA stages: texture 0 · K0, then texture 1 · previous · 2, then C1 · (1 - previous) + previous with alpha A1. That is GX's lerp(C1, C2, previous), as C2 is white in both colour sets.
  - The face is drawn culling front, then culling back with the back colours.
  GX stage 2 (`GX_TEV_COMP_R8_EQ`, adds C0 where the red equals A0) is left out, as the PICA has no comparing combiner. The strips are built once per frame (`sOceanSphereVertices`) and the face's second pass draws them again.

## Performance and profiling (Oct 24 2026, CIA 0.12.15: ocean sphere draws, object timing)

- `OceanSphere::drawSphere` (3DS): the strips go to the GPU as one indexed triangle list a pass (`sOceanSphereIndices`, strip winding kept: odd triangles swap their first two vertices). Drawn strip by strip they were 152 draws a pass and two or three passes a frame: in the CIA 0.12.14 log the OceanSphere draw type cost up to 885 ms per 100 frames (about 9 ms a frame) in Good Egg.
- `NameObjCategoryList::execute` (3DS): with the profile log on (`profile=1`) and a scene category running, each object's call is timed (`rvlGXObjectMark`, `rvlGXObjectEnd` in `platform/3ds/gx/native_submit.cpp`). The log's new "Game objects ms" line lists the twelve costliest objects by category and name. Off, the loop is the Wii's.
- `SceneFunction.cpp` `CategoryTimer` (3DS only): passes its kind and type to `rvlGXCategoryMark`, which keeps the running category for the object timing.

The native model files are version 7 (`platform/3ds/gx/native.cpp` `kVersion`, `tools/3ds/native/n3d.py`). The converter (`mat.py`) now reads each model's register animations (`.brk` in the same archive): a TEV colour register a material adds is converted with the signs its animated values take. Before, the file's own value decided, and Luma's body (`Body1_v`: texture lerp + C0, C0 animated by `ColorChange.brk` with values mostly below zero) added a positive constant and drew white. Older `.n3d` files are refused and must be converted again.

## Particles drawn as the Wii draws them (Oct 28 2026, CIA 0.13.7: JPA equivalence)

The JPA draws keep the Wii's code. Where they send GX their vertex arrays, display lists, matrices and TEV state, the 3DS branches hand the same values to `platform/3ds/gx/particle.cpp` (`JPA3DS`, `platform/3ds/include/JPADraw3DS.hpp`). It builds the vertices and texture coordinates GX would and draws them with the combiners of `platform/3ds/gx/particle_tev.inc`, generated and checked against the Wii TEV by scripts of the development repository (3159 of 3327 effects the same. 162 use the indirect texture, which the PICA lacks. 6 use an alpha test on a range, reduced to its lower bound).
- `JPABaseShape.cpp` (3DS):
  - `JPASetPointSize`, `JPASetLineWidth`: the sizes go to `JPA3DS::setPointSize` / `setLineWidth`.
  - `JPAGenTexCrdMtxIdt/Anm/Prj`: `JPA3DS::setTexGen`.
  - `JPAGenCalcTexCrdMtxAnm`, `JPALoadCalcTexCrdMtxAnm`, `loadPrj`, `loadPrjAnm`: computed as on the Wii, their matrix loaded with `JPA3DS::loadTexMtx`.
  - `JPALoadPosMtxCam`: `JPA3DS::loadPosMtx`.
  - `JPADrawBillboard`, `JPADrawRotBillboard`, `JPADrawRotation`: `loadPosMtx`, the Wii's `p_prj`, then `JPA3DS::callDisplayList` of `jpa_dl` or `p_dl[mDLType]`. `JPADrawQuad3DS` and `particleTexture` are gone.
  - `JPADrawPoint`, `JPADrawLine`: `JPA3DS::begin/vertex/end` with the Wii's vertices.
  - `JPADrawStripe`, `JPADrawStripeX`: empty on the 3DS. `Game/System/Overwrite.cpp`'s versions are the ones linked. `drawDirectStripe` is gone.
  - `setGX`: the alpha test goes to `JPA3DS::setAlphaCompare`, which reduces the two comparisons to one exactly over the 256 alpha values (a range keeps its lower bound). The colour and alpha modes to `JPA3DS::setModes`.
- `Game/System/Overwrite.cpp` (3DS): `loadPrj` and `loadPrjAnm` call `JPA3DS::loadTexMtx`. Direction, RotDirection, DBillboard, YBillboard and RotYBillboard draw through `loadPosMtx` + `p_prj` + `callDisplayList`. `JPADrawLine`, `JPADrawStripe` and `JPADrawStripeX` are built on the 3DS too, with each GX call replaced by `JPA3DS` (the vertex descriptor calls stay Wii-only).
- `JPAResource::setPTev` (3DS): `JPA3DS::setArrays` with `jpa_pos`/`jpa_crd` at the Wii's offsets (scale centre, base plane, tiling) and `setExTex` (second texture, indirect). `setCTev`: the child arrays, no extra texture, identity coordinates, then the child texture as before.
- `JPALoadExTex` (`JPAExTexShape.cpp`, 3DS): loads the indirect texture into GX_TEXMAP2 and the second texture into GX_TEXMAP3.
- `JPAResourceManager` (3DS): `sLoadedTexture[4]`, recording maps 0 to 3.
- `TDDraw::drawParticleTriangles` (`DirectDraw.hpp/.cpp`): takes the combiner stages, two textures and two sets of coordinates. New `TDDraw::directViewUnitsPerPixel` sizes points and lines.

Fixed by this: quads were 25 times too small, the texture was flipped vertically, the scale centre and tiling were ignored, the XZ plane was drawn on X/Y, texture coordinate animation (708 effects) and projected textures (192) were ignored, stripes (214) were flat bands, point and line sizes were ignored, the second texture (279) was not drawn, and the alpha test kept only its first comparison.

## Image effects in frame buffer pixels (Oct 28 2026, CIA 0.13.9)

- `ImageEffectLocalUtil::setupDrawTexture` (`src/Game/Screen/ImageEffectLocalUtil.cpp`, 3DS): DirectDraw view mode 3 with the Wii's orthographic projection in frame buffer pixels (0 to `getFrameBufferWidth`, 0 to `getFrameBufferHeight`) and an identity view. View mode 2 is in screen units (832 wide in 16:9). With it, the image effects' rectangles (in frame buffer pixels, like their captures) covered 640 / 832 of the width. On camera cuts `CameraCover` showed the captured screen squeezed into the left 77% with black beside it. The bloom, blur and depth of field tiles were misplaced the same way.

## Movies on the New 3DS video decoder (Oct 28 2026, CIA 0.13.10, block K)

The THP movies are converted by `tools/3ds/builder/movie.py` (builder `build_files.py` `convert_movies`, converter `convert_movies_in_place`, with ffmpeg). The output keeps THP's layout, little-endian, version 0x3D50001. Its video is H.264 baseline, 400x194 in 512x256, one picture every two frames, for the New 3DS decoder (`platform/3ds/host/movie.c`, MVD). Its audio is the THP's DSP-ADPCM, unchanged. All nine movies take about 86 MB, against 2.3 GB.
- `THPDrawNative.cpp` (3DS), the game-side glue:
  - `THPNativeIsMoviePlayable`: a New 3DS and a converted file.
  - `THPNativeMovieBegin`, `THPNativeMovieDecode`, `THPNativeMovieEnd`: the decoder.
  - `THPNativeAudioActive`: the sound output runs.
  - `THPNativeDraw`: draws the last picture over the Wii's polygon, in frame buffer pixels. The CPU YUV conversion is gone.
- `THPSimplePlayerWrapper.cpp` (3DS):
  - `endReadHeader` accepts the 3DS version.
  - `tryFinishDvdOpen` starts the decoder from the video info's type word (the encoded size). `close` and `quit` stop it.
  - `decode` passes the video component's size to `videoDecode`, which sends the NAL units to the decoder (an empty component keeps the picture).
  - Without sound output, the audio component is left out: the mix callback that empties its buffers never runs, and the movie would stop after 20 frames.
- `MoviePlayingSequence::exePlayStart` (3DS): skips the movie, as before, only when `THPNativeIsMoviePlayable` fails (an Old 3DS, or a file not converted).
- `TDDraw::drawHostTexture` (`DirectDraw.hpp/.cpp`, 3DS): a host texture over a rectangle.
- `platform/3ds/rvl/compat.cpp` `THPInit` returns TRUE.
- `platform/3ds/host/audio.c` gains `hostAudioActive`.

## Effects drawn by object code, checked against the Wii (Oct 28 2026, CIA 0.13.11)

A development script (not published) lists every draw function outside JPA with the Wii branch's GX state and the 3DS branch's draws (52 functions in 47 files). The 13 seen most often were compared stage by stage. New `TDDraw::drawStageTriangles` (`DirectDraw.hpp/.cpp`, 3DS) draws with given combiner stages, each with its own constant, and a vertex colour (or one per vertex). `TDDraw::stageConstant` packs a colour for it. The effects now translate their Wii TEV into it.
- `WarpPod::drawCylinder`: the alpha is 1, as the Wii's `(TEXA * K + 1/2) * 2` clamps. It was the texture alpha, which faded the additive cylinder.
- `MarioFoo::draw3D` (Red Star beam and trail):
  - colour `lerp(C0, C1, TEXA)` and alpha `TEXA * A0 * 2`, as on the Wii. It blended toward white before.
  - The camera view (view mode 0). It was mode 1, which kept the previous view.
  - The trail's own texture coordinates.
  - The trail colour packed as (255, 0, 0, alpha). Before, the alpha went into red.
- `ClipFieldFillDraw::draw`: colour C0, and alpha = (TEXA > 1/255 ? A0 : 0), or the reverse, as the Wii's comparing stage. It is rebuilt with five combiners: subtract, ×4 four times (saturating), then times A0. It used to blend toward white with the texture alpha.
- `TrampleStar::drawSelf`: lit per vertex on the CPU as the Wii's channel. COLOR0 is ambient (0x7F, 0x7F, 0x93) + 0xCC · max(N·L, 0) · the actor light's first light. ALPHA0 is 0xC3 + max(N·L, 0) · alpha 2, from the camera. Then the Wii's two stages (RASC, K·RASA·2. CPREV·TEXC + APREV, TEXA). Before, it was the texture only. Mario's shadow on it (stage 2) is not drawn.
- `MarioActor::drawSpinEffect`: the Wii's line widths (36 and 18 sixths of a pixel).
- `MarioActor::drawWallShade`: drawn (it was empty): a black fan with alpha TEXA · RASA where the depth test passes GREATER.
- Found the same as the Wii: GCaptureRibbon, SpinDriverPathDrawer, DashRing, ClipAreaDropLaser, MarineSnow, FootPrint, drawSphereMask.
- Still different: KirairaChain (a grey band instead of the chain link model at each point, which needs a native model draw per instance). The search light (`drawSearchLight`, a translucent box instead of the cone counted in destination alpha, which needs the cone model drawn into the stencil).

## Color8 from a u32 (Oct 31 2026)

- `Color8(u32)` (`include/Game/Util/Color.hpp`, 3DS): sets the bytes from 0xRRGGBBAA. Stored whole, a little-endian u32 gave them in reverse: every effect colour of `AutoEffectList` came out with red 0, and green and blue swapped.

## Full screen blur without the Wii's off-screen area (Oct 31 2026)

- `MR::drawFullScreenBlur` (3DS): no small copy of the screen (on the Wii off screen, here it would be visible) and no last frame's copy (`nonFilteredCapture` does nothing here, its texture was black): the screen texture is drawn again at the second offset.

## Unchanged poses are not recalculated (Oct 31 2026)

- `ModelManager::calcAnim`, new `isPoseUnchanged` (3DS): `calc` is skipped for a model at the place and scale of its last calculation with no skeleton or visibility animation, joint callback, deformation or calculation callback. Materials are still calculated.

## The Wii's draw distances on the New 3DS (Oct 31 2026)

- Asked by the owner. These now apply only with 96 MB (`hostLowMemory`): actor clipping's limit and scaling (`ClippingJudge`, through `hostDebugFarClip`, default 0 otherwise), early lower detail models (`LodCtrl::update`), the 40 m shadow far clip (`ShadowControllerHolder`), and dropping far small draws (`native_clip.cpp`).
- Not distances, unchanged: fewer particles and spin driver ribbon points while behind the clock.

## Plain J3D draw buffers drawn natively (Oct 31 2026)

- `J3DMatPacket::draw` (3DS): `rvl3DSDrawMatPacket` (`DrawBuffer.cpp`), the native renderer for packets of a plain `J3DDrawBuffer`. Only `ScenarioSelectScene` has such buffers: its stars and sky were entered and never drawn.

## Scenario selector on dropped frames (Oct 31 2026)

- `ScenarioSelectScene::calcViewAndEntry` (3DS): empties its draw buffers first, and enters nothing on a frame the host will not draw. A frame that is dropped has no draw to empty them, and a packet entered twice pointed to itself.

## Dome orbits and the scenario selector's camera (Oct 31 2026)

- `AstroDomeOrbit::drawCelling`, `drawSide` (3DS): strips of 130 vertices instead of 384 as triangles.
- `CameraUtil.cpp` (3DS): `rvl3DSSetCameraContext`, an override of `getCameraContext`.
- `ScenarioSelectScene::draw` (3DS): sets its own camera as the override while it draws.

## Mario on undrawn frames (Oct 31 2026)

- `MarioAnimator::calc` (3DS): with `gRvl3DSSkipJointCalc`, no joints. `_88` of the players is cleared so the animation advances. The first calculation of an animator is always made.
- `ModelManager::updateDL` (3DS): nothing with `gRvl3DSSkipJointCalc`.
- `GameSystemObjHolder::update` (3DS): `SysTimer3DS` around each of its four calls.

## Profile timers in Mario and collision (Oct 31 2026)

- `SysTimer3DS` (3DS, active only with the profile on) at the start of `Mario::update`, `checkAllWall`, `updateGroundInfo`, `MarioActor::updateBehavior`, `controlMain`, `CollisionCategorizedKeeper::checkStrike*`, `PlanetGravityManager::calcTotalGravityVector`, `SensorHitChecker::movement`, `HitSensorKeeper::doObjCol`.

## Shadows on undrawn frames (Oct 31 2026)

- `ShadowControllerHolder::movement` (3DS): with 96 MB, a frame the host will not draw leaves the shadow requests in the list for the next drawn frame.

## Square roots without the estimate (Oct 31 2026)

- `TUtil::sqrt`, `sqrtInline`, `inv_sqrt`, `TQuat4::normalize`, `JMASqrt` (3DS): the Wii refines the `frsqrte` estimate with a Newton step. The ARM's `vsqrt` is exact, so the step and the division are skipped.

## Undrawn frames on the Old 3DS: no joints (Oct 31 2026)

- `GameScene::calcAnim` (3DS): with 96 MB (`hostLowMemory`), on a frame the host will not draw, `gRvl3DSSkipJointCalc` is on during the scene's calcAnim list.
- `LiveActor::calcAnmMtx` (3DS): with the flag on, the base matrix is still set. Joints and materials are skipped, unless the actor has collision and an animation player. Direct calculations outside the list (`MR::calcAnimDirect`) are not affected. Mario's own `calcAnim` does not pass here.
- `ModelManager::calcAnimSkipped`, `mCalculatedOnce` (3DS only): clears `XanimePlayer::_88` so the animation frame still advances. A model never calculated is calculated.

## Mario's shadow on the Old 3DS (Oct 30 2026)

- `MarioActor::drawShadow` (3DS): with 96 MB (`hostLowMemory`) the silhouette is captured every third drawn frame. The captured texture stays between them.

## Scene archives that do not fit the file cache (Oct 30 2026)

- `FileLoaderThread` (3DS): before loading a file bound for the file cache, checks its real size. If it does not fit, the file goes to the scene heap with the most room, as `MR::getAproposHeapForSceneArchive` sends the later ones.

## Particles and text in batches (Oct 30 2026)

- `TDDraw::drawParticleTriangles` and `drawParticleDistortedTriangles` (3DS): a colour per vertex instead of one `prm`. `platform/3ds/gx/particle.cpp` keeps the particles until a texture or a mode changes.
- `JPABaseShape::setGX` and `JPAEmitterManager` draw (3DS): `JPA3DS::flush` before the direct state changes and before `closeDirect`.
- `CharWriter::PrintGlyph` (3DS): while `TextBox::DrawSelf` has the batch open (`rvl3DSGlyphBatch`), the glyphs wait for one draw. `TextWriterBase< wchar_t >::PrintImpl` (`CustomTagProcessor.cpp`, 3DS) flushes before and after a tag.

## Old 3DS memory (Oct 30 2026, block R)

- `GameSystemSceneController::initializeScene` (3DS): with 96 MB (`hostLowMemory`) the file cache heap is 8 MB instead of 16.25. Archives that do not fit already go to the scene heap (`MR::getAproposHeapForSceneArchive`).

## Memory budget measurements (Oct 28 2026, block R: Old 3DS)

- `HeapMemoryWatcher::destroySceneHeap` (3DS): before destroying the scene heaps, logs the KB they used (and their size) and the file cache's. They are solid heaps, so the use at the end of the scene is the peak. The numbers size the emulated MEM2 for the Old 3DS's 96 MB.
- The log is written by a shared `reportSceneHeaps`, called from `destroySceneHeap` and `destroyGameHeap`. Scene changes go through either one (`GameSystemSceneController`), and the file cache may already be destroyed: it is then reported as 0.

## Collision built at run time (Oct 28 2026)

- `DynamicCollisionObj::createCollision` (3DS): the octree root is written as the two halves of the s32 `0x80000002` in little-endian order (`2`, `0x8000`). In the Wii's order `searchBlock` read `0x00028000`, a node offset outside the array, and the console stopped with a data abort while flying with a Launch Star in Gateway Galaxy (CIA 0.13.15).

## Sun visibility and movie subtitles (Oct 28 2026, CIA 0.14.3)

- `BrightObjBase::drawSphere` (3DS): the second sphere writes the alpha buffer alone, as the first. The Wii keeps colour updates off for both: on the 3DS the second one wrote its green, a green sphere where the sun is (BrightSun), and the alpha the visibility check (`checkVisible`) peeks was never marked 255.
- `MoviePlayingSequence::tryStartSubtitles` (3DS): a subtitle starts once the movie is at or past its start frame, after the last frame looked at (file-static `sSubtitlesFrame`, reset in `exePlayStart`). The console updates the game less often than the movie shows frames, and the Wii's equality test missed subtitles whose start frame went by between two updates.

## Pause button (Oct 28 2026, CIA 0.14.5)

- `PauseButtonCheckerInGame::update` (3DS): the hold before the pause menu opens is counted in 60 Hz retraces (`hostVBlankCount`, at most 8 per update), not in game updates. The console updates the game at 15-30 fps, so the Wii's 12 updates needed START held for up to a second. A count crossing 12 stops on it, as `isPermitTo*Pause` tests for equality.

## Game speed before frame rate (Oct 29 2026, CIA 0.14.6, block T)

The console's game logic costs 12-18 ms of the 16.7 ms retrace, and the game runs one update per loop: a loop over a retrace slows the game down (CIA 0.14.5: 17-50 ms loops, the game at 35-100% of its speed). While the game runs behind, the host draws a frame only every third retrace (20 fps, `gfx.c`), so the undrawn loops catch up, and lowers its detail level (`hostPerfDetail`).

- `GameScene::calcAnim` (3DS): `executeCalcViewAndEntryList` is skipped when the host will not draw the next frame (`hostGfxNextFrameDrawn`). View matrices and draw entries serve only that draw.
- `JPADynamicsBlock::create` (3DS): steady emitters (not fixed-interval ones) create `hostPerfDetail()` times their particles.
- `LodCtrl::update` (3DS, member `mRadius3DS`): while `hostPerfDetail()` is under 1, the LOD distance is the distance from the high model's surface (bounding radius times the largest scale) divided by the detail level, when that is larger than the Wii's distance. Near or on a planet it is not, so the planet keeps its model (the CIA 0.12.12 early LOD was dropped for showing the low model there).

## Hitches and paths (Oct 29 2026, CIA 0.14.8, block T)

- `HeapMemoryWatcher::destroySceneHeap` (3DS): empties the GPU vertex arena (`hostGfxArenaReset`) as the scene's models go. Left full of the previous scene's vertices, it emptied in the middle of the next one and every model there uploaded again (about 4 s entering the Comet Observatory, CIA 0.14.7).
- `SpinDriverPathDrawer::draw` (3DS): each point of a ribbon is three shared vertices drawn as indexed triangles (`TDDraw::drawMaskedTexturedIndexed`, new), not 12 vertices a segment. The paths cost about 6 ms a frame in the Comet Observatory. While `hostPerfDetail()` is under 1, every other point is drawn (the last one always).
- `SceneFunction::executeMovementList` and `GameSystem::update` (3DS, profile log only): kind "sys" timers (`SYS_TIMER`, `rvlGXCategoryMark` kind 6) around the whole movement list (1), `SceneNameObjMovementController::movement` (2), the requirement connect/disconnect calls (3), `GameSystemObjHolder::update` (4), `checkRequestAndChangeScene` (5) and the system nerve where the scene updates (6). In HeavensDoorInsidePlanet about 5 ms of the 10.6 ms update a frame were outside every category (CIA 0.14.7).

## Point light (Oct 29 2026, block U)

- `LightFunction::loadPointLightInfo` (3DS): passes the point light (`PointLightInfo`) to the native draws (`rvlNativeLoadPointLight`, `platform/3ds/gx/native.cpp`), which give it as GX_LIGHT4 to materials whose colour channel enables light 4 (165 materials: Mario's, Luigi's, Bowser's and other bodies, U3 audit). The Wii loads it with `GXInitLightDistAttn` and the view-space position. The native side does the same (the GX SDK's attenuation formula). Before, the 3DS never had this light.

## Particle alpha ranges (Oct 29 2026, block V)

- `TDDraw::drawParticleTriangles` (3DS, `DirectDraw.hpp`/`.cpp`): a last parameter, the stages whose alpha the combiner buffer takes (default 0, as before). `platform/3ds/gx/particle.cpp` uses it when GX's two alpha comparisons pass a range inside 0-255 (the swimming bubbles' GEQUAL 60 XNOR LEQUAL 39, a story demo's thunder): the alpha test takes the lower bound and four more combiners the upper one (a saturating step taken off the alpha). Before, the 3DS drew the range's lower bound only.

## Effects drawn by code (Oct 29 2026, block V part 3)

- `TDDraw::drawTextureBrightPass` (3DS, `DirectDraw.cpp`): the bloom mask compares as the Wii's `GX_TEV_COMP_R8_GT` does: the mask value (luminance with the I8 copy's +16, or one channel for `BloomEffectSimple`'s R8/G8/B8 filters) goes in the alpha and the alpha test keeps the pixels over the threshold, over a black rectangle. Before, a ramp 16 times steeper than the threshold step half-lit the pixels just over it, and the R8/G8/B8 filters took the +16 too. Comments in `BloomEffect.cpp` and `BloomEffectSimple.cpp` follow.
- `TDDraw::drawStageTriangles` (3DS, `DirectDraw.hpp`/`.cpp`): two last parameters, a second texture and its coordinates (unit 1). Defaults as before.
- `OceanSphere::draw` (3DS): after each face pass, the pixels where loadMaterialFace's red equals A0 (`GX_TEV_COMP_R8_EQ`) get stage 2's C0: a pass with the red in the alpha, an equal alpha test and the constant difference added (`makeGlintState`). Before, that stage was left out.
- `TrampleStar::drawSelf` (3DS): the Wii's stage 2, Mario's shadow texture at the position through the same texture matrix (and the same early returns), within the player's shadow height.
- `WaterCameraFilter` (3DS): `init` loads the filter texture as on the Wii (the `#ifndef` around it removed. The Wii's code is the same), `initScreenTex` makes an 8x8 texture that names the screen capture, and `draw` is the Wii's pass: the screen captured and drawn back as screen - C0 at the water alpha, moved by the filter texture's indirect offsets taken on the CPU at the corners of a 40 x 30 grid. Before, a flat blue tint up to opaque.
- Comments only (3DS branches): `FurDrawer::setupMaterial` (the indirect offset and the specular channel are never on in the game's data), `J3DModelX.cpp` (which mode lists are skipped and why).

## Report on CIA 0.15.0: ambient, lower detail models, sun flare (Oct 30 2026)
- `DrawBufferShapeDrawer::draw` (3DS): tells `rvlNativePacket` whether a `loadLight` ran since the material. On the Wii the material's display list writes the ambient colour (XF 0x100A), so a batch without a loader keeps the material's ambient, not the last actor light's (SphereAir's alpha 0: the atmosphere's fade).
- `MR::syncMaterialAnimation` (3DS): also calls `rvlNativeSyncMaterials`, so a lower detail model draws with its main model's material snapshots (RosettaMiddle/Low have A1 = 0 in the file).
- `LensFlareDirector::setDrawSyncToken` (3DS): no GX draw sync, so the brightness check runs here, inside a flare area, with the camera of the last finished frame. Before it never ran and no flare appeared.
- `BrightObjBase::checkVisible` (3DS): the depth buffer of the last finished frame against the point's depth, instead of the alpha mark, which later draws overwrite by the time the frame ends. `drawSphere` (3DS) draws nothing now (replaces the entry on it above).

## Models drawn for 2D, depth kept for reads (Oct 30 2026)
- `MR::drawInitFor2DModel` (3DS): the Wii's orthographic projection for native draws (`rvlNativeSetViewport`, reset by `rvlNativeEndFrame`) and the identity view. Before it returned at once and the lens flare models went through the camera's projection.
- `MR::clearZBuffer` (3DS): calls `hostGfxKeepDepthForReads` first, so EFB depth reads (the sun's check, `TalkPeekZ`, `StarPointerPeekZ`) see the scene's depth and not the clear that ends `draw3D`.

## Mario's shadow blended by its texture (Oct 30 2026)
- `CollisionShadow::draw3` (3DS): `setupDirect(1, 1, 0)` instead of `(1, 0, 0)`: the polygons were drawn without blending, so every pixel above alpha 1 (the enlarged halo too) came out solid black. The texture itself was checked on the console (core about 0xC0, halo about 0x1E).

## Text blend and alpha test as on the Wii (Oct 30 2026)
- `nw4r::ut::CharWriter::SetupGX` (3DS): sets the blend mode of the Wii's `SetupGXCommon` (source alpha, inverse source alpha). The text took the previous pane's blend: the life counter's digit was added over the additive `PicHiLight`, gold plus cyan giving white and the dark outline vanishing.
- `nw4r::lyt::TextBox::DrawSelf` (3DS): alpha test always, as the Wii's `GXSetAlphaCompare` there.

## Indirect textures from two samples (Oct 30 2026)
- `JPAResource::setPTev` (3DS): gives the extra texture's indirect matrix to `JPA3DS::setIndirect`.
- `TDDraw::drawParticleDistortedTriangles` (3DS): particle draw with a texture sampled twice, around a mean displacement, and the distortion texture in unit 2.
- `Material::SetupNativeTev` (3DS): a layout's indirect stage on its only texture as the same blend of two samples (PicSmoke).

## Scenario selection camera (Oct 30 2026)
- `ScenarioSelectScene::draw` (3DS): the native draws take this scene's projection through `rvlNativeSetViewport`, as the Wii's `setupCameraMtx` loads it with `GXSetProjection`. Reset after them.

- `MR::drawFullScreenBlur` (0.18.4): the darkening the Wii's second layer gives, as a black rectangle (about 74% at alpha 80, measured on Wii footage of the Dino Piranha's roars).
- `GameScene::calcAnim`, `ShadowControllerHolder::movement` (0.18.6): the undrawn loops' savings also on a New 3DS that is behind (`hostGfxFallingBehind`).
- `OceanSphere` (0.18.8): later passes reuse the first's vertices (`hostGfxDrawAgain`).
- `Rock::control`, `Rock::exeMove` (0.18.10): out of view and over 3000 units from Mario, a rock follows its rail with no collisions.
- `Rock::control` (3DS): out-of-view rocks over 3000 units from Mario skip the remaining collision and velocity preparation. `Rock::exeMove` continues their rail motion.
- `TDDraw::drawParticleTriangles`, `drawParticleDistortedTriangles` (0.18.11, 3DS): take clip-space vertices and indices (new `TDDraw::particleVertexToClip`, split from `transformToClip`).
- **Black screen in showcase frames without draws** (`platform/3ds/host/gfx.c`): showcase builds send a first frame while the title screen loads, and clear frames without draws to black, instead of the blue left by the uninitialised Citro3D buffer or the game's clear. The normal build is unchanged.

## Warp pod paths: one indexed draw, skipped off screen (Nov 4 2026)
- `WarpPod::drawCylinder` (3DS): the same quads from the same points, but each cross-section's four vertices are shared by the quads on both sides of it (240 vertices a path instead of 708 transformed on the CPU) and the path is one indexed draw instead of four of 192 vertices. A path whose bounding sphere is outside the view (`MR::isJudgedToClipFrustum`) is not drawn. The pods' paths cost 192 ms every 100 frames in the Observatory (CIA 0.19.8 log), a fifth of the draw phase.
- `TDDraw::drawStageIndexed` (3DS, new): `drawStageTriangles` for an indexed triangle list of up to 512 vertices, with a static vertex buffer.

## Far models: one draw for a fixed model small on screen (Nov 5 2026)
- `DrawBuffer::drawOpa` (3DS): `rvlNativeFarPrepare(mModel)` before the shape drawers, which builds the far draw's state from the model's main material once and counts the buffer's draw.
- `DrawBufferShapeDrawer::draw` (3DS): a packet goes to `rvlNativePacket` only when `rvlNativeFarPacket` did not take it. An instance whose far model (`.far` next to its `.n3d`, written by the converter, `tools/3ds/native/far.py`) is under 16 pixels of radius on screen (back at 20) is drawn as that one draw at its first packet, and its other packets are skipped. Only models with no joint, colour, pattern or visibility animation, no billboard or weighted vertex and only opaque materials have one. An instance with a hidden shape is drawn in full.

## Captures, lower detail colours, joint callbacks, LOD count (Nov 5 2026)
- `JUTTexture::~JUTTexture` (3DS): `rvl3DSInvalidateJUTTexture(this)`. A texture made later at the same address took the screen capture of the one before it: GalaxyMapController's, made in each scene's heap, showed the scenario selector's galaxy (or Gateway's planet) on the Observatory's map board.
- `GalaxyMapController::init` (3DS): the texture is cleared to black instead of copying the frame buffer while the scene loads (black behind the wipe on the Wii. Here the last 3D frame left in the render target).
- `LiveActor::calcAnmMtx` (3DS): a model with a joint callback this loop (JointController) is calculated in the loops that are not drawn too. Dino Piranha's tail nodes read their joints' places and directions back every loop. A loop or two old, the tail shook and stretched.
- `LodCtrl::update` (3DS): counts the instances showing their high, middle and low model (and hidden) for the periodic log (`gRvl3DSLodShown`).

## Mario's parts timed (Nov 5 2026)
- `MarioActor::controlMain` and `MarioActor::updateBehavior` (3DS): their calls grouped under `SysTimer3DS` 50-58 (`SysTimer3DS.hpp` lists them), printed every profile window on the log line `Mario parts ms`. Mario's update was about 1.9 ms a loop in Good Egg (CIA 0.19.10), half of it outside `Mario::update`.

## Mario::update phases timed (Nov 5 2026)
- `Mario::update` (3DS): a `SysPhase3DS` marks five consecutive phases (59-63, listed in `SysTimer3DS.hpp`) on the 'Mario parts ms' log line. CIA 0.19.12: `Mario::update` was 90-140 ms of Mario's 110-160 ms every 100 loops, ground 20 and walls 5 of it.

## Mario's rainbow trail in the loops the 3DS draws (Nov 5 2026)
- `MarioActor::calcViewBlurModel` (3DS): a pose is stored once three loops have passed since the last one, instead of when `_37C % 3 == 0`. The function runs only in the loops the 3DS draws (one in three when behind), which can all fall on another remainder: the trail kept its first pose, a white Mario (seven colours added) where the recovery bubble started (CIA 0.19.15).
## Particles of several emitters in one draw (Nov 5 2026)
- `JPABaseShape::setGX` (3DS): blending and depth go through `JPA3DS::setShapeState`, which draws the kept particles first only when they change, instead of `JPA3DS::flush` before every emitter. `JPA3DS::setAlphaCompare` likewise draws them first only when the PICA test changes. Emitters sharing their state and textures join one batch (the 3D particles were about 5 ms a drawn frame in the paused Comet Observatory, CIA 0.20.12).
- `JPAEmitterManager::draw` (3DS): `JPA3DS::beginDraw()` after its direct setup, so the first emitter sets that state again.

## Upstream syncs

- **5 Nov 2026: merged 47 Petari commits (base `6804bd317` to `50c1eae28`).** Conflicts resolved:
  - `OceanSphere.cpp`, `SnowFloor.cpp`, `SnowFloorTile.cpp`: upstream's `};  // namespace` closer kept after our 3DS code.
  - `SpinDriverPathDrawer.cpp`: upstream's `GXCmd1f32` writes on the Wii side of our `#ifndef __3DS__`.
  - `LayoutUtil.cpp`: upstream version with our two guards put back (`__MWERKS__` template instantiation, `__3DS__` GX state).
  - `HashUtil.cpp`: upstream version as is. Its local `tolower` moved to `<cctype>`, so our `__MWERKS__` guard is no longer needed.
  - `README.md`: the port's README stays. Upstream's new one is kept, renamed, in the development repository.

  Wii `main.dol` SHA-1 is still `9a71008ae1ee9010e267fa67d1f0b0d4f0e895dd`, and the 3DS build is clean.

## Game data inside main.dol read from the SD card

- **5 Nov 2026.** `src/Game/System/ErrorMessageArchive.cpp`, `GalaxyInfoTable.cpp`, `StoryProgressTable.cpp`: under `__3DS__` they skip `#include "assets/<name>.hpp"`.
  - These are the byte arrays the Wii build extracts from `main.dol`.
  - The 3DS build now defines `cStoryProgressTable`, `cGalaxyInfoTable` and `cErrorMessageArchive` in `platform/3ds/rvl/port_data.cpp`. It fills them at startup from `sdmc:/smg/port/`, which the converter writes from the user's own `main.dol` (SHA-1 checked).
  - **Why:** the CIA contains no Nintendo data and can be shared.
  - `tools/3ds/builder/convert_assets.py` is removed, and `tools/3ds/configure.py` no longer needs the Wii build first.
  - Wii SHA-1 unchanged. The Wii view of the files shows no difference.

## Why the streamed music stops for good (Nov 6 2026)

- `src/JSystem/JAudio2/JASAramStream.cpp`: under `__3DS__`, `report3DSStreamStop` writes to the log, once per place, each of the nine places that set `UNK_BOOL_B`, with their values.
  - `UNK_BOOL_B` is shared by every stream and never cleared. Once it is set, `channelProc` pauses every stream, so the music stops for good while sound effects and voices go on.
  - **Why:** in the CIA 0.21.1 test the music stopped for good at a random moment of play, and the log could not say why.
  - Logging only. Behaviour unchanged. Wii SHA-1 unchanged. The Wii view of the file shows no code difference.

## A comment on every 3DS block (Nov 6 2026)

- Every `#ifdef __3DS__` / `#ifndef __3DS__` block of `src/`, `include/` and `libs/` that had no comment got a one-line comment above it saying what the 3DS does there and why (703 blocks in 197 files). The comment sits above the directive, so both builds see only a comment.
- 18 empty `#ifdef __3DS__ ... #endif` blocks (leftovers of earlier edits) were removed.
- `src/Game/Screen/WipeFade.cpp`: a dead copy of `GXSetColorUpdate`/`GXSetBlendMode` under `#ifdef __3DS__` inside the Wii branch (never compiled by either build) was removed. The Wii's own calls stay above it, under `#ifndef __3DS__`.
- Wii SHA-1 unchanged (full Wii rebuild). The Wii view of the 197 files (each file as the Wii compiler sees it) differs in comments only.

## Screen captures retried until they copy (Nov 7 2026)

- `src/Game/Screen/CaptureScreenDirector.cpp` (`captureIfAllow`): under `__3DS__`, a requested capture (`_18`) is cleared only when `rvl3DSLastCaptureDone()` (`platform/3ds/rvl/jut_texture.cpp`) says the screen was really copied.
- `src/Game/Screen/GalaxyMapController.cpp` (`draw`): under `__3DS__`, the map's capture of the `ReadyGame` nerve is retried each frame of that nerve until it copies.
  - **Why:** in a frame the renderer skips (`host/gfx.c`, `sSkipFrame`, more frequent when the game runs behind, as after a pause in the HOME Menu) `hostGfxCopyToTexture` copies nothing, but the game had already marked the one-time request as done. The capture texture then kept an old image: a tester entering a planetarium saw the closing wipe show Gateway's Pull Star tutorial, captured earlier by `CameraCover`.
  - Wii SHA-1 unchanged (Wii rebuild). The Wii view of both files differs in comments only.

## The Star Pointer's world position (Nov 7 2026)

- `src/Game/Screen/StarPointerDirector.cpp` (`StarPointerPeekZ`): under `__3DS__`, `setDrawSyncToken` fills `mProjectionParameters` and `mViewportParameters` from `MR::getCameraProjectionMtx()` as `GXGetProjectionv` lays them out (the same mapping `TDDraw::project2D` uses on the Wii), with the whole frame buffer as viewport. `drawSyncCallback` ignores a depth of 0 (a frame the renderer skips) and keeps the last position.
  - **Why:** the Wii fills both arrays here with `GXGetProjectionv`/`GXGetViewportv`. The 3DS branch only read the depth and left them at zero, so `TDDraw::invProject` made the pointer's world position NaN. A tester saw Star Bits shot with the pointer fly unseen (only their sound) and not follow the cursor, and the planetarium's hungry Luma eat Star Bits shot anywhere.
  - Wii SHA-1 unchanged. The Wii view of the file differs in comments only.

## Star Bits shoot with R only (Nov 7 2026)

- `src/Game/MapObj/StarPieceDirector.cpp` (`StarPieceShooter`, the shot and "no Star Bits" checks) and `src/Game/NPC/TicoFat.cpp` (feeding the hungry Luma): under `__3DS__`, the remote's B counts only when the 3DS R button is held (`rvl3DSStarBitKeyHeld`, `platform/3ds/include/Pad3DS.hpp`).
  - **Why:** on the 3DS, A + B together is also the remote's B (`platform/3ds/rvl/kpad.cpp`), for the title screen and the menus' back. A tester shot Star Bits with A + B. The owner chose R as the only Star Bit button.
  - With it `kpad.cpp` gives R as the remote's B whenever the pointer shows (touch screen or C-Stick cursor), no longer Z with the C-Stick cursor.
  - Wii SHA-1 unchanged. The Wii view of both files differs in comments only.

## The first-transformation message of each form (Nov 7 2026)

- `src/Game/Player/MarioActor.cpp` (`calcAnimInMovement`): under `__3DS__`, the switch that calls `MR::explain...MarioIfAtFirst` uses the `PlayerMode` cases of the original code (`jumptable_805A386C`): Invincible, Fire (`PlayerMode_2`), Ice, Bee, Hopper, Teresa, Foo (flying).
  - **Why:** the decomp's C++ (non-matching, so built only for the 3DS) had the forms in the wrong cases, for example mode 4 (Bee) called `explainFireMarioIfAtFirst`. A tester's first Bee Mario showed the Fire Mario message and fanfare, then `BGM_FIRE_B` started and never stopped, since only leaving Fire Mario stops it. Every other first transformation showed the wrong message too.
  - Wii SHA-1 unchanged. The Wii view of the file differs in comments only.

## The ring of water follows the Wii's recipe (Nov 7 2026)

- `src/Game/Map/OceanRingDrawer.cpp` (`OceanRingPartDrawer::drawDynamic`, `drawDynamicBloom`): the existing `__3DS__` branches now add the scrolls `OceanRingDrawer::update` moves (`_C`, `_10`, `_14`, `_18`, the texture matrices 0x1E and 0x21 of `loadMaterial`), and `drawDynamic` draws `loadMaterial's stages: the two wave samples averaged, then the screen capture (`MR::getScreenResTIMG`, projected per vertex as `MR::loadTexProjectionMtx` does) times `color2` added on top, alpha from the vertices, alpha test greater than 0.
  - **Why:** the branch multiplied the wave texture by itself and by `WaterIndirect.bti`, without the scrolls or the screen behind the water: in Loopdeeloop the water stood still and lacked its see-through look (a tester). The indirect warp and the compare stage have no 3DS equivalent and are left out.
  - Wii SHA-1 unchanged. The Wii view of the file differs in comments only.

## The bowl of water follows the Wii's recipe (Nov 7 2026)

- `src/Game/Map/OceanBowl.cpp` (`OceanBowl::draw`): the existing `__3DS__` branch draws `loadMaterial`'s stages through `WaterRender3DS::makeWaterState` (shared with `OceanRingDrawer.cpp`, which now uses it too): the waves at TEXCOORD0 and TEXCOORD1 (`mVtxTex1Array`, scrolls `mTexU1`, `mTexV1`) averaged, then, out of the water, the screen capture (`MR::getScreenResTIMG`, projected per vertex) times `sOceanBowlTevReg1` added. In the water, no capture and additive blending, as on the Wii. Alpha is the vertex alpha times `Mask.bti` at TEXCOORD4, sampled on the CPU at the vertices (the 3DS has three texture units, the recipe four).
  - **Why:** the branch multiplied the waves by `WaterIndirect.bti` and the mask, with no screen behind the water and the second wave sample read from the indirect coordinates. The indirect warp and the compare stage have no 3DS equivalent and are left out.
  - Wii SHA-1 unchanged. The Wii view of the file differs in comments only.

## The ring of water draws only the parts in view (Nov 7 2026)

- `src/Game/Map/OceanRingDrawer.cpp` (`OceanRingPartDrawer::drawDynamic`, `__3DS__` branch): a part outside the view frustum (`MR::isJudgedToClipFrustum`, radius from its centre to its end rows plus `mWidthMax`) is skipped. The part's rows share their vertices in one indexed triangle draw instead of one strip per row pair. A part farther than `sDistancePartDL` from the camera keeps every other row and column.
  - **Why:** the 3DS sends every vertex each frame into 16384 transient vertices (`gfx.c`, `ARENA_TRANSIENT`). The whole Loopdeeloop track drawn as strips filled it and about 400 draws a frame were dropped (effects and HUD parts vanished, tester log 7 Nov). The Wii draws far parts from display lists.
  - Wii SHA-1 unchanged. The Wii view of the file differs in comments only.

## The moving spider thread maps its texture across the ribbon (Nov 7 2026)

- `src/Game/MapObj/SpiderThreadPart.cpp` (`appendThreadRibbonSegment`, `makeThreadRibbonVertex`, `__3DS__` block): s is 0 on a ribbon's edge 0 and 1 on edge 1, as the Wii's `sendPoints*`, not 0 at a segment's start and 1 at its end. The left lower ribbon's edge 0 goes 18 to the front, as `leftLowerPoint1`, not 15.
  - **Why:** a moving thread is drawn in many segments, and each showed the texture's transparent sides at its ends: the thread looked dashed after Mario had hung on it (owner, 7 Nov). A still thread is one segment, so it looked whole.
  - Wii SHA-1 unchanged. The Wii view of the file is unchanged.

## Sound names in messages read in the 3DS byte order (Nov 7 2026)

- `src/Game/Util/StringUtil.cpp` (`MR::convertUTF16ToASCII`, `__3DS__` branch): each character is read as a `u16` value, stopping at 0 or above 0xFF, instead of its two bytes in the Wii's order.
  - **Why:** the converter stores the game's text little-endian (`tools/3ds/builder/bmg.py`, sound tags of group 2 included), so the first byte was the character and the loop stopped at once: `CustomTagProcessor::exeSoundGroup` played an empty name. The Lumas' "TRANSFORM!" cry, and any sound a message names, was silent (owner, 7 Nov). The function's only caller.
  - Wii SHA-1 unchanged. The Wii view of the file differs in comments only.

## The Observatory's map board shows the map from the start (Nov 7 2026)

- `src/Game/Screen/GalaxyMapController.cpp` (constructor, `draw`, `__3DS__` branches): the constructor still clears the map texture and now sets `sInitialCapturePending`. `draw`, while the controller is dead, makes the Wii's first copy of the map (`capture`) at the scene's first drawn frame (first written for frames with `MR::isWipeBlank()`, which never came: the Observatory's fade opens from the first frame. Changed the same day), retried until `rvl3DSLastCaptureDone()`, then `killAllLayout()` as the constructor's `kill()` after the Wii's copy.
  - **Why:** the copy made in the constructor took the last 3D frame left in the render target, so it had been replaced by a black texture: the map board (`AstroMapBoard`) stayed black until the map was opened and closed once (owner, 7 Nov). Behind the closed wipe the map drawn for the copy is not seen.
  - Wii SHA-1 unchanged. The Wii view of the file differs in comments only.

## No still picture over a camera cut (Nov 7 2026)

- `src/Game/Camera/CameraCover.cpp` (`movement`, `draw`, `__3DS__` branches): a camera cut no longer requests the "Camera" capture timing nor runs the capture (`DrawType_CaptureScreenCamera`), and `draw` shows nothing.
  - **Why:** the Wii copies the screen in `movement`, outside the draw, while it still holds the last frame. On the 3DS the copy opens the new frame first (`platform/3ds/host/gfx.c`, `beginFrame`), which clears the screen, so the copy was empty. While the "Camera" timing held, the water that shows the screen behind it (OceanRing, Loopdeeloop) went dark (owner, 7 Nov). Without it the "Indirect" copy is made every frame and the cut is seen directly.
  - Wii SHA-1 unchanged. The Wii view of the file differs in comments only.

## The manta steered with the circle pad (Nov 7 2026)

- `src/Game/Ride/SurfRay.cpp` (`updateRotate`) and `src/Game/Ride/SurfRayTutorial.cpp` (`update`), `__3DS__` branches: the remote's acceleration comes from `rvl3DSSurfRayAcceleration` (`platform/3ds/include/Pad3DS.hpp`, `platform/3ds/rvl/kpad.cpp`) instead of `MR::getCorePadAcceleration`: the remote held upright and tilted by the circle pad across, fully over 90 degrees (x = sin, y = 0, z = -cos).
  - **Why:** on the Wii the manta is steered by tilting the upright remote. `kpad.cpp` reports a remote at rest, held level, so the manta did not steer and the penguin's lesson saw no tilt (owner's request, 7 Nov: steer with the circle pad).
  - Wii SHA-1 unchanged. The Wii view of both files differs in comments only.

## The top screen is now 5:3 (Nov 17 2026)

- `__3DS__` branches in `src/Game/Camera/CameraContext.cpp` (`getAspect`), `src/Game/Camera/CameraViewInterpolator.cpp` (`calcBinder`), `src/Game/Util/ScreenUtil.cpp` (`getScreenWidth`), `src/Game/Screen/LayoutManager.cpp` (`calcAnim`), `src/Game/Util/LayoutUtil.cpp` (`copyLayoutDrawInfoWithAspect`) and `src/Game/Screen/HomeButtonLayout.cpp` (`initHomeButtonInfo`): the wide path (`MR::isScreen16Per9`, which `SCGetAspectRatio` in `platform/3ds/rvl/sc.cpp` keeps on) uses the 5:3 values: aspect 5 / 3 instead of 16 / 9, wide screen width 760 (456 * 5 / 3) instead of 832, layout location adjust 0.8 (608 / 760) instead of 0.75, HOME Menu adjust 760 / 608. The blur aspect in the 3DS branches of `FallOutFieldDraw::draw`, `DepthOfFieldBlur::draw` and `ImageEffectLocalUtil::blurTexture` is 1.25 ((5 / 3) / (4 / 3)) instead of 1.333.
  - **Why:** the top screen is 400x240, 5:3. With the 16:9 values the 3D view and the layouts were drawn for a wider screen and squeezed into it: the 3D view 6.25% too narrow ((5:3) / (16:9) = 15/16) and the layouts 8.7% (760 / 832), their positions spread for an 832-wide screen. On the title and file select screens, the logo, the text and the planets are 6 to 9% wider with the 5:3 values, at the same height.
  - The Wii view of the files differs in comments and preprocessor lines only. The Wii build wasn't rebuilt to check its SHA-1.

## Miis lit by the scene's light (Nov 17 2026)

- `src/Game/NPC/MiiFacePartsHolder.cpp` (`drawExtra`, `__3DS__` branch): `MR::loadLight(1)` before the heads are drawn, as the Wii's branch does. `platform/3ds/rvl/rfl.cpp` (`drawHead`) lights the heads with that light (`rvlNativeLoadedLight`) the way `setTevOpa` and `setTevXlu` do: material 165 times ambient 128 plus lights 0 and 1, doubled, and for the opaque parts a rim from light 2 (the camera) that brightens what turns away from the camera.
  - **Why:** the heads were lit by one fixed light from the front with a 55% floor, so they looked flat next to the Wii's, without its shading and the bright edges.
  - The Wii view of the file differs in comments only.

## The native renderer forgets the models of the scenes before (Nov 20 2026)

- `src/Game/Scene/Scene.cpp` (`Scene::Scene`, `__3DS__` branch): calls `rvlNativeSceneStart` (`platform/3ds/gx/native.cpp`), which empties the native renderer's tables of lower detail models (`rvlNativeSyncMaterials`, from `MR::syncMaterialAnimation`) and of the colours kept for the models they follow.
  - **Why:** those tables know models by their address and were never emptied. A model of a later scene at the address of an old lower detail model found that model's entry and read the model it followed, already gone: in Battlerock with the Daredevil comet its model data was a float (608.0) and the console stopped (public issue #2, Luma dump: data abort in `rvlNativePacket`, CIA 0.21.4).
  - The Wii view of the file differs in comments and preprocessor lines only.

## The star ball rolls with the circle pad (Nov 20 2026)

- `src/Game/Ride/SphereAccelSensorController.cpp` (`clacXY`, `__3DS__` branch): the stick values of the base class (`SpherePadController::clacXY`, the game's own stick controller for spheres) instead of the remote's tilt.
  - **Why:** `platform/3ds/rvl/kpad.cpp` reports a remote that is never tilted, so the star ball of Rolling Green and the other Tamakoro stages did not move (public issue #1). Owner's choice (20 Nov): the circle pad, not the gyroscope, as for the manta.
  - The Wii view of the file differs in comments and preprocessor lines only.

## The full screen blur draws the last frame's copy, as the Wii (Nov 20 2026)

- `src/Game/Screen/FullScreenBlur.cpp` (`MR::drawFullScreenBlur`, `__3DS__` branches): the Wii's steps in a corner of the screen. The screen is copied whole, the screen capture drawn shrunk to 128x64 pixels in the top left corner and that corner copied (two static copies taking turns), then the whole copy drawn back (RGB only, as DirectDraw writes). The last frame's 128x64 copy is drawn larger by `param2`, linearly filtered, and both layers take their alpha from the constant alone (`param3`, `param4`), as the Wii's TEV stage `GXSetTevAlphaIn(ZERO, ZERO, ZERO, A0)`. The 74% black layer is gone. The 128x64 copies are RGB565 as the Wii's (`rvl3DSCaptureJUTTextureRegionRgb565`: an RGBA8 copy converted by two display transfers, host/gfx.c).
  - **Why:** the Wii shrinks the screen to 128x64 below the visible frame buffer (`GXSetScissorBoxOffset`), copies it into MarioActor's texture (`nonFilteredCapture` at 0, 464) and stretches it over the next frame: soft trails outward. The 3DS drew the current screen again with black over it, an estimate from footage, so Dino Piranha's roar dimmed the scene instead of blurring it (AppleBerries, 9 Nov, Switch footage compared frame by frame).
  - Wii SHA-1 unchanged. The Wii view of the file differs in comments and preprocessor lines only.

## The lens flare reads the last result of the sun check (Nov 23 2026)

- `include/Game/MapObj/BrightObj.hpp` (`BrightInfo::mLastIndex`, `__3DS__` only) and `src/Game/MapObj/BrightObj.cpp` (`BrightInfo::write` and `reset`, and `BrightObjBase::getCenter`, `getBrightCenter` and `getBright`, `__3DS__` branches): the readers take the slot written last.
  - **Why:** the Wii writes one result a frame (GX draw sync callback) and the lens flare reads one, so the reader is always on the slot just written. The 3DS checks the sun only in drawn frames (a dropped frame runs no draw, `GameSystem::frameLoop`), one in three when the game runs behind, while the reads go on every frame: the two reads in between fell on the slot to be written next, a result about nine frames old. The flare jumped between the sun's place and brightness now and nine frames before, and went out whenever that old result had the sun hidden (the cutscene after the first Grand Star, LocalClownPeter, 8 Nov. Still there with CIA 0.22.0, owner, 23 Nov).
- `src/Game/Screen/LensFlare.cpp` (`LensFlareDirector::setDrawSyncToken`, `__3DS__` branch): the `hostGfxFrameDropped` condition of 20 Nov and its `host.h` include are gone. That function runs in the draw, which a dropped frame never reaches, so the condition never changed anything.
  - Wii SHA-1 unchanged. The Wii view of the files differs in comments and preprocessor lines only.
## The map board's copy of the galaxy map has the layout projection (Nov 20 2026)

- `src/Game/Screen/GalaxyMapController.cpp` (`GalaxyMapController::capture`, `__3DS__` branch): `MR::setupDrawForNW4RLayout(1.0f, false)` before `drawForCapture`, the same orthographic matrix the Wii sets there with `GXSetProjection`.
  - **Why:** the map's layouts are drawn without a projection setup of their own. The copy the 3DS makes at the scene's first drawn frame (the Wii makes it while the scene loads) ran with the scene's 3D projection still set, so the map never reached the screen and the map board behind Rosalina showed that frame of the game: on loading a save, and after leaving the Terrace dome, which reloads the Observatory (owner, 9 Nov). The copy made when the map closes came after other layouts had set the projection, which is why opening the map once fixed the board.
  - Wii SHA-1 unchanged. The Wii view of the file differs in comments and preprocessor lines only.

## Screen captures drawn by a J2DPicture are opaque, as the Wii's RGB565 (Nov 20 2026)

- `src/Game/Util/DirectDraw.cpp` (`drawJ2DPictureTriangles`, inside the `__3DS__` block): when the first texture is a capture whose format has no alpha (`rvl3DSIsOpaqueCapture`, platform/3ds/rvl/jut_texture.cpp: RGB565, also through a JUTTexture made on its image), its stage takes alpha from a constant 255 instead of the texture.
  - **Why:** a capture here copies the RGBA8 render target, alpha included (0 from the clear, and whatever the materials wrote). The Wii's copy into an RGB565 texture reads with alpha 255. The screen capture (`CaptureScreenDirector`, RGB565) that `SystemWipeHolder::drawGameScreenCapture` and `ScreenPreserver::draw` draw full screen was nearly transparent, so the clear colour (30, 30, 200) showed through with faint shapes of the scene: the closing ring wipe into the Terrace dome and the lives count after a fall were blue (owner, 8 Nov).
  - Wii SHA-1 unchanged (the change is inside the 3DS-only part of the file).

## Mario's joints in every loop (Nov 20 2026)

- `src/Game/Player/MarioAnimator.cpp` (`MarioAnimator::calc`): the 3DS branch that skipped Mario's joints in a loop that will not be drawn (`gRvl3DSSkipJointCalc`, Oct 31 "Mario on undrawn frames") is gone, with its `extern`. A comment says why. The function is the Wii's again.
  - **Why:** effects that follow Mario's joints are emitted in every loop. While the game was behind and drew one loop in three, the spin's trail, made from his hands' places, had them only every third loop and drew a zig-zag of straight pieces instead of an arc (owner, 8 Nov). His hit sensors on joints read them too. The other actors keep the skip (`LiveActor::calcAnmMtx`).
  - Wii SHA-1 unchanged (the object is not linked in the Wii build). The Wii view of the file differs in comments only.

## Joints of actors with a valid joint attack sensor in every loop (Nov 20 2026)

- `src/Game/LiveActor/LiveActor.cpp` (`LiveActor::calcAnmMtx`, `__3DS__` branch, and the `HitSensorInfo.hpp` include): the skip of an undrawn loop's joints (`gRvl3DSSkipJointCalc`) also needs no enemy attack sensor that follows a joint to be valid (`hasValidJointAttackSensor3DS`).
  - **Why:** such sensors are valid for a few loops only. With the joints of the last drawn frame the blow came from where the joint was before. The Octoombas of Good Egg (`Takobo`, sensor "attack" on the joint "Hear", valid for 5 loops) swung at Mario without hurting him while the game drew one loop in three (owner, 9 Nov). Not confirmed on console yet.
  - Wii SHA-1 unchanged. The Wii view of the file differs in comments and preprocessor lines only.

## The map board's copy made at the start of a frame (Nov 21 2026)

- `src/Game/Screen/GalaxyMapController.cpp` (`__3DS__` blocks: the namespace's request state, constructor, `draw`, new `rvl3DSDrawGalaxyMapCapture`), `include/Game/Screen/GalaxyMapController.hpp` (its declaration, under `__3DS__`) and `src/Game/Scene/GameScene.cpp` (`GameScene::draw` calls it first, under `__3DS__`, with the header's include): `draw` no longer copies the map itself. It asks for the copy, and `GameScene::draw` makes it at the start of the next frame, before anything is drawn. The frame is then cleared again (`hostGfxClearAgain`, platform/3ds/host/gfx.c), as the Wii's `GXCopyTex` clears what it copied. A request older than 3 frames (a scene gone) is dropped.
  - **Why:** with the layout projection (Nov 20 entry above) the map, drawn at the end of a frame for the copy, reached the screen. Where the copy could not be made it was retried every frame: after leaving the Terrace dome the Observatory showed the whole galaxy map in front of the game (owner, CIA 0.21.8. The log has GalaxyMapController at 13 ms a loop until the end). Made before the scene draws, a failed copy leaves nothing on the screen. gfx.c now logs why a screen copy is refused (GX queue full, or no linear memory for its texture), up to 4 times each.
  - Wii SHA-1 unchanged. The Wii view of the files differs in comments and preprocessor lines only.

## Stripe particles keep their rate at lowered detail (Nov 21 2026)

- `src/JSystem/JParticle/JPADynamicsBlock.cpp` (`JPADynamicsBlock::create`, inside the `__3DS__` block, and the `JPABaseShape.hpp` include in the 3DS includes): the lowered emission rate while the game runs behind (`hostPerfDetail`, 40-100%) no longer applies to an emitter whose base shape is a stripe (types 5 and 6).
  - **Why:** a stripe's particles are the points of one band. With 40% of them Mario's spin trail in Good Egg was a zig-zag of straight pieces. In light places (detail 100%) it was an arc (owner, CIA 0.21.8). Mario's joints in every loop (Nov 20 entry) was not the whole cause.
  - Wii SHA-1 unchanged (the change is inside the 3DS-only part of the file).
  - Dec 18 2026: it no longer applies to an emitter with a rate step (`mRateStep` not 0), which
    emits every few frames. Mario's bubble vortex (MarioGCaptureLight, resources 1406-1409, rate
    steps 5-60) lost half its layers at 40-60% detail and was thin and pale in the dome and in
    the fall recovery (owner, CIA 0.25.26, against the Wii).

## The frame of a one-time screen capture is drawn (Nov 21 2026)

- `src/Game/Screen/CaptureScreenDirector.cpp` (`requestCaptureTiming`, `__3DS__` block, plus the `host.h` include): after a capture timing is requested, `hostGfxDrawNextFrame()` (platform/3ds/host/gfx.c) makes the next frame drawn whatever the pacing, with its views calculated.
  - **Why:** the game asks for the capture in its update and takes it in the next draw, while the scene still draws. Entering a Terrace dome (`AstroChangeStageCube`) it asks in the same update for the capture and the stage change. When the pacing skipped that frame the capture waited for the next drawn one, after the scene had stopped drawing, and copied only the clear colour: the closing ring wipe and the lives count after a fall were flat blue (owner, CIA 0.21.8. Before `387365f5b` the nearly transparent copy let the live frame's shadow spots show through).
  - Wii SHA-1 unchanged.

## The black screen between scenes is a clear of the render target (Nov 21 2026)

- `src/Game/Scene/IntermissionScene.cpp` (`IntermissionScene::draw`, `__3DS__` branch with the Wii's `fillBox` under `#else`, plus the `host.h` include): in a drawn frame the render target is cleared to black (`hostGfxClearFrame(0x000000FF)`) instead of the full-screen black box. The first four drawn frames and every 120th are logged.
  - **Why:** while a scene loads the Wii shows this opaque black box. On the 3DS it did not show and the clear colour (30, 30, 200) stayed, so loading, the time before the title and the lives count after a fall were blue (owner, CIA 0.21.9). The intermission scene is the first draw of a frame (`GameSystem::draw`), so the clear gives the same image. The log tells this case apart from frames that reach the screen without this draw.
  - Wii SHA-1 unchanged.
- `src/Game/Player/MarioShadow.cpp` (`CollisionShadow::drawAndCaptureTex`, `__3DS__` branch): the corner saved, cleared and put back around the shadow capture is 16 pixels wider than the shadow's square (left, right and below). The GPU copy takes whole 8x8 tiles, so the captured texture also held scene pixels past the square and repeated them over its unused part. Materials projecting Mario's shadow (ShadowProjDummy) sample past the square, where the Wii's clamp reads the cleared edge: they read the sky of the screen's corner instead, and the Mandibugs' (StinkBugSmall) shells turned dark orange near Mario (owner, CIA 0.21.10-0.21.14).
- `src/Game/Boss/BossBegomanHead.cpp` and `include/Game/Boss/BossBegomanHead.hpp` (`calcJointEdge`, `__3DS__` branch, two members at the class end): the spike ring turns by the angle shown (`mShownAngle3DS`), which moves on by the loop's turn only in loops that are drawn (`hostGfxNextFrameDrawn`). The ring has 9 spikes, one every 40 degrees, and turns 13.2 degrees a loop: drawn one loop in three, each image showed it 39.5 degrees on and the spikes looked still (owner, Topmaniac, CIA 0.21.15). Only seen: the edge attack does not read the angle.
- `src/Game/Util/FurCtrl.cpp` (`FurCtrl::drawFur`, `__3DS__` branch): the fur layers are lit by the light loaded just before (`rvlNativeLoadedLight`), as the Wii's GX keeps it: the actor's light, or the fur's own light type (`MR::loadLight`). Bee Mario's fur asks for the player's light (`MR::initFurPlayer`, type 0). Lit with the fur actor's own light control instead, his collar was grey where the Wii's is white (owner, CIA 0.22.0).

## Early culling of whole materials (Nov 23 2026)

- `src/Game/System/DrawBuffer.cpp` (`DrawBufferShapeDrawer::draw`, `__3DS__` branch, and the declarations of `rvlNativePacketInView` and `rvlNativeCountEarlyCulled` in the `__3DS__` block at the top): a material none of whose packets is in view is not begun. Its light loaders still run.
  - **Why:** the native renderer culled a draw only after building its material and matrices, and a material whose packets were all off screen was begun first (`rvlNativeBegin`). The test is the late culling's (`rvlNativeOutsideView`, platform/3ds/gx), so what is drawn does not change. The loaders keep running because the next packets without one take the light loaded last. Part of the Comet Observatory block (owner, 23 Nov).
  - Wii SHA-1 unchanged. The Wii view of the file differs in comments and preprocessor lines only.

## The outside of Loopdeeloop's water pipe in the Wii's colours (Nov 24 2026)

- `src/Game/Map/OceanRingPipeOutside.cpp` (`OceanRingPipeOutside::draw`): the existing `__3DS__` branch now draws `loadMaterial`'s colours: the highlight (`WaterPipeHighLight.bti`, environment map from the normals through texture matrix 0x21, the view's rotation times `sEnvMapScale` times `qMtx2`) plus `sTevReg0`, then a white rim worked out at the vertices from the camera's light 2 as stage 0's alpha does. Normals are read with 14 fraction bits, as GX reads them.
  - **Why:** the branch multiplied `WaterPipeIndirect.bti` by the highlight, a dark grey. Loopdeeloop's water shows the screen behind it, this pipe, so the track stayed grey instead of azure (owner, CIA 0.22.0 to 0.22.12). The indirect warp has no 3DS equivalent and is left out.
  - Wii SHA-1 unchanged. Wii view 0/0.

## No GPU kicks inside a layout (Nov 24 2026)

- `src/nw4r/lyt/lyt_layout.cpp` (`Layout::Draw`, new `__3DS__` block, and `host.h` included under `__3DS__`): the root pane is drawn between `hostGfxHoldKicks(1)` and `hostGfxHoldKicks(0)` (platform/3ds/host/gfx.c), so no mid-frame GPU kick falls among a layout's draws.
  - **Why:** the CIA 0.22.15 log showed the GPU getting the same commands every frame for the first pause star and the map's Observatory silhouette, which flicker. Only the place of a kick among those draws changed from frame to frame. Owner approved the experiment. CIA 0.23.0 fixed the map silhouette, and with every layout draw sending the whole GPU state (gfx.c, CIA 0.23.1) the pause star too. The temporary lyt and gpu log lines are removed.
  - Wii SHA-1 unchanged. Wii view 0/0.

## Mario's mirrored animations cull the right side (Nov 24 2026)

- `src/Game/Player/MarioAnimator.cpp` (`MarioAnimator::switchMirrorMode`, two `__3DS__` blocks): the mirror flag is set and cleared as `1u << 31` instead of `1`.
  - **Why:** the Wii sets bit 0 of the model's flags, the bit `J3DModelX::drawIn` reads for mode list 0 (cull front, for the mirrored model). Metrowerks allocates bitfields from the top bit and GCC from the bottom, so the 3DS `drawIn` reads list 0 at bit 31, and the mirror never turned the culling over. Sliding down a wall seen from the front (animations 壁すべり and 壁くっつき mirrored by the camera's side) then showed the inside of Mario's back: pale, pinkish Mario (owner, Honeyhive, 24 Nov. The log named Body1_v, Cap_v, Face_v... drawn with a determinant of -1).
  - Wii SHA-1 unchanged. Wii view 0/0.

## B is the back while a menu's Back button shows (Nov 25 2026)

- `src/Game/Screen/BackButton.cpp` (`BackButton::control`, new `__3DS__` block, `Pad3DS.hpp` included under `__3DS__`) and `src/Game/Screen/PictureBookCloseButton.cpp` (`PictureBookCloseButton::control`, same): while the button is not hidden, `rvl3DSNoteBackButtonShown()` (platform/3ds/rvl/kpad.cpp) is called every update.
  - **Why:** on the Wii these buttons also answer the remote's B (scenario select, galaxy confirm, map, album). On the 3DS, B is the remote's A everywhere. The owner asked for B to be the back in those menus. kpad.cpp makes B alone the remote's B for two reads after a report.
  - Wii SHA-1 unchanged. Wii view 0/0.

## The cursor's trail as dense and long as the Wii's (Nov 25 2026)

- `src/Game/Screen/StarPointerBlur.cpp` (new `__3DS__` namespace after the constants. `StarPointerBlur::movement`, two `__3DS__` blocks): with one past position a frame, the trail adds before it the positions the Wii would have had, on a Catmull-Rom curve through the last positions (the next one extrapolated): 10 positions every 3 frames (3, 3, 4), per pad channel. The history restarts when the pointer has no past positions.
  - **Why:** the Wii Remote reports its pointer 200 times a second, so the game gets about 3.3 past positions a frame and the 20 trail points span about 6 frames. The 3DS remote (rvl/kpad.cpp) gives one a frame: the trail spanned 20 frames of straight pieces, angular with fast moves (owner, Nov 25 2026). Done in the trail only: other readers of the remote's samples (the shake, the pointer) keep the real ones.
  - Wii SHA-1 unchanged (the file is not linked from source in the Wii build). Wii view 0/0.

## The loading screen closes before the first scene (Nov 25 2026)

- `src/Game/System/GameSystemSceneController.cpp` (`GameSystemSceneController::startScene`, new `__3DS__` block. `hostLoadingFinish` declared in the file's existing `__3DS__` block): `hostLoadingFinish()` (platform/3ds/host/loading.c) before `mScene->start()`, except for the "Logo" scene (`MR::isEqualSceneName`), so the loading screen stays until the title (owner's 0.23.6 test).
  - **Why:** the owner asked for a loading screen before the title (the game's saving window, drawn by the builder from the disc, shown by a thread of the port). The first scene's start is when loading is over: the window closes there, and the call returns once it is gone and a few black frames have passed, so the title does not start under it. Later calls do nothing.
  - Wii SHA-1 unchanged (the file is not linked from source in the Wii build). Wii view 0/0.

## No co-star (P2) button or manual on the file select (Nov 25 2026)

- `src/Game/Screen/FileSelectButton.cpp` (`appear`, `disappear`, `control`, `createOthers`, `__3DS__` blocks): the P2 button (`mButtonCtrl[4]`, pane `P2ManualButton`) is forced to its Hidden nerve after the buttons appear or disappear, so it never shows, points or selects. The `2PGuidanceIcon` plate (`_48`, a GalaxyMapGalaxyPlain with its GalaxyNamePlate layout) is not created and not shown.
- `src/Game/Map/FileSelector.cpp` (`createManual`, `__3DS__` block): `Manual2P` is not created (`mManual` stays null). Its only way in, `callbackManual`, is the hidden button.
- `src/Game/NameObj/NameObjFactory.cpp` (FileSelector archive list, `__3DS__` block): the `P2Manual` archive is left out, so it is not loaded with the file select.
  - **Why:** the 3DS has one player. The owner asked to remove the P2 button and to keep the layouts it opened out of memory (Nov 25 2026).
  - Wii SHA-1 unchanged. Wii view 0/0.

## No Wii Message Board: the final Mailtoad thanks the player, no star list photo, no Luigi mails (Nov 25 2026)

- `src/Game/System/MessageHolder.cpp` (new `__3DS__` block after the archive names. `MessageData::getMessage` and `MessageHolder::initGameData`, `__3DS__` blocks): when the game's text is loaded, the node of `PeachCastleFinalGalaxy_Kinopio060` (the Mailtoad's "there's a congratulations letter, do you want it?") becomes the last of its talk (`mNextIdx` = 0xFFFF, it led to the Yes/No branch), and `getMessage` returns a thank-you for that message in the game's language (English, French, Spanish): player name form 1 ("Mr. Maaario"), "Woo woo! You did it! ♪", page break, "Thank you for playing!" (the Spanish first page on two lines: one line is wider than the balloon's 480-unit text box, checked by drawing TalkBalloonEvent with messagefont26 on the PC). The text is in the converted little-endian message format (tools/3ds/builder/bmg.py).
- `src/Game/NPC/KinopioAstro.cpp` (`makeArchiveList`, `init`, `branchFunc`, `eventFunc`, `__3DS__` blocks): in PeachCastleFinalGalaxy no staff letter mail task (`_198` null), no AllCompleteImage pictures, no letter icon. `branchFunc` and the SendLetter event are null-safe.
- `src/Game/Screen/PowerStarList.cpp` (`init`, `resetButtonAll`, `exeAppear`, `exeWait`, `__3DS__` blocks): the camera button (pane `Capture`) is kept in its Hidden nerve and cannot be selected. The Message Board drawing adaptor and the ODH converter are not created. `exeAppear` also hides the pane itself, since the button's controller does not run during the Appear animation (owner's 0.23.5 test: the camera showed until it ended).
- `src/Game/NWC24/LuigiMailDirector.cpp` (`sendMail`, `writeSendSize`, `__3DS__` blocks): the Mailtoad's letters about Luigi are not sent to the Message Board after a save, and their size is not counted.
  - **Why:** the 3DS has no Wii Message Board. The owner asked to remove every way of saving to it and to hide its layout buttons, and for the final Mailtoad to thank the player instead of offering the letter (Nov 25 2026). The Luigi mails and the photo failed (silently, or with a Message Board error window).
  - Wii SHA-1 unchanged. Wii view 0/0.
- `include/Game/Effect/AstroEffectObj.hpp` (`isSyncClipping` override, `__3DS__` block): the Comet Observatory's effect objects (73 torches AstroTorchLightRed, the blue ones, EffectTicoS) delete their effect while clipped (out of view or past their far distance) and emit it again when back, with SimpleEffectObj's own startClipped/endClipped.
  - **Why:** in the full Observatory all 73 torch flames were simulated behind the camera too (CIA 0.23.3 log: particles about 3% of the time). Owner's choice, 25 Nov 2026.
  - Wii SHA-1 unchanged. Wii view 0/0.

## Layout materials with one texture: no second C0/C1 lerp (Nov 25 2026)

- `src/nw4r/lyt/lyt_material.cpp` (`Material::SetupNativeTev`, `__3DS__` block): the stage that lerps the result between C0 and C1 is added only when the material has two or more textures, as in the Wii branch of `SetupGX`, where it sits inside the `else` of the one-texture case. The 3DS description added it after one texture too, so the colour was lerped twice: the pointer star's centre (texture at full intensity, C0 white, C1 blue 10,110,250) came out pink 246,193,251, as in the testers' screenshots, and 448 other materials in 78 layouts (frames, name plates, icons, windows) were off as well. The U6 audit (tools/3ds/audit/u6_layouts.py) modelled the same structure and was corrected with it.
  - **Why:** owner's report (25 Nov 2026): the hand and star pointers' inner star purple instead of the original blue.
  - Wii SHA-1 unchanged. Wii view 0/0.

## Sound mixing on the third core (2 Dec 2026, GitHub pull request 8)

- `src/JSystem/JAudio2/JASAiCtrl.cpp` (`readDspBuffer`, `__3DS__` block): waits until the other core has mixed a buffer before the game reads it (`rvlDSPWaitMixed`).
- `src/RVL_SDK/aralt/aralt.c` (`ARStartDMA`, `__3DS__` block): waits for all the queued sound before ARAM gets overwritten (`rvlDSPWaitQueue`), since the other core may still be reading those waves.
  - **Why:** on a New 3DS the sound is mixed on the third core (`platform/3ds/rvl/dsp.cpp`), a little after the game asks for it. On the Wii the DSP mixes.
  - The waits do nothing with `mixcore=0` in debug.txt, or when the other core's thread could not start.
  - Both files only get `__3DS__` blocks and comments: the Wii view of both shows no code difference.

## Volume shadows of near actors only (Dec 10 2026)

`src/Game/LiveActor/ShadowVolumeDrawer.cpp`, `ShadowVolumeDrawer::draw`: under `#ifdef __3DS__`, a volume shadow is drawn only when its actor is nearer the camera than 4000 units (`MR::calcCameraDistanceZ`). Each volume shadow is drawn twice, and in Honey Bee Kingdom they took about 2.3 ms of every drawn frame (CIA 0.24.4-0.24.6). The owner chose speed over far shadows. `ShadowVolumeFlatModel` has its own draw and is unchanged.

## Fur of near actors only (Dec 10 2026)

`src/Game/Util/FurCtrl.cpp`, `FurDrawManager::draw`: under `#ifdef __3DS__`, the fur of an actor is drawn only when the actor is nearer the camera than 4000 units (`MR::calcCameraDistanceZ`), like the volume shadows. In Honey Bee Kingdom the fur shells took about 1.6 ms of every drawn frame (CIA 0.24.6). Far actors show their body without the shells. Fur drawn outside the manager (Bee Mario) is unchanged.

## Dummy ARAM of 1 MB with NW4C audio (Dec 10 2026, branch block/audio-nw4c only)

- `src/Game/System/HeapMemoryWatcher.cpp` (`createRootHeap`, `__3DS__` block): the dummy ARAM at the bottom of MEM2 is 0x100000 bytes instead of 0xE00000.
- `src/Game/System/GameSystem.cpp` (`GameSystem::init`, `__3DS__` block): `JKRAram::create` gets an audio part of 0x100000 instead of 0xE00000.
- `src/Game/AudioLib/AudParams.cpp` (`aramSize`, `__3DS__` block): 0x100000 instead of 0xE00000, the size JAudio's ARAM heap is set up with.
  - **Why:** owner's decision (10 Dec 2026): the whole audio on NW4C. No JAudio wave is loaded any more (`platform/3ds/snd/OverwriteJAudio.cpp` replaces `src/Game/AudioLib/OverwriteJAudio.cpp`: each wave archive takes a 32-byte placeholder), so the 14 MB only held the streams' unused blocks (36 blocks of 0x2760 bytes, about 350 KB) and the placeholders. `platform/3ds/rvl/os_core.cpp` makes MEM2 13 MB smaller, so the game's heaps keep their size and the 13 MB stay free.
  - The three values must stay equal. Only on the NW4C audio branch: on the release branch JAudio still loads its waves there.
  - Wii view: `#else` keeps the original lines, no code difference.
## A late game catches up (Dec 10 2026)

`src/Game/System/MainLoopFramework.cpp`, `waitForTick` (`__3DS__` block): the loop's retrace wait reads the retrace count (`VIGetRetraceCount`) instead of only JUTVideo's one-message queue.
  - **Why:** with one message in the queue, after a slow loop only one loop started at once and every later one waited for a retrace while the game was still behind. In the Observatory (one drawn loop in four, the undrawn ones about 10 ms) that cost 4-5 ms a loop: 4 loops in 5 retraces, 80% speed (CIA 0.24.9 log).
  - A loop on time waits as on the Wii. A late loop starts at once without sleeping (on the Wii its receive found the waiting message and returned at once too; a 0.25 ms sleep in CIA 0.24.10 hung the boot), and the next loop is due one retrace later, never more than 4 retraces behind, so the game does not fast-forward after a load.
  - The original code stays in `#else`.

## Warp pod paths: one matrix per vertex (Dec 10 2026)

`src/Game/Util/DirectDraw.cpp`, `TDDraw::drawStageIndexed` (already `__3DS__`-only): the view and projection matrices are multiplied once per draw, then each vertex takes one product instead of `transformToClip`'s two. Same values, w included. Its only caller is `WarpPod::drawCylinder`, up to 240 vertices per path; the paths cost core 0 80-118 ms in 100 loops in the Comet Observatory (CIA 0.24.12 log).

## Layout materials: compiled TEV kept between frames (Dec 10 2026, branch block/ui-nw4c)

`src/nw4r/lyt/lyt_material.cpp`, `Material::SetupNativeTev` (already `__3DS__`-only): the material's TEV description is compiled with `rvlTevCompileCached(tev, program, this)` instead of `rvlTevCompile(tev, program)`.
  - **Why:** every material compiled the same description again on every drawn frame. `rvlTevCompileCached` (platform/3ds/gx/tev_compile.cpp) keeps the last program per material and reuses it only when the new description is identical byte for byte, so the stages drawn are the same.
  - Wii view: no change, the line is inside the `__3DS__` function.

## Area managers remembered by name (Dec 11 2026, branch block/ui-nw4c)

`src/Game/AreaObj/AreaObjContainer.cpp`, `AreaObjContainer::getManager`, with 16 slots added to `include/Game/AreaObj/AreaObjContainer.hpp` (`__3DS__` only): the manager found for a name is remembered, with a copy of the name.
  - **Why:** every query scanned up to 67 managers with `strstr`, and Mario asks several times each frame (water, camera and other areas). A slot answers only when its saved copy equals the asked name, and the answer depends only on that text, so it is always the scan's answer. Names of 32 bytes or more and failed scans are not remembered. The slots start empty in the constructor.
  - Wii view: the original line stays in `#else`, the members are inside `#ifdef __3DS__`.

## Mario's unused clock reads skipped (Dec 11 2026, branch block/ui-nw4c)

`src/Game/Player/Mario.cpp`, `Mario::update`: the six `OSGetTime()` calls whose value is thrown away become `MARIO_OSGETTIME()`, which is nothing on the 3DS and `OSGetTime()` on the Wii.
  - **Why:** on the 3DS each read is a system call plus 64-bit divisions (`platform/3ds/rvl/os_core.cpp`), with no effect on the game.

## Warp pod paths timed in the log (Dec 11 2026, branch block/ui-nw4c)

`src/Game/MapObj/WarpPod.cpp`, `WarpPod::drawCylinder` (inside its `__3DS__` branch), with three `extern "C"` declarations under `#ifdef __3DS__` after the includes: on the frames the periodic log times objects (`rvlGXObjectProfileOn`), the path's shape (bounds, culling, cross-sections) and its draw (`TDDraw::drawStageIndexed`) are timed as their own lines, "(warp pod path shape)" and "(warp pod path draw)".
  - **Why:** in the CIA 0.25.5 log the paths cost about 230 us each, four times what their code reads as. The two lines show which half holds the time before anything is changed. Measurement only: nothing drawn changes, and with the log's timers off the branch reads one flag.
  - Wii view: no change, the lines are inside `#ifdef __3DS__`.

## Dome change cubes test their shape first (Dec 11 2026, branch block/ui-nw4c)

`src/Game/AreaObj/AstroChangeStageCube.cpp`, `AstroChangeStageCube::isInVolume`: under `#ifdef __3DS__` the shape test (`AreaObj::isInVolume`) runs first and answers false when the position is outside.
  - **Why:** the checks before it only read the player's bind, the demo, the switch and the save data, so the answer is the same. Some of them format and look up flag names on every loop for each cube (`calcOpenedAstroDomeNum` reads eight grand star flags, `getPictureBookChapterCanRead` up to one per chapter). In the CIA 0.25.9 log the cubes cost core 0 about 18 ms in 100 loops in the Comet Observatory, while the player stands outside them almost always.
  - Wii view: no change, the early test is inside `#ifdef __3DS__`.

## Fur distance taken to the fur's bounding sphere (Dec 11 2026, branch block/ui-nw4c)

`src/Game/Util/FurCtrl.cpp`, `isNearForFur` (3DS-only helper inside `#ifdef __3DS__`): the camera distance now subtracts the radius of the fur shape (`J3DShape::mRadius` times the actor's largest scale) before the comparison with `kFurFar`, and the helper takes the `FurCtrl`.
  - **Why:** owner, CIA 0.25.9: the Queen Bee's fur appeared only just before Mario grabbed her. The distance was taken to the actor's origin, which for a very large actor stays past 4000 units while the camera is already near her body. Small actors (the bees) keep almost the same distance as before.
  - Wii view: no change, the fur distance is 3DS-only.

## Volume shadows without a controller are drawn again (Dec 11 2026, branch block/ui-nw4c)

`src/Game/LiveActor/ShadowVolumeDrawer.cpp`, `isNearForShadowVolume` (3DS-only helper inside `#ifdef __3DS__`): a drawer with no shadow controller counts as near and is drawn, as on the Wii.
  - **Why:** owner, CIA 0.25.9, crash in Flipswitch Galaxy just after arriving (Luma dump: data abort at address 0 in `ShadowVolumeDrawer::draw`, line of the distance test). The electric rails' and the ring beams' volume drawers (`ElectricRailShadowDrawer`, `RingBeamShadowDrawer`) are made without a `ShadowController` and override `isDraw`, so the distance test added in CIA 0.24.7 (`527908cce`) read the host through a null controller.
  - Wii view: no change, the helper is 3DS-only.

## Spiral demo camera reads its two times by value (Dec 17 2026, branch block/ui-nw4c)

`src/Game/Camera/CamTranslatorSpiral.cpp`, `CamTranslatorSpiral::setParam`: under `#ifdef __3DS__` the two 16-bit times packed in `num1` are read by value (high half first) instead of as two halves of its memory.
  - **Why:** AppleBerries, release 0.24.1: Cosmic Mario's race start in Honeyhive Galaxy stays frozen instead of turning around the scene. Its camera is `CAM_TYPE_SPIRAL_DEMO` with `num1` 0x00F00000 (cameraparam.bcam of HoneyBeeKingdomGalaxy). On the little-endian 3DS the memory halves come swapped, so the camera got 0 frames in place of 240 and its timer never moved.
  - Wii view: no change, the reads by value are inside `#ifdef __3DS__`.

## DirectDraw colours in the order the 3DS reads them (Dec 18 2026, branch block/ui-nw4c)

- `src/Game/MapObj/AstroDomeOrbit.cpp` (`AstroDomeOrbit::initDraw`, `__3DS__` block) and `src/JSystem/J2DGraph/J2DGrafContext.cpp` (`J2DGrafContext::fillBox`, `__3DS__` block): the vertex colour is built from the colour's r, g, b and a as 0xRRGGBBAA, the order DirectDraw reads.
  - **Why:** `Color8` and `JUtility::TColor` turned into a u32 give 0xAABBGGRR on the little-endian 3DS. The orbits' bloom band (0x00B464FF) reached the bloom with alpha 0, and with its blend (source alpha, one) drew nothing: the dome orbits never had their glow in any GalaxyCTR version (AppleBerries, release 0.24.1, owner 17 Dec 2026). CIA 0.25.24 saved the bloom's reduced image black in both dome views. The visible orbit came out as 7% of a white-yellow instead of the Wii's opaque blue. `fillBox` had the same cast.
  - The Nov 24 2026 bloom band 1.6 times as wide is removed, since its diagnosis (a band too thin) was wrong, and so are the orbit bloom log and the bloom image saves of Dec 17-18.
  - Wii view: no change, both edits are inside `#ifdef __3DS__`.
- Old 3DS light mode, all behind `hostLowMemory()` (the 96 MB layout) inside `#ifdef __3DS__`: `SceneFunction::executeDrawImageEffect` (`src/Game/Scene/SceneExecutor.cpp`) skips the normal bloom and its bloom models, `JPADynamicsBlock.cpp` halves steady emitters' particles once more, and `MR::createIndirectPlanetModel` (`src/Game/Util/LiveActorUtil.cpp`) returns no model, as for a planet without one. The flowers drawn only near Mario (CIAs 0.25.31-0.25.36) and the NPCs hidden past 30 m (CIAs 0.25.34-0.25.36) are removed, at the owner's request (21 Dec 2026): the flowers appeared late and the game stayed slow.
- Old 3DS light mode, more parts, asked by the owner (21 Dec 2026), behind `hostLowMemory()` inside `#ifdef __3DS__`: `GameScene::draw` (`src/Game/Scene/GameScene.cpp`) skips the `DrawType_ShadowVolume`, `DrawType_ShadowSurface` and `DrawType_EffectDraw3D` lists, so objects cast no shadows and 3D particles are not drawn. Shadow projections and particle updates still run. Mario's shadow is an alpha shadow and stays. `Flag::movement` (`src/Game/Map/Flag.cpp`) stops updating a flag with no base position, no base matrix and no fade once its wave phase passes 120 steps.
- Invisible layout panes skipped, asked by the owner (21 Dec 2026), inside `#ifdef __3DS__` on every model: `Pane::Draw` (`src/nw4r/lyt/lyt_pane.cpp`) returns early when the pane passes its alpha to its children and its global alpha is 0. The pane and its children would draw nothing visible. It saves the faded HP meter's draws while Mario moves.
- Demo guide joints always calculated, asked by the owner (21 Dec 2026), inside `#ifdef __3DS__` on every model: `LiveActor::calcAnim` (`src/Game/LiveActor/LiveActor.cpp`) does not skip the joints on an undrawn loop when the model has a "MarioPosition" joint. Demos put Mario on that joint each loop (`MR::setPlayerBaseMtx`: PrologueDirector, BossKameckBattleDemo, the 4 BossStinkBug demos, DinoPackunDemoPosition). With the joints of the last drawn frame Mario went back and forth in the run to the castle.
- Equal packets drawn together, asked by the owner (21 Dec 2026), inside `#ifdef __3DS__`: `DrawBufferShapeDrawer::draw` (`src/Game/System/DrawBuffer.cpp`) hands each shown packet to `rvlNativeBatchPacket` (`platform/3ds/gx/native.cpp`) before the far model and the plain draw, and calls `rvlNativeBatchFlush` after the loop. On the Old 3DS packets of a one-matrix shape with equal material values and light go out up to 10 in one draw (the festival's flowers); every other packet, and every packet on the New 3DS, draws as before.
  - **Why:** the Peach's Castle festival ran at 9% speed on a real Old 3DS (CIA 0.25.26 log): about 150 ms a frame, of which bloom about 10, particles 33, flowers 23 and the garden's indirect model about 20 plus its subdivision.
  - New 3DS and Wii view: no change.
- Undrawn particles only age, asked by the owner (21 Dec 2026), inside `#ifdef __3DS__`: `ParticleCalcExecutor::movementNormal` and `movementIgnorePause3D` (`src/Game/Effect/ParticleCalcExecutor.cpp`) set `gJPAUndrawnGroups` to groups 0 and 1 on the Old 3DS for the game scene's system (the one with adaptors). `JPAResource::calc` (`src/JSystem/JParticle/JPAResource.cpp`) then only counts the age of those groups' particles and frees them at the end of their life, for emitters with no particle callback and no child shape. Emitters, spawning and lifetimes run as before, so effects end on the same frame. The scenario select's own system still computes and draws them.
  - **Why:** the Old 3DS draws no 3D particles in the game scene (`GameScene::draw`), yet computing them took about 80 ms every 100 loops in the festival (CIA 0.25.42).
  - New 3DS and Wii view: no change.
- Mario's silhouette only behind the map, asked by the owner (21 Dec 2026), inside `#ifdef __3DS__` behind `hostLowMemory()`: `MarioActor::drawSilhouette` (`src/Game/Player/MarioActorShadow.cpp`) returns early unless `MR::isExistMapCollision` finds the map between the camera and Mario's waist (halfway from his feet to the cap, `_2AC`) or his cap. Mario hidden by the map still shows through it. Mario hidden only by an object with no map collision, or hidden only at the feet, shows no silhouette.
  - 31 Dec 2026, asked by the owner: the silhouette also appears when only a part of Mario is covered. `MarioActor::drawSilhouette` looks at 2 more points, his sides at a quarter of his height (an Old 3DS makes 2 of the 4 rays a picture, in turn), and asks `rvlNativeCrystalCovers` (`platform/3ds/gx/native.cpp`) whether a crystal is in front of him, as the small pieces beside a crystal have no collision.
  - **Why:** the silhouette redraws Mario's simple model every frame, about 4 ms a drawn frame on the Old 3DS in the festival (CIA 0.25.42), where he is almost never behind a wall.
  - New 3DS and Wii view: no change.
- Mario physics timers, asked by the owner (21 Dec 2026), inside `#ifdef __3DS__`: `MarioActor::movement` (`src/Game/Player/MarioActor.cpp`) is timed in phases 35-39, phase 59 of `Mario::update` (`src/Game/Player/Mario.cpp`) is split into 81-83 (`SysTimer3DS`, no effect when profiling is off). The log line "Mario physics ms/calls" gives their time and calls. The collision searches' timers (76-80, `KCollision.cpp`) were taken out after the CIA 0.25.44 log: the searches showed no change worth making with identical results, and their timers added 2 clock reads to up to 8000 calls every 100 loops.
  - **Why:** at the end of the festival on the Old 3DS Mario's movement takes about 3.6 ms a loop, 2 of them in collisions, and the parts must be known before optimizing them without changing a result.
  - New 3DS and Wii view: no change.
- Old 3DS speed cuts under `__OLD3DS__`, asked by the owner (21 Dec 2026): the light mode parts listed above, and the older ones of the same kind, moved from `#ifdef __3DS__` to `#ifdef __OLD3DS__` (defined in `tools/3ds/configure.py`), each still behind `hostLowMemory()` at run time. Whole blocks: `ParticleCalcExecutor.cpp` (both movements), `JPAResource.cpp` (undrawn particles), `LodCtrl.cpp` (early simpler models), `ShadowController.cpp` (far shadows), `Flag.cpp`, `MarioActorShadow.cpp` (silhouette capture and silhouette behind the map), `GameScene.cpp` (shadows and 3D particles), `SceneExecutor.cpp` (bloom), `LiveActorUtil.cpp` (indirect planet model). Inside expressions, `OLD3DS_LIGHT_MODE()` (`platform/3ds/host/host.h`, `hostLowMemory()` with `__OLD3DS__`, 0 without): `ShadowController.cpp` and `GameScene.cpp` (frames not drawn), `JPADynamicsBlock.cpp` (half the particles).
  - **Why:** the owner wants every Old 3DS cut in one place, easy to find and to switch off. The memory layout and start-up parts (heaps, file cache, texture limit, sound core) stay under `__3DS__`, as the Old 3DS cannot run without them.
  - New 3DS and Wii view: no change. Without `__OLD3DS__` the Old 3DS runs with none of the cuts.
- Flags in one or two draws, asked by the owner (22 Dec 2026), in the `#ifdef __3DS__` block of `Flag::draw` (`src/Game/Map/Flag.cpp`), on every model: the cloth's rows and the stick fill one batch of up to 192 vertices instead of one draw a row and one for the stick. They share the texture and the state, and their triangles go out in the same order, so the picture is the same.
  - **Why:** at the end of the festival the flags took about 5 ms a drawn frame on the Old 3DS (CIA 0.25.44), half of it in the draws.
  - Wii view: no change.
- No 3D scene behind the prologue's pages, asked by the owner (22 Dec 2026), under `__OLD3DS__` and `hostLowMemory()`: `ProloguePictureBook` (`src/Game/Screen/ProloguePictureBook.cpp`) sets `gRvl3DSPictureBookOpen` from `appear` to `kill`. Meanwhile `GameScene::draw3D` (`src/Game/Scene/GameScene.cpp`) returns early, as during a movie, and `GameScene::calcAnim` skips the joints as on an undrawn loop. The `GameScene` constructor clears the flag.
  - **Why:** the pages ran at 19 pictures a second on the Old 3DS (CIA 0.25.48), 37 ms for a drawn and an undrawn loop where 30 pictures need 33. The page's background (pane `Base` of `PrologueDemo`) is opaque, never animated and as large as the layout, so the scene behind it was never seen.
  - New 3DS and Wii view: no change.
- Undrawn particles are created with a lifetime only, asked by the owner (22 Dec 2026), under `__OLD3DS__`: for the emitters whose particles only age (entry of 21 Dec 2026 above), `JPAResource::calc` (`src/JSystem/JParticle/JPAResource.cpp`) skips `calcWorkData_c`, the emitter's colour and texture functions and the fields' `prepare`, and `JPABaseEmitter::createParticle` (`src/JSystem/JParticle/JPAEmitter.cpp`) sets the age and lifetime and zeroes the rest.
  - **Why:** the particle update still cost 170 to 185 ms in 100 loops of the Peach's Castle festival (CIA 0.25.48) for effects the Old 3DS never draws. The number of particles and the lifetime formula are the same, so effects still end by themselves.
  - New 3DS and Wii view: no change.
- Unchanged materials are not calculated again, asked by the owner (22 Dec 2026), under `__OLD3DS__` and `hostLowMemory()`: `ModelManager::updateDL` (`src/Game/LiveActor/ModelManager.cpp`) finds which material animations moved since the last calculation (`findMovingFlags`), and `DisplayListMaker::findStillMaterials` (`src/Game/LiveActor/DisplayListMaker.cpp`) the materials those leave alone. `J3DModel::calcMaterial` (`src/JSystem/J3DGraphAnimator/J3DModel.cpp`) and `DisplayListMaker::diff` skip them, so they draw with the snapshot they already have. Only for a model alone with its data: `J3DModel::entryModelData` counts the models in the new `J3DModelData::mModelNum`. Copies share the materials (the Toads), so they are always calculated.
  - **Why:** the castle garden plays a colour animation whose keys are all equal, on 26 of its 29 materials, at every drawn frame. The PC test (`tools/3ds/tests/materials`) counts about 106,000 cycles a frame before and 9,600 now, with the same values bit for bit over 20,000 frames of random starts, stops and jumps.
  - New 3DS and Wii view: no change.
- No joints for undrawn NPCs, asked by the owner (22 Dec 2026), under `__OLD3DS__` and `hostLowMemory()`: `NPCActor::calcAndSetBaseMtx` (`src/Game/NPC/NPCActor.cpp`) does not register its scale callback on a loop with no picture (`gRvl3DSSkipJointCalc`).
  - **Why:** the callback only scales the body for the picture, but a model with a callback gets all its joints calculated, so every NPC was calculated on the undrawn loops too. Estimated at about 1 ms a loop in the festival, not measured on the console yet.
  - New 3DS and Wii view: no change.
- Far Toads at rest update once in 4 loops, asked by the owner (22 Dec 2026), under `__OLD3DS__` and `hostLowMemory()`: new `Kinopio::movement` and `isRestingFar3DS` (`src/Game/NPC/Kinopio.cpp`). Only a Toad standing still for 60 loops, more than 1500 units from the player, with no hit, talk, rail, held star or demo. Its animation and sounds still advance every loop. It can notice a change up to 3 loops late.
  - **Why:** the Toads' movement took 1.4 to 2.1 ms a loop in the festival (CIA 0.25.53), mostly to choose again what they already do.
  - New 3DS and Wii view: no change.
- The festival's cannonballs fly without collision until near the ground, asked by the owner (22 Dec 2026), under `__OLD3DS__` and `hostLowMemory()`, only in `PeachCastleGardenGalaxy`: `MeteorStrike::updateFreeFlight3DS` (`src/Game/MapObj/MeteorStrike.cpp`). A ball's first flight finds the step where it touches the map, the next ones turn collision and gravity on again 10 steps before it.
  - **Why:** the balls took 0.55 to 0.7 ms a loop (CIA 0.25.53), and they repeat the same straight path through the air.
  - New 3DS and Wii view: no change. Other galaxies: no change, a moving platform there can stop a ball.
- JAudio's 64 DSP channels are not walked, asked by the owner (22 Dec 2026), under `__OLD3DS__` and `hostLowMemory()`: `JASDSPChannel::updateAll` (`src/JSystem/JAudio2/JASDSPChannel.cpp`) only sends the last group's message, which starts the next sub-frame.
  - **Why:** the NW4C engine plays every sound, so the walk found 64 idle channels 7 times a sound buffer. Estimated at up to 0.5 ms a loop, not measured on the console yet.
  - New 3DS and Wii view: no change.
- Mario's skin matrices are calculated once and only for a picture, asked by the owner (22 Dec 2026), under `__OLD3DS__` and `hostLowMemory()`: `MarioAnimator::calc` (`src/Game/Player/MarioAnimator.cpp`) calculates the joints alone in its first pass, and in its second one on a loop with no picture (`gRvl3DSSkipJointCalc`). `MarioActor::calcViewAndEntry` (`src/Game/Player/MarioActorDraw.cpp`) makes the skin if a picture comes without its own calculation.
  - **Why:** the skin of the first pass was replaced at once by the second one's, and only the picture reads it. The joints, which the effects and the hit sensors follow, are calculated in every loop as before.
  - New 3DS and Wii view: no change.
- The floor under Mario's shadow is searched only for a picture, asked by the owner (22 Dec 2026), under `__OLD3DS__` and `hostLowMemory()`: `CollisionShadow::create` (`src/Game/Player/MarioShadow.cpp`) keeps the shadow's place and direction on a loop with no picture and leaves the search of the floor's polygons. `CollisionShadow::calcView` makes it if a picture comes without its own `create`.
  - **Why:** only the drawn shadow reads those polygons. The searched area adapts to the number of polygons once a picture instead of once a loop.
  - New 3DS and Wii view: no change.
- Flags with shared vertices, asked by the owner (22 Dec 2026), under `__OLD3DS__` and `hostLowMemory()`: `Flag::draw` (`src/Game/Map/Flag.cpp`) goes to `drawFlagShared`, which colors and transforms each point of the cloth once and draws the same triangles in the same order through indices. `TDDraw::drawStageIndexed` (`src/Game/Util/DirectDraw.cpp`, already 3DS only) takes one colour per vertex as an optional last argument.
  - **Why:** each point was calculated up to 6 times, 144 vertices instead of 35 for each of the festival's 28 small flags. About 63000 to 9000 cycles a flag in the emulated ARM11 (`tools/3ds/tests/flags`), not measured on the console yet.
  - New 3DS and Wii view: no change.
- The hidden parts of the star pointer are left out, asked by the owner (23 Dec 2026, plan of the whole port's review), inside `#ifndef __3DS__`: `StarPointerDirector::update` (`src/Game/Screen/StarPointerDirector.cpp`) does not calculate the guidance's panes, which the 3DS never draws, and `StarPointerLayout::calcAnim`, `draw` and `control` (`src/Game/Screen/StarPointerLayout.cpp`) leave out the 1P and 2P tags, which show with 2 remotes only.
  - **Why:** the tags' animation was looked up by name and bound again twice in every loop. The pointer's update goes from about 90,000 to 48,000 cycles in the emulated ARM11 (`tools/3ds/tests/pointer`), with the same GPU commands over 3300 frames.
  - Wii view: no change.
- The 16 view volumes of a loop share their planes, asked by the owner (23 Dec 2026, plan of the whole port's review), inside `#ifdef __3DS__`: `ClippingJudge::movement` (`src/Game/LiveActor/ClippingJudge.cpp`) computes the first volume and copies it with another far plane (`copyVolume`).
  - **Why:** the volumes have the same camera and differ in the far plane alone, but each one took a double precision tangent and 3 more planes to normalize. Same bits over 20,000 cameras (`tools/3ds/tests/game`), about 10,200 to 2,000 cycles a loop.
  - Wii view: no change.
- Falling stars look for no collision while they wait, asked by the owner (23 Dec 2026, plan for the festival's speed), inside `#ifdef __3DS__`: `ShootingStar::exeWaitForNextShoot` (`src/Game/MapObj/ShootingStar.cpp`) turns the collision off at its first step and `ShootingStar::exePreShooting` turns it on again at its own, before the fall.
  - **Why:** between 2 falls a star is hidden and does not move, for 240 loops in the festival, yet its 12 stars searched the ground at every loop. All of them together took 76 to 197 ms in 100 loops on the Old 3DS (CIA 0.25.55).
  - Wii view: no change.
- The sound of a rail finds its place 1 step in 4, asked by the owner (23 Dec 2026, plan for the festival's speed), under `__OLD3DS__` and `hostLowMemory()`: `SoundEmitter::exePlaySound` (`src/Game/MapObj/SoundEmitter.cpp`) looks for the rail's nearest point to the camera at its first step and then at every 4th. The sound itself goes on at every step.
  - **Why:** the search walks the whole rail, up to 84 ms in 100 loops on the Old 3DS (CIA 0.25.55), and the camera moves little in 4 loops.
  - New 3DS and Wii view: no change.
- Archives go to the scene heap before the file cache is full, asked by the owner (23 Dec 2026), inside `#ifdef __3DS__`, with `hostLowMemory()`: `moveToHeapItFits` (`src/Game/System/FileLoaderThread.cpp`) counts, for every archive in the file cache, what the main thread makes from it later in the same heap.
  - **Why:** the loader works far ahead of the main thread and saw room that was already promised. With the 8 MB file cache of an Old 3DS, 14 galaxies had missions that stopped with "Out of memory" in the PC test (`tools/3ds/tests/world`), Good Egg and Honeyhive among them. All of the 119 missions that can be started load now.
  - New 3DS and Wii view: no change.
- Electric rails that stay still are drawn from the GPU's memory, asked by the owner (23 Dec 2026), inside `#ifdef __3DS__`: `ElectricRail::draw` (`src/Game/MapObj/ElectricRail.cpp`) and `ElectricRailMoving::draw` (`src/Game/MapObj/ElectricRailMoving.cpp`) make their planes for the first picture only, through the new `TDDraw::drawKeptStrips`, `startKeptStrips` and `endKeptStrips` (`include/Game/Util/DirectDraw.hpp`, `src/Game/Util/DirectDraw.cpp`). The Wii calls a display list written once there, which the port replaced with the same planes made again for every picture. The strips are in `platform/3ds/gx/kept_strips.cpp`.
  - **Why:** in Bubble Blast the rails were 14,000 vertices a picture, 37% of the work of the whole game on an Old 3DS (PC estimate). The 4 scenes with rails give the same picture as the planes made every time, pixel by pixel.
  - Wii view: no change.
- The light of the moving electric rails is in its place, found with the change above (23 Dec 2026), 3DS only code: `TDDraw::endDirectPrimitive` (`src/Game/Util/DirectDraw.cpp`) makes the coordinates of texture unit 0 after those of units 1 and 2.
  - **Why:** both read the vertex's own coordinate (`GX_TG_TEX0`), but unit 0 wrote its result over it first. The light of a rail covered 0.6 of its length, so it was not where the rail hurts. No other object uses 2 units in this way.
  - Wii view: no change.
- The places for the contacts of a ground check are made once, asked by the owner (23 Dec 2026), inside `#ifdef __3DS__`: `Binder::bind` (`src/Game/LiveActor/Binder.cpp`) uses the static `sLocalPlanes` in place of its own 32 `HitInfo`.
  - **Why:** each check first filled the 32 places, about 320 a loop by the rabbits of Gateway, and nothing reads a place before it is written: about 1% of the whole game's work there (PC estimate).
  - Wii view: no change.
- Effects nobody sees leave the decompilation, asked by the owner (24 Dec 2026): the `__OLD3DS__` blocks of the entries of 21 and 22 Dec 2026 above are gone from `JPAResource::calc` (`src/JSystem/JParticle/JPAResource.cpp`) and `JPABaseEmitter::createParticle` (`src/JSystem/JParticle/JPAEmitter.cpp`), which are the Wii's again. Only `gJPAUndrawnGroups` stays in `JPAResource.cpp`, inside `#ifdef __3DS__`, set by `ParticleCalcExecutor.cpp` as before. The linker sends `JPAEmitterManager::calc`, `JPABaseEmitter::createParticle` and two functions of `ParticleEmitterHolder` to `platform/3ds/rvl/effects.cpp` (`tools/3ds/configure.py`, "rule link").
  - **Why:** the effects the Old 3DS never draws took 240 ms in 100 loops during the ships' attack of the Star Festival. Most were still calculated whole, because the game gives almost every effect an empty callback for its particles. Now a particle gets the loop it will die in when it is born, with callbacks and children too. The effects end on the same loop as before: `tools/3ds/tests/effects` compares them with the game's own calculation, for all 3327 effects of the disc.
  - New 3DS and Wii view: no change.
- Mario's shadow in place of his reflection on glass and ice floors, asked by the owner (25 Dec 2026), inside `#ifdef __OLD3DS__` and only with `hostLowMemory()`: `MarioActor::calcViewAndEntry` (`src/Game/Player/MarioActorDraw.cpp`) turns shadow mode 2 into mode 1 after `decideShadowMode`.
  - **Why:** the reflection drew Mario's model again 3 times a picture, 120 to 280 ms in 100 loops at the Comet Observatory (CIA 0.25.61). The shadow, which every other floor has, still shows where Mario lands. The reflection in water stays.
  - New 3DS and Wii view: no change.
- The closed galaxy map is not animated, asked by the owner (25 Dec 2026), inside `#ifdef __OLD3DS__` and only with `hostLowMemory()`: `GalaxyMap::calcAnim` (`src/Game/Screen/GalaxyMap.cpp`) returns at once while the map is dead.
  - **Why:** the map and all its icons moved their panes at every loop of the Comet Observatory with nothing on the screen, about 30 ms in 100 loops. The picture on the map board is calculated by `calcAnimForCapture`.
  - New 3DS and Wii view: no change.
- The spheres of water make each point once, asked by the owner (25 Dec 2026), inside `#ifdef __3DS__`: `OceanSphere::draw` and `drawSphere` (`src/Game/Map/OceanSphere.cpp`).
  - **Why:** at Good Egg up to 7 spheres are in a picture, and they took 37% of the whole work at one place of scenario 5. Each point was made for 2 strips and again for the reflection's pass, through 2 copies. Now a sphere's points go once into the vertices the GPU reads, all passes draw them, and the list of triangles is made once for each of the 4 sizes. The reflection's texture is on unit 2, with its own coordinates.
  - The triangles, their order and their values are the same (`tools/3ds/tests/world`), plus 222 a pass that the spheres of radius above 1000 were missing: the old buffer had room for 2888 of their 3192 vertices, which left a hole near 2 opposite points.
  - Wii view: no change.
- The Old 3DS's reductions on every model, asked by the owner (25 Dec 2026): these blocks no longer ask `hostLowMemory()`. `LodCtrl::update` (simpler models sooner while behind), `Flag::movement` (flags still after 2 seconds), `MarioActor::drawSilhouette` in `MarioActorShadow.cpp` (only behind the map), `Kinopio::movement` (far Toads at rest once in 4 loops), `JPADynamicsBlock.cpp` (half the particles of steady emitters). In the port: actors clip past 300 m (`hostDebugFarClip`), draws of a few pixels are left out while behind (`native_clip.cpp`), textures decoded on the console stop at 64 pixels a side (`jut_texture.cpp`).
  - 31 Dec 2026, asked by the owner: in `JPADynamicsBlock::create` an emitter that lasts 60 frames or less (`mMaxFrame`) keeps all its particles, at any detail level.
  - **Why:** the owner wants the New 3DS to do less work too. What is off on the Old 3DS (bloom, object shadows, echo, movies, 3D particles) stays on.
  - Old 3DS and Wii view: no change.
- The Observatory's work, group 1: the same results for less, asked by the owner (26 Dec 2026), inside `#ifdef __3DS__`:
  - `J3DModel::viewCalc` and `J3DModelX::calcNrmMtx2` do not make the normals' matrices, which only GX read. `J3DJoint::recursiveCalc` saves and restores the current matrix only for a joint with a younger one or a callback. `J3DMatBlock.cpp` (`concatView`) keeps the camera x joint product within one `J3DModel::calcMaterial`.
  - `DisplayListMaker::diff` holds the scheduler once for a model, not once for a material.
  - `J3DModelData::mCallBackNum` counts the joints with a callback (`JointController`, `MR::invalidateJointCallback`), read by `LiveActor::calcAnmMtx` and `ModelManager::isPoseUnchanged` in place of a walk over the joints.
  - `SensorHitChecker::movement` takes the sensors awake once, in lists, and compares those pairs in the same order.
  - `ClippingJudge` and `ClippingActorInfo::isJudgedToClip`: 1 set of planes and 8 distances for the 8 levels, and the plane that left an object out is tried first.
  - `BezierRailPart::getLength` reads the curve once. `AudSoundInfo` keeps the kind and the switches of 64 sounds. `Mario::checkSidePress` looks for the ceiling only when the ball touches 2 triangles. `AstroMapObj::exeWait` asks its nerve and its name before the demo's name. `PowerStarList::calcAnim` returns while the list is closed.
  - **Why:** the Comet Observatory asks 6.5 million cycles a loop of the Old 3DS, which has 4.5 million.
  - Wii view: no change.
- The Observatory's work, group 2: the same results for less, asked by the owner (26 Dec 2026), inside `#ifdef __3DS__`:
  - `ModelManager::updateDL` writes the values of the material animations straight into the materials (`writeMaterialAnms`), without entering them in the tables of `J3DMaterialAnm` and removing them again. `MaterialAnmPlayerBase::mWritableAnm`, `J3DModel::calcMaterial`.
  - `XanimeCore::calcSingle` hands a joint with 1 key animation to `rvlCalcSingle` (`platform/3ds/rvl/anim_math.cpp`), which gives the same bits (`tools/3ds/tests/anim`).
  - `ActorLightCtrl::tryFindNewAreaLight` returns when the object is where it was and no area has begun or stopped to count (`gRvl3DSAreaChanges`: `AreaObj.hpp`, `LightAreaHolder.cpp`).
  - `JAISe::JAISeCategoryMgr_mixOut_` does not mix a sound left out whose track has stopped. `CubeCameraArea::init` connects only the areas with a switch, as `movement` looks at nothing else.
  - **Why:** as above.
  - Wii view: no change.
- The Observatory's work, group 3: details at half pace on the Old 3DS, asked by the owner (26 Dec 2026), inside `#ifdef __OLD3DS__` and only with `hostLowMemory()`:
  - `LayoutManager::calcAnimWithoutLocationAdjust` makes no matrices in a loop that is not drawn (`gRvl3DSSkipLayoutMtx`, `GameScene::calcAnim`). The panes still take the animations' values.
  - `ShadowController::updateProjection`: 1 in 2 projects on the plane of the last ground (`projectOnLastPlane`).
  - `TalkDirector::request` goes through the dialogue of a far character 1 time in 8. `Tico::control` asks for its 2 level sounds in turn, with a life of 2 loops. `LodCtrl::update` chooses the model 1 loop in 4, and at once when a view group or a demo changes. `SuperSpinDriver::exeEmptyWait` asks 1 loop in 16 whether the green Launch Star is unlocked. `MarioActor::drawSilhouette` casts 1 of its 2 rays a picture, in turn.
  - **Why:** as above.
  - New 3DS and Wii view: no change.
- The Wii's draw distances on every model again, asked by the owner (26 Dec 2026):
  - `LodCtrl::update` (and `mRadius3DS`): no simpler models sooner while the game runs behind. `ClippingJudge` is as it was, but `hostDebugFarClip` now gives 0 by default, so that no actor clips past 300 m or nearer than on the Wii. In the port `native_clip.cpp` no longer leaves out draws of a few pixels.
  - **Why:** these limits followed the game's speed. With a planet left out the game was faster, the limit grew, the planet came back and the game was slower: in Good Egg Galaxy planets came and went without end (CIA 0.25.71 log: the detail between 40% and 100%).
  - Wii view: no change.
- Reports on 0.26.0, both approved by the owner (31 Dec 2026), inside `#ifdef __3DS__`:
  - `src/Game/MapObj/ElectricRailMoving.cpp`, `draw`: the alpha `_CC` of TEV register C1 goes to the constant of the rail material's last stage (2). Without it the walls had no visible gap (Bubble Blast Galaxy and 4 other zones). The collision always had the gap.
  - `src/Game/Ride/TamakoroTutorial.cpp`, `control`: the remote is always upright, as no 3DS control can hold it so. Without it the lesson of Rolling Green Galaxy never ended.

## Drawing a particle straight into the vertex buffer (Dec 31 2026)

- `src/Game/Util/DirectDraw.cpp` AND `include/Game/Util/DirectDraw.hpp`, both inside `#ifdef __3DS__`: the part of `TDDraw::drawParticleTriangles` that fills in the state is its own function now, `makeParticleState`. The draw itself is the same.
  - **Why:** the rippled particles (`platform/3ds/gx/particle.cpp`) put their points right where the GPU reads them instead of going through a copy, so they only need the state.
  - Wii view: no change, both files come out identical with `__3DS__` off. Wii SHA-1 checked (31 Dec 2026).

## Bigmouth's seaweed in few draws, special draws with their own ambient (Jan 1 2027)

Approved by the owner with the 9 differences between actors on the Wii and on the 3DS.

- `src/Game/Map/WaterPlant.cpp`, `WaterPlant::drawDirect`, inside its `__3DS__` branch: 32 plants go to
  the GPU in 1 draw, and plants wholly outside the screen are left out.
  - **Why:** Bigmouth's planet has 2728 plants, a draw each. They took 21824 of a frame's 24576 vertices,
    and the draws after them, the star, coin and life counters, found no room.
- `src/Game/Player/J3DModelX.cpp`, `J3DModelX::drawIn`, inside its `__3DS__` branch: `rvlNativePacket`
  gets a third argument, true: the material keeps its own ambient colour.
  - **Why:** the Wii loads the lights first and calls the material's display list after them, the other
    way round from `DrawBufferShapeDrawer`. Deep Dark's grass planet was too bright.
- Wii view: no change, both files are the same with `__3DS__` off.

## Child particles' colour, and effects with few particles (Jan 1 2027)

Approved by the owner with the comparison of the particle effects on the Wii and on the 3DS.

- `src/JSystem/JParticle/JPAChildShape.cpp`, `JPARegistChildPrmEnv`: the 3DS runs the Wii's calculation
  too and gives the 2 colours to `JPA3DS::setTevColor`. It was an empty function.
  - **Why:** child particles with a colour of their own took the one their parent left. In 49 effects
    small bright pieces did not show or had the wrong colour: fire bubbles, the launch star's light,
    enemy launchers, Ice Mario's sparkles.
- `src/JSystem/JParticle/JPADynamicsBlock.cpp`, `JPADynamicsBlock::create`, inside its `__3DS__` branch:
  the lowered emission rate of steady emitters leaves at least 32 particles alive at a time (rate times
  life), or all of them when there are fewer.
  - **Why:** the 3DS halves the particles of steady emitters for speed. Half of a few shows: Ice Mario
    had no halo.
- Wii view: no change. `JPADynamicsBlock.cpp` does not match yet, so the SHA-1 does not cover it: its Wii object
  was compared before and after, and only the debug line numbers differ.

## Space Junk's first missions start, Kingfin's eyes shine (Jan 1 2027)

Approved by the owner with the comparison of the bosses on the Wii and on the 3DS.

- `src/Game/MapObj/SpiderCoin.cpp`, `SpiderCoin::exeWait`, new `__3DS__` branch: a coin with no web in
  the scene is removed.
  - **Why:** the coins of Tarantox's web are in every mission of Space Junk, the web only in mission 3.
    Missions 1 and 2 stopped at the entrance. The Wii reads the same missing web from low memory and
    sends the coins far away.
- `src/Game/Boss/SkeletalFishBoss.cpp`, constructor of `SkeletalFishBossHead`, new `__3DS__` branch:
  `_114` starts as true.
  - **Why:** the game only ever clears it. On the Wii the lights of the eyes show because the memory is
    not empty there. On the 3DS they never showed.
- Wii view: no change. Neither file is linked yet, so the SHA-1 does not cover them: their Wii objects were
  compared before and after, and only the debug line numbers differ.

- `src/Game/LiveActor/VolumeModelDrawer.cpp`, `VolumeModelDrawer::draw`, inside the `__3DS__` branch: the
  colour added in the light's volume is multiplied by the alpha squared.
  - **Why:** the Wii writes alpha times alpha in the frame buffer (`GX_BL_SRCALPHA`) and multiplies the
    added colour by it (`GX_BL_DSTALPHA`). The 3DS added the whole colour, so the lights of Bowser's
    third tower were white discs.
- Wii view: no change.

## The sun's flare behind an edge, the waves of the surf track's rim (Jan 1 2027)

- `src/Game/Screen/LensFlare.cpp` (`setDrawSyncToken`, `__3DS__` branch), `include/Game/MapObj/BrightObj.hpp`
  (`BRIGHT_PICTURES`, 3 on the 3DS and 2 on the Wii) and `src/Game/MapObj/BrightObj.cpp` (1 loop takes it):
  the camera and the sun of 3 pictures are kept, and the sun is looked for with those of the picture the
  depth is of (`hostGfxDepthAge`). A picture that is not drawn is not checked.
  - **Why:** the depth is 1 or 2 pictures old, as the GPU's time goes, but the camera used was always that
    of the last one. With the camera moving, the sun was looked for beside its place and the flare
    flickered behind an edge.
- `src/Game/Map/OceanRingPipeOutside.cpp`, `OceanRingPipeOutside::draw`, inside the `__3DS__` branch: the
  highlight is read twice, moved backwards and forwards, and mixed by the indirect texture's value.
  - **Why:** the Wii moves the highlight at each pixel by that texture. The PICA cannot, and the blue rim
    under Loopdeeloop's track had no waves.
- Wii view: no change. The Wii SHA-1 is the same, and the Wii objects of the 2 files it does not cover
  (`BrightObj.cpp`, `OceanRingPipeOutside.cpp`) differ in the debug line numbers only.

## Dino Piranha on the Old 3DS (Jan 2 2027)

- `src/Game/Boss/DinoPackun.cpp`, `DinoPackun::control`, inside `__OLD3DS__` and only with little memory
  (`hostLowMemory`): the first calculation of the skeleton runs 1 loop in 2.
  - **Why:** it only tells the tail where its root is, and the skeleton is calculated again for the
    drawing. It was 1/40 of the work of a loop.
- `src/Game/Boss/DinoPackunTailPart.cpp`, `DinoPackunTailPart::control`, in the same way: a piece of the
  tail in the air looks for the ground 1 loop in 2.
- Wii view: no change. Neither file is linked yet, and their Wii objects differ in the debug line
  numbers only.
