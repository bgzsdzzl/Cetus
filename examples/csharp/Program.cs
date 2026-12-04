using Cetus;

CetusLibrary.Initialize();

using var window = new Window(1280, 720, "Cetus - C#");
using var instance = new Instance(Backend.Auto);
Console.WriteLine($"Cetus backend: {instance.BackendName}");

string shaderDir = args.Length > 0 ? args[0] : "build/generated/shaders";
var (format, vsPath, fsPath) = instance.Backend switch
{
    Backend.D3D12 => (ShaderFormat.Dxil, Path.Combine(shaderDir, "triangle_vs.dxil"), Path.Combine(shaderDir, "triangle_fs.dxil")),
    _ => (ShaderFormat.Spv, Path.Combine(shaderDir, "triangle_vs.spv"), Path.Combine(shaderDir, "triangle_fs.spv")),
};

byte[] vs = File.ReadAllBytes(vsPath);
byte[] fs = File.ReadAllBytes(fsPath);

using var device = new Device(instance);
using var shader = new Shader(device, vs, fs, format);
using var swapchain = new Swapchain(device, window);
using var pipeline = new Pipeline(device, swapchain, shader);

Vertex[] triangle =
[
    new Vertex { X = 0.0f, Y = -0.55f, R = 1.0f, G = 0.25f, B = 0.20f, A = 1.0f, U = 0, V = 0 },
    new Vertex { X = 0.55f, Y = 0.45f, R = 0.20f, G = 1.0f, B = 0.35f, A = 1.0f, U = 0, V = 0 },
    new Vertex { X = -0.55f, Y = 0.45f, R = 0.20f, G = 0.45f, B = 1.0f, A = 1.0f, U = 0, V = 0 },
];

while (!window.ShouldClose)
{
    window.PollEvents();
    swapchain.Begin();
    swapchain.Pass(0.04f, 0.06f, 0.10f, 1.0f);
    swapchain.Bind(pipeline);
    swapchain.DrawVertices(pipeline, triangle);
    swapchain.EndPass();
    swapchain.Present(true);
}

CetusLibrary.Shutdown();
