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
