# Cetus 3.0.0

Cetus 3.0 is a large, production-oriented release. Cetus remains a **cross-platform, RHI-first UI library**: C++20 core, stable **C ABI**, C++ RAII (`ct::` + `cetus::easy`), **Rust** and **C#** bindings over the same `ct_*` entry points, no designer/DSL. License **LGPL-3.0-or-later** + **Cetus Static Linking Exception** + complete third-party attribution (incl. **FreeType 2.13.3 FTL**).

## What "3.0" means
Major release: big feature + hardening jump on a stable C ABI (additive `ct_*`; nothing removed this cycle). Version aligned across CMake `CETUS_VERSION`, `ct_version`/`ct_version_string`, Cargo, NuGet, `find_package(cetus 3.0)`.

## Rendering foundation (RHI is a base, not the headline)
- **4 backends**, one `IDevice`/`ISwapchain`/`IRenderTarget`: **Vulkan** (volk), **D3D12 12.1**, **Metal** (MSL via SPIRV-Cross), **OpenGL 4.6/3.3** (supplementary). HLSL→**DXIL**/**SPIR-V** via **DXC**.
- **`CT_BACKEND_AUTO` order (actual `rhi_factory`): D3D12 → Metal → Vulkan**; OpenGL supplementary. (Pre-3.0 notes said "Vulkan preferred"; 3.0 documents real order.)
- Offscreen **`CtRenderTarget`** (+depth, `read_pixels`, sync), **post-process** (`ct_post_process`, `ct_post_process_builtin` grayscale/invert/sepia/tonemap), **3D** (`CtCamera`/`CtMesh`/`CtVertex3D`, indexed, depth-tested, `mesh3d`), **`CtFrameGraph`**, **`CtPipelineCache`**.
- **Platforms**: Win32, X11, Wayland (xdg-shell + xdg-decoration), Cocoa; frameless + fullscreen.

## Easy mode (RHI not forced)
- Header-only **`cetus::easy::run(title,w,h,onReady,onFrame,backend)`**: hides window/instance/device/swapchain/textured-pipeline/UI/SDF-font/event-loop/animation clock; raw `Ct*` + `ct::` reachable; RHI underneath.

## Retained UI
- Object tree, signals/slots, properties, **meta-object reflection**; HBox/VBox + flex; hit-tested events; scissor; dark/light; **SDF text atlas** (FreeType + stb_truetype; TTF/OTF/TTC/WOFF/WOFF2; UTF-8; wrapping/alignment); app framework (event loop, timers, clipboard).
- **17 widgets** + model/view; **`CtAnimation`** (16 easings incl. closed-form damped spring + stateful **`CtSpring`**; loop/pingpong; `ct_animation_update_all`; widget conveniences); **custom render `ct_widget_set_render` + `CtVertexSink`**; **hot zones** `ct_widget_set_hit_area*` / `ct_widget_contains` / `ct_widget_hit_test`.

## Shaped / 2D / effects
- **`CtShape`** non-rectangular; **`CtCanvas`** immediate-mode 2D; **`CtParticleSystem`**; **`CtImage`** (RGBA + PPM/PAM/BMP).

## Correctness + industrial hardening
- No C++ exception escapes `extern "C"` for new modules; `noexcept` + `nothrow` + `try/catch`; null-safe; **no padding / no placeholder / no fake APIs**; clean `CETUS_WERROR`.
- Fixed **FreeType SDF padding** (glyph **bottom truncation** + unsharpness) matching stb_truetype `kPadding`; **`CETUS_SDF_SMOOTHING`**; sharper SDF; correct glyph metrics.
- `CETUS_WERROR`; own-target warnings cleaned (C4099/C4996/C4312); Win32 `opengl32`.
- **`cetus.dll` (MSVC Release) ~1.10 MiB**, produced by **real** features.

## New foundational modules (C++20, C ABI, exception-safe)
- **`CtJson`** (parse/serialize/`\u`/round-trip), **`CtCsv`**, **`CtMarkdown`**, **`CtRichText`**, **`CtStringUtil`**, **`CtPath`**, **`CtGlob`**, **`CtRegex`** (`std::regex`), **`CtSemver`** 2.0.0
- **`CtColor`** (HSL/HSV/linear/hex/rgb/rgba/luminance/contrast/mix), **`CtTheme`** (dark/light + roles + metrics + apply)
- **`CtUndo`**, **`CtKeybind`**, **`CtClock`/`CtStopwatch`**, **`CtRandom`** xoshiro256**, **`CtSpring`**

## Bindings + packaging + licensing
- **Rust** + **C#**; CMake package, pkg-config, NuGet; **shaders** + **licenses** installed; `ct::`; **LGPL-3.0-or-later** + **Cetus Static Linking Exception** + **FreeType** + third-party NOTICE.

## Verification
`ctest -C Release` **19/19** (MSVC 2026, `CETUS_WERROR=ON`); Release + Debug; pre-existing C ABI symbols unchanged; `cetus.dll` **1,154,560 bytes**.

## Release mechanics
Not created by calling the Releases API. Push tag **`v3.0.0`** to trigger CI; CI builds clean, tests, packages, checks `CETUS_VERSION`==tag, creates the GitHub Release. Git ops require **bgzsdzzl** + GitHub privacy email + **GPG**.

---
# Cetus 0.2.0

Cetus is a production/public, Qt-like, cross-platform UI + RHI library with a stable C ABI and first-class C++, Rust and C# bindings. It is a pure runtime library: no designer, no `.ui` files, no declarative authoring DSL. `CT_BACKEND_AUTO` still prefers **Vulkan**, **D3D12 feature level 12.1**, **Metal**; OpenGL is supplementary and never replaces those paths.

## Highlights

### Rendering / RHI

- **OpenGL backend** `CT_BACKEND_OPENGL`, optional WGL/GLX/EGL, **OpenGL 4.6 and 3.3**, `CT_OPENGL_AUTO` (4.6 → 3.3 fallback), `CT_OPENGL_33`, `CT_OPENGL_46`, `ct_instance_create_with_opengl_version`, `ct_opengl_version`, `ct_device_opengl_version`.
- **Render-to-texture** `CtRenderTarget` / `CtRenderTargetTexture`; `begin/end`, `draw`, `draw_vertices`, `draw_vertices3d`, `bind_pipeline`, `bind_texture`, `get_size`, `ct_render_target_read_pixels`, `ct_render_target_create_with_depth`, depth buffer, `ct_pipeline_create_for_target`.
- **Fullscreen post-processing** `ct_post_process`, `ct_post_process_builtin`, `ct_end_post_process`, grayscale / invert / sepia / tonemap, plus bundled `mesh3d` and `post_*` shaders as DXIL + SPIR-V + GLSL.
- **3D pipeline** `CtVertex3D`, `CtCamera` (perspective / look-at), `CtMesh`, indices, `ct_mesh_draw_indexed`, depth testing, `CtRenderTarget` + `CtViewport3D` embedding.
- Vulkan SPIR-V (`vulkan1.2`, `CETUS_VULKAN_FLIP_Y`), D3D12 DXIL **12.1** (no DX12.2+), Metal MSL via SPIRV-Cross, DXC-generated shaders; D3D12 render target synchronization, Vulkan image layouts, readback.

### UI / controls

- Borderless custom-drawn windows `CT_WINDOW_FRAMELESS`, `CT_WINDOW_FULLSCREEN`, `ct_window_create_with_flags`, `ct_window_set_frameless`, `ct_window_set_fullscreen`, fullscreen restore, Win32 `WS_POPUP`, X11 `_MOTIF_WM_HINTS` + `_NET_WM_STATE_FULLSCREEN`, Wayland `xdg-decoration-unstable-v1` + `xdg_toplevel_set_fullscreen`, Cocoa borderless + native fullscreen.
- Raw `CtWindow` + own `CtPipeline` can be used without `CtUiContext`.
- `CT_WIDGET_VIEWPORT_3D`, `CtRenderTarget` texture embedding.
- `Splitter` dragging, layout update, `ct_splitter_set_position`, `ct_splitter_position`, value-changed.
- `CT_WIDGET_TEXTBOX`, `CT_WIDGET_TEXTAREA`, readOnly, placeholder, maxLength, password, cursor, selection, select-all, `CtApplication` clipboard copy/cut/paste, `CT_SIGNAL_TEXT_CHANGED`.
- `CT_WIDGET_SPLITTER`, `CT_WIDGET_TAB_WIDGET`, `CT_WIDGET_LABEL`, `CT_WIDGET_PUSH_BUTTON`, `CT_WIDGET_RADIO_BUTTON`, `CT_WIDGET_COMBO`, `CT_WIDGET_LIST_VIEW`, `CT_WIDGET_TABLE_VIEW`, `CT_WIDGET_TREE_VIEW`, scroll, slider, progress, HBox/VBox flex, model/view delegates, styles, signals/properties/meta.
- `CtStyle`, `CtMeta`, `CtObject`, `CtApplication`, `CtModel`, `CtDelegate`, `CtRenderTarget`, `CtCamera`, `CtMesh`, font APIs.
- C# `CtRenderTarget`, `Vertex3D`, `WindowFlags`, `OpenGLVersion`, `PostProcessEffect`; Rust raw FFI `CtRenderTarget`, `CtVertex3D`, `CtCamera`, `CtMesh`, `CT_OPENGL_*`, `CT_WINDOW_*`.

### Fonts

- Bundled FreeType 2.13.3, TTF/OTF/TTC/WOFF/WOFF2, SDF font atlas, stb_truetype fallback, **dynamic Unicode UTF-8 glyph atlas**, on-demand FreeType/stb glyph rendering, cache, `?`, wrap, newline, align, multiline.

### Platforms / packaging

- Win32, X11, Wayland (`xdg-shell`, `xdg-decoration`), Cocoa, optional Metal; single shared `libcetus` C ABI.
- LGPL-3.0-or-later + Cetus Static Linking Exception v2, unmodified GPL-3.0 + LGPL-3.0 texts, CLA, FreeType licenses.
- CMake `find_package(cetus)` / `cetus::cetus`, pkg-config, installed shaders, NuGet `Cetus.Bindings`, Rust `cetus`, C/C++ samples.
- Tag-triggered Release workflow builds + tests, installs, packages, publishes GitHub Release.

## Verification

- Windows MSVC + D3D12 + OpenGL 3.3/4.6: **13/13**
- Linux Vulkan + OpenGL 3.3/4.6 under Xvfb + llvmpipe: **13/13**
- `cargo check`, `dotnet build`, CMake builds, shader compilation, consumer tests
- Git SHA-256 + GPG-signed commits/tag

## Known limits

- macOS/Metal/Cocoa code is present but this release's CI does not build a macOS artifact; it has not been verified on this Windows host.
- Metal `CtRenderTarget` returns `CT_ERR_NOT_SUPPORTED`.
- OpenGL requires a context capable of 3.3 core; 4.6 is preferred, not required.
- OpenGL shader input uses GLSL; HLSL -> DXIL/SPIR-V remains the primary public shader path.
- `ct_render_target_read_pixels` returns tightly packed RGBA8 rows in backend output order; color-format conversion is not applied.
