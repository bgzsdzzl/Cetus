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
| `cetus.hpp` | C++ RAII wrappers |

## RHI

```
IDevice → createSwapchain / createShader / createPipeline / createTexture / createBuffer / waitIdle
ISwapchain → beginFrame / beginPass / bindPipeline / bindTexture / setScissor / drawVertices / present
CtVertex = { x, y, r, g, b, a, u, v }   // NDC position, linear color, atlas UV
```

HLSL compiles to DXIL for D3D12 and SPIR-V for Vulkan; Metal converts SPIR-V to MSL
at shader creation. SPIR-V vertex shaders define `CETUS_VULKAN_FLIP_Y` to match D3D12's
NDC orientation.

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
table view, tree view.

## Model/view

`CtModel` exposes rows, columns, roles and headers. Indices carry an opaque `internal`
pointer for hierarchy. ListView, TableView and TreeView bind a model; `CtDelegate`
customizes displayed text and color.

## Style and application

`CtStyle` provides dark/light palettes, color roles, padding/spacing/radius and font
size; set globally on `CtApplication` or per widget. `CtApplication::exec()` runs the
event loop, invoking a frame callback and firing timers (`CT_SIGNAL_TIMEOUT`).
