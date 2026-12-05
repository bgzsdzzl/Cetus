# API overview

All public headers are in `include/cetus/`. Everything is a C function; C++ helpers
are header-only.

| Header | Purpose |
|---|---|
| `cetus.h` | Core types, instance, window, device, swapchain, shader, pipeline, texture, buffer, draw |
| `object.h` | `CtObject` tree, signals/slots, properties |
| `application.h` | `CtApplication`, event loop, timers, clipboard |
| `model.h` | `CtModel`, hierarchical indices, `CtDelegate` |
| `ui.h` | Widget creation, layout, events, controls |
| `style.h` | Color roles, palette and metrics |
| `meta.h` | Runtime class/property/signal reflection |
| `font.h` | Font loading (`ct_font_load`, `ct_font_supports`) |
| `render3d.h` | `CtCamera`, `CtMesh`, `CtVertex3D` and software projection helper |
| `animation.h` | `CtAnimation` tween engine + `CtEasing` curves; drive any float, `ct_animation_update_all` from frame callback |
| `cetus.hpp` | C++ RAII wrappers |

## Custom-drawn windows

A `CtWindow` can be used without `CtUiContext`. Create a borderless custom-drawn window and use raw RHI calls (`ct_begin_render_pass`, `ct_draw_vertices`, `ct_end_render_pass`, `ct_end_frame`); `ct_ui_render` is optional.

```c
CtWindowDesc desc = { 1280, 720, "Custom" };
CtWindow window = NULL;
ct_window_create_with_flags(&desc,
    CT_WINDOW_FRAMELESS | CT_WINDOW_FULLSCREEN, &window);
/* draw yourself ... */
ct_window_set_fullscreen(window, 0);
ct_window_set_frameless(window, 0);
```

Flags: `CT_WINDOW_DEFAULT`, `CT_WINDOW_FRAMELESS`, `CT_WINDOW_FULLSCREEN`.
Runtime: `ct_window_set_frameless` / `ct_window_frameless`,
`ct_window_set_fullscreen` / `ct_window_fullscreen`.
C++ `ct::Window(..., flags)`, C# `WindowFlags`, Rust `CT_WINDOW_*` expose the same API.

On Wayland, borderless mode uses `xdg-decoration-unstable-v1` when the compositor provides it; fullscreen uses `xdg_toplevel_set_fullscreen`.

## Post-processing

`ct_post_process(swapchain, pipeline, source)` draws a fullscreen triangle inside
an active render pass. `pipeline` uses your post-processing shader; `source` is a
`CtTexture`. The shader samples `Texture2D<float4>` at `t0` and `SamplerState` at `s0`.
The helper binds the pipeline and source texture.

For complete offscreen post-processing, create a `CtRenderTarget`. Render into it, then post-process from `ct_render_target_texture`:

```c
ct_begin_frame(swapchain);
ct_render_target_create(device, swapchain, w, h, &target);
ct_render_target_begin(target, 0, 0, 0, 1);
ct_render_target_draw_vertices(target, scenePipeline, vertices, count);
ct_render_target_end(target);

ct_begin_render_pass(swapchain, 0, 0, 0, 1);
ct_post_process(swapchain, postPipeline, ct_render_target_texture(target));
ct_end_render_pass(swapchain);
ct_end_frame(swapchain, 1);
ct_end_post_process(swapchain);
ct_render_target_destroy(target);
```

Depth-enabled render targets are available via `ct_render_target_create_with_depth`,
and 3D pipelines via `ct_pipeline_create_for_target(device, target, shader, use3D, depthTest, ...)`.
Use `CtCamera`, `CtMesh`, `CtVertex3D`, `ct_mesh_set_indices` and
`ct_mesh_draw_indexed` with the compiled `shaders/mesh3d.hlsl` to draw indexed
geometry with depth into a `CtRenderTarget`. The CPU projects vertices into
clip/NDC including z, so no constant buffer is required.

`CtRenderTarget` provides render-to-texture, `CtRenderTargetTexture`, `begin`/`end`,
`bindPipeline`, `bindTexture`, `draw`, `drawVertices`, `getSize`, layout transitions
and synchronization on Vulkan and D3D12. `ct_pipeline_create` may be reused for an
offscreen target. Metal currently returns `CT_ERR_NOT_SUPPORTED` for `CtRenderTarget`.

## RHI

```
IDevice → createSwapchain / createShader / createPipeline / createTexture / createBuffer / waitIdle
ISwapchain → beginFrame / beginPass / bindPipeline / bindTexture / setScissor / drawVertices / present
CtVertex = { x, y, r, g, b, a, u, v }   // NDC position, linear color, atlas UV
```

HLSL compiles to DXIL for D3D12 and SPIR-V for Vulkan; Metal converts SPIR-V to MSL
at shader creation. SPIR-V vertex shaders define `CETUS_VULKAN_FLIP_Y` to match D3D12's
NDC orientation.

OpenGL is available as a **supplementary** backend (`CT_BACKEND_OPENGL`) when EGL
(Linux) or WGL (Windows) is present. It uses plain GLSL companion shaders under
`shaders/opengl/` and never changes the Vulkan/D3D12/Metal paths. `CT_BACKEND_AUTO`
still prefers the modern APIs.

Two OpenGL context versions are supported side by side: `CT_OPENGL_33` (old GL)
and `CT_OPENGL_46` (new GL). `ct_instance_create_with_opengl_version` requests one;
`CT_OPENGL_AUTO` tries 4.6 then falls back to 3.3. Query the actual context with
`ct_opengl_version(instance)` or `ct_device_opengl_version(device)`. The 3.3 GLSL
shader set runs on both versions.

## Object model

Every widget, model, delegate and timer is a `CtObject`:

- parent owns children; destroying a parent destroys the subtree
- `ct_object_connect(sender, signal, slot, user)` / `ct_object_emit`
- `ct_object_set_property` / `ct_object_property`
- `ct_object_set_class` / `ct_object_meta` for runtime reflection

## UI

`CtUiContext` owns a root widget. Layout modes: none, HBox, VBox, with flex weights,
padding and spacing. Events (mouse, wheel, keyboard, text input, resize, close) are
dispatched with hit testing and hover/pressed state. Rectangles and glyphs share one
vertex buffer; UV `(0,0)` marks untextured rectangles.

Widget types: panel, slider, textbox, scroll, checkbox, progress, combo, list view,
table view, tree view, splitter.

## Model/view

`CtModel` exposes rows, columns, roles and headers. Indices carry an opaque `internal`
pointer for hierarchy. ListView, TableView and TreeView bind a model; `CtDelegate`
customizes displayed text and color.

## Style and application

`CtStyle` provides dark/light palettes, color roles, padding/spacing/radius and font
size; set globally on `CtApplication` or per widget. `CtApplication::exec()` runs the
event loop, invoking a frame callback and firing timers (`CT_SIGNAL_TIMEOUT`).
