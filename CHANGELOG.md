# Changelog

## 0.1.1

- License changed from MIT to LGPL-3.0-or-later: unmodified GPL-3.0 in LICENSE, unmodified LGPL-3.0 in COPYING.LESSER, Cetus Static Linking Exception (v2, broad static-linking freedom) in NOTICE

- Installable CMake package (Debug + Release), pkg-config file, relocatable shader paths
- Self-contained Rust crate discovery (`CETUS_PREFIX` / pkg-config) and NuGet package with native runtime
- CI workflow for Windows and Linux with external-consumer verification
- QObject-style object model: parent-owned object tree, signals/slots, property table
- All widgets are `CtObject`; signals emitted on clicks, value/text/index changes and resize
- `CtApplication`: event loop (`exec`), frame callback, timers (`CT_SIGNAL_TIMEOUT`), clipboard
- Model/View: `CtModel` (roles, multi-column headers, insert/remove rows) and `CtWidget` ListView/TableView with selection
- `CtDelegate` for custom cell display text/color
- Runtime meta-object system: class registry, property/signal reflection, string-based invoke
- Style system: dark/light palettes, color roles, metrics, application/widget style override
- Hierarchical model (parent indices, append child, expand/collapse) and TreeView widget
- Additional controls: Label, PushButton, RadioButton, TabWidget, Splitter
- Font loading via bundled FreeType: TTF, OTF (CFF/TrueType), TTC, WOFF, WOFF2; stb_truetype fallback; SDF atlas
- Product-style documentation split into `docs/`; clean repository root; brand logo in `assets/`

## 0.1.0

- C++17/20 core with stable C ABI (`cetus.h`), C++ RAII wrappers (`cetus.hpp`)
- RHI abstraction with Vulkan (volk), D3D12 (feature level 12.1) and Metal backends
- HLSL → DXIL / SPIR-V compiled by DXC; Metal converts SPIR-V to MSL via SPIRV-Cross
- Win32 / X11 / Wayland (xdg-shell) / Cocoa window layers with event queues
- Resources: textures, buffers; queue synchronization (`waitIdle`); scissor clipping
- Retained-mode UI: widget tree, HBox/VBox layout, event dispatch, hit testing
- Controls: panel, slider, textbox, scroll container, checkbox, progress bar, combo box
- SDF font atlas (stb_truetype) with wrapping, alignment and multiline text
- Rust and C# bindings; installable CMake package and pkg-config file
