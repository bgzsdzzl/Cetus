using Cetus;

CetusLibrary.Initialize();
using var instance = new Instance(Backend.Auto);
Console.WriteLine($"C# NuGet consumer OK: {instance.BackendName}");
CetusLibrary.Shutdown();
