#include <cetus/cetus.hpp>
#include <cetus/shader_paths.h>

#include <filesystem>
#include <fstream>
#include <iostream>
#include <vector>

namespace {
std::vector<char> readFile(const char* path) {
    std::ifstream file(std::filesystem::path(path), std::ios::binary | std::ios::ate);
    if (!file) throw std::runtime_error("shader file not found");
    const auto size = file.tellg();
    file.seekg(0);
    std::vector<char> data(static_cast<size_t>(size));
    file.read(data.data(), size);
    return data;
}
} // namespace

int main(int argc, char** argv) {
    try {
        if (ct_initialize() != CT_OK) throw std::runtime_error(ct_last_error());

        CtBackend backend = CT_BACKEND_AUTO;
        if (argc > 1) {
            const std::string requested = argv[1];
            if (requested == "vulkan") backend = CT_BACKEND_VULKAN;
            else if (requested == "d3d12") backend = CT_BACKEND_D3D12;
            else if (requested == "metal") backend = CT_BACKEND_METAL;
        }

        ct::Window window(1280, 720, "Cetus - RHI Triangle");
        ct::Instance instance(backend);
        std::cout << "Cetus backend: " << instance.backendName() << "\n";

        CtShaderFormat format = CT_SHADER_SPV;
        const char *vsPath = CETUS_TRIANGLE_VS_SPV_A, *fsPath = CETUS_TRIANGLE_FS_SPV_A;
        if (instance.backend() == CT_BACKEND_D3D12) {
            format = CT_SHADER_DXIL;
            vsPath = CETUS_TRIANGLE_VS_DXIL_A;
            fsPath = CETUS_TRIANGLE_FS_DXIL_A;
        }

        std::vector<char> vs = readFile(vsPath);
        std::vector<char> fs = readFile(fsPath);

        ct::Device device(instance);
        ct::Shader shader(device, vs.data(), vs.size(), fs.data(), fs.size(), format);
        ct::Swapchain swapchain(device, window);
        ct::Pipeline pipeline(device, swapchain, shader);

        const CtVertex triangle[3] = {
            {  0.00f, -0.55f, 1.00f, 0.25f, 0.20f, 1.0f, 0.0f, 0.0f },
            {  0.55f,  0.45f, 0.20f, 1.00f, 0.35f, 1.0f, 0.0f, 0.0f },
            { -0.55f,  0.45f, 0.20f, 0.45f, 1.00f, 1.0f, 0.0f, 0.0f },
        };

        std::cout << "Rendering. Close the window to exit.\n";
        while (!window.shouldClose()) {
            window.poll();
            swapchain.begin();
            swapchain.pass(0.04f, 0.06f, 0.10f, 1.0f);
            ct::bindPipeline(swapchain, pipeline);
            ct_draw_vertices(swapchain.handle(), pipeline.handle(), triangle, 3);
            swapchain.endPass();
            swapchain.present(true);
        }

        ct_shutdown();
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Cetus error: " << e.what() << "\n";
        return 1;
    }
}
