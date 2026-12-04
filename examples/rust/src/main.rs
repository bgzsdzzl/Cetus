use cetus::{initialize, shutdown, Backend, Device, Instance, Pipeline, Shader, ShaderFormat, Swapchain, Vertex, Window};
use std::fs;
use std::path::PathBuf;

fn main() -> Result<(), Box<dyn std::error::Error>> {
    initialize()?;

    let window = Window::new(1280, 720, "Cetus - Rust")?;
    let instance = Instance::new(Backend::Auto)?;
    println!("Cetus backend: {}", instance.name());

    let args: Vec<String> = std::env::args().collect();
    let shader_dir = PathBuf::from(args.get(1).cloned().unwrap_or_else(|| "build/generated/shaders".into()));
    let (format, vs_path, fs_path) = match instance.backend() {
        Backend::D3D12 => (
            ShaderFormat::Dxil,
            shader_dir.join("triangle_vs.dxil"),
            shader_dir.join("triangle_fs.dxil"),
        ),
        _ => (
            ShaderFormat::Spv,
            shader_dir.join("triangle_vs.spv"),
            shader_dir.join("triangle_fs.spv"),
        ),
    };
    let vs = fs::read(vs_path)?;
    let fs = fs::read(fs_path)?;

    let device = Device::new(&instance)?;
    let shader = Shader::new(&device, &vs, &fs, format)?;
    let swapchain = Swapchain::new(&device, &window)?;
    let pipeline = Pipeline::new(&device, &swapchain, &shader)?;

    let triangle = [
        Vertex { x: 0.0, y: -0.55, r: 1.0, g: 0.25, b: 0.20, a: 1.0, u: 0.0, v: 0.0 },
        Vertex { x: 0.55, y: 0.45, r: 0.20, g: 1.0, b: 0.35, a: 1.0, u: 0.0, v: 0.0 },
        Vertex { x: -0.55, y: 0.45, r: 0.20, g: 0.45, b: 1.0, a: 1.0, u: 0.0, v: 0.0 },
    ];
    while !window.should_close() {
        window.poll();
        swapchain.begin()?;
        swapchain.pass(0.04, 0.06, 0.10, 1.0)?;
        swapchain.bind(&pipeline);
        swapchain.draw_vertices(&pipeline, &triangle)?;
        swapchain.end_pass();
        swapchain.present(true)?;
    }

    shutdown();
    Ok(())
}
