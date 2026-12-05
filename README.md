<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="assets/cetus-logo-dark.svg">
    <source media="(prefers-color-scheme: light)" srcset="assets/cetus-logo-light.svg">
    <img src="assets/cetus-logo-light.svg" alt="Cetus" width="520">
  </picture>
</p>

<p align="center">
  <strong>A cross-platform, RHI-first UI library.</strong>
</p>

<p align="center">
  C++20 core · stable C ABI · Rust and C# bindings<br>
  Vulkan · Direct3D 12 · Metal
</p>

---

Cetus is a production-oriented UI library for applications that need direct
control over rendering. A single shared library provides the RHI abstraction,
windowing on four platforms, a retained-mode widget tree, layout, event
dispatch, SDF text rendering and model/view components.

```c
CtInstance instance;
CtWindowDesc desc = { 1280, 720, "Hello" };
CtWindow window;
ct_window_create(&desc, &window);
ct_instance_create(CT_BACKEND_AUTO, &instance);
/* device, swapchain, pipeline, UI ... */
while (!ct_window_should_close(window)) {
    ct_window_poll_events(window);
    /* render */
}
ct_instance_destroy(instance);
ct_window_destroy(window);
```

### Features

- **Four RHI backends** — Vulkan (volk), D3D12 at feature level 12.1, Metal,
  and supplementary OpenGL 4.6/3.3; HLSL compiled to DXIL and SPIR-V with DXC,
  SPIRV-Cross for MSL.
- **Four platforms** — Win32, X11, Wayland (xdg-shell) and Cocoa.
- **One ABI, three languages** — C and C++ headers, a safe Rust crate and a
  C# NuGet package all call the same `ct_*` entry points.
- **Complete UI stack** — object tree with signals, slots and properties;
  HBox/VBox layout with flex; hit-tested event dispatch; scissor clipping;
  dark/light styles; SDF font atlas with wrapping and alignment.
- **Widgets** — panel, label, push button, radio button, checkbox, slider,
  text box, progress bar, combo box, tab widget, splitter, scroll container,
  list view, table view and tree view with models and delegates.
- **Application framework** — event loop, timers, clipboard and runtime
  meta-object reflection.
- **Fonts** — TTF, OTF (CFF and TrueType outlines), TTC, WOFF and WOFF2 via
  bundled FreeType, with SDF atlas generation and a stb_truetype fallback.
- **Packaging** — CMake package, pkg-config, NuGet, CI and dual-config install.

### Get started

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=<prefix>
cmake --build build
ctest --test-dir build --output-on-failure
cmake --install build
```

```cmake
find_package(cetus 0.1 REQUIRED CONFIG)
target_link_libraries(app PRIVATE cetus::cetus)
```

See [examples/](examples/) for runnable C, C++, Rust, C# and external-consumer
programs.

### Documentation

- [Building & installing](docs/BUILDING.md)
- [API overview](docs/API.md)
- [Platform notes](docs/PLATFORMS.md)
- [Bindings](docs/BINDINGS.md)
- [Changelog](CHANGELOG.md)

### Design principles

Everything is runtime C ABI — C, C++, Rust and C# call the same `ct_*` functions.
No designer, `.ui` file or declarative DSL is required. Abstractions and code
generators are fine; non-code UI authoring is deliberately out of scope.

### License

LGPL-3.0-or-later. `LICENSE` and `COPYING.LESSER` contain the unmodified GPL-3.0
and LGPL-3.0 texts; `NOTICE` carries the Cetus Static Linking Exception, the
disclaimer and third-party attributions.
