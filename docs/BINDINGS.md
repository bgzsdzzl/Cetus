# Bindings

All bindings call the same C ABI. No code generation or reflection tooling is required.

## C++

```cpp
#include <cetus/cetus.hpp>
#include <cetus/ui.h>

ct::Window window(1280, 720, "Cetus");
ct::Instance instance(CT_BACKEND_AUTO);
ct::Device device(instance);
ct::Swapchain swapchain(device, window);
```

## Rust

```toml
[dependencies]
cetus = { git = "...", version = "0.1" }
```

```rust
use cetus::{initialize, Application, Instance, Backend, Style, StyleTheme};

initialize()?;
let app = Application::new(&args, "Cetus")?;
app.set_style(&Style::new(StyleTheme::Dark));
let instance = Instance::new(Backend::Auto)?;
```

Set `CETUS_PREFIX` to the install prefix so `build.rs` can find the native library.

## C#

```xml
<PackageReference Include="Cetus.Bindings" Version="0.1.1" />
```

```csharp
using Cetus;

CetusLibrary.Initialize();
using var app = new Application("Cetus");
using var instance = new Instance(Backend.Auto);
```

The NuGet package carries the native library under `runtimes/<rid>/native/`.
