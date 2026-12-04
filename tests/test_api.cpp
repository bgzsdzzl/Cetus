#include <cetus/cetus.h>
#include <cstdio>

int main() {
    if (ct_initialize() != CT_OK) {
        std::fprintf(stderr, "ct_initialize failed: %s\n", ct_last_error());
        return 1;
    }
    if (ct_version() == 0 || ct_version_string() == nullptr) {
        std::fprintf(stderr, "invalid version info\n");
        return 1;
    }

    CtInstance instance = nullptr;
    CtResult r = ct_instance_create(CT_BACKEND_AUTO, &instance);
    if (r != CT_OK) {
        std::fprintf(stderr, "ct_instance_create failed: %s\n", ct_last_error());
        return 1;
    }
    std::printf("Cetus %s | backend: %s\n", ct_version_string(), ct_instance_backend_name(instance));

    CtDevice device = nullptr;
    if (ct_device_create(instance, &device) == CT_OK) {
        CtBuffer buffer = nullptr;
        const float data[4] = { 1.0f, 2.0f, 3.0f, 4.0f };
        if (ct_buffer_create(device, sizeof(data), data, &buffer) == CT_OK) {
            if (ct_buffer_size(buffer) != sizeof(data)) return 1;
            const float updated[2] = { 9.0f, 8.0f };
            if (ct_buffer_update(buffer, 0, updated, sizeof(updated)) != CT_OK) return 1;
            ct_buffer_destroy(buffer);
        } else {
            std::fprintf(stderr, "ct_buffer_create failed: %s\n", ct_last_error());
            return 1;
        }
        ct_device_wait_idle(device);
        ct_device_destroy(device);
    }

    ct_instance_destroy(instance);
    ct_shutdown();
    return 0;
}
