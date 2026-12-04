# Platform notes

| Platform | Window layer | RHI backend |
|---|---|---|
| Windows | Win32 | D3D12 (feature level 12.1) or Vulkan |
| Linux (X11) | Xlib | Vulkan (Xlib surface) |
| Linux (Wayland) | wayland-client + xdg-shell | Vulkan (Wayland surface) |
| macOS | Cocoa | Metal (SPIRV-Cross generated MSL) |

## Shader pipeline

`shaders/triangle.hlsl` and `shaders/textured.hlsl` are compiled by DXC:

- DXIL (`vs_6_0` / `ps_6_0`) for D3D12
- SPIR-V (`-spirv`, target `vulkan1.2`, entry point `main`) for Vulkan and Metal

CMake installs the compiled shaders under `share/cetus/shaders` and generates
`cetus/shader_paths.h` for consumers.

## Third-party components

- volk — Vulkan function loading
- SPIRV-Cross — SPIR-V to MSL for Metal
- stb_truetype — fallback TrueType rasterizer
- FreeType — multi-format font loading (TTF, OTF/CFF, TTC, WOFF, WOFF2), bundled
  under `third_party/freetype`; its license texts are installed under
  `share/licenses/cetus/freetype`

All are vendored under `third_party/` and need no external runtime beyond the OS
graphics libraries.
