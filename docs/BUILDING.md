# Building & installing

## Requirements

- CMake 3.25+, Ninja or another generator
- C++20 compiler (MSVC / GCC / Clang)
- Vulkan SDK (for `dxc`, headers and volk is bundled)
- Linux: X11 and wayland-client development files

## Build

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=<prefix>
cmake --build build
ctest --test-dir build --output-on-failure
cmake --install build
```

CMake options: `CETUS_BUILD_SHARED`, `CETUS_BUILD_VULKAN`, `CETUS_BUILD_D3D12`,
`CETUS_BUILD_METAL`, `CETUS_BUILD_EXAMPLES`, `CETUS_BUILD_BINDINGS`, `CETUS_BUILD_TESTS`.

## Consume from CMake

```cmake
find_package(cetus 0.1 REQUIRED CONFIG)
target_link_libraries(app PRIVATE cetus::cetus)
```

The imported target propagates include paths, Windows DLL-import definitions and
`CETUS_SHADER_DIR_A` (the installed shader directory). Add `<prefix>/bin` to PATH
on Windows or `<prefix>/lib` to `LD_LIBRARY_PATH` on Linux at runtime.

Both Debug and Release can be installed into the same prefix.

## pkg-config

```bash
export PKG_CONFIG_PATH=<prefix>/lib/pkgconfig
gcc app.c $(pkg-config --cflags --libs cetus) -o app
```

## Language packages

- Rust: `cargo build` with `CETUS_PREFIX=<prefix>` (or `CETUS_LIBRARY_PATH`, or pkg-config).
- C#: `dotnet pack bindings/csharp/Cetus.Bindings.csproj -c Release -o nupkg -p:CETUS_PREFIX=<prefix>`,
  then reference `Cetus.Bindings` from that local source.

## WSL/Linux verification helper

`tools/wsl_verify.sh` installs dependencies, builds, runs `ctest`, runs the UI demo
through Xvfb, and runs it through Weston headless for Wayland.
