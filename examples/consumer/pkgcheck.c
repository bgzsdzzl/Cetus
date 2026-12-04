/* Minimal pkg-config consumer: compiles with `pkg-config --cflags --libs cetus`. */
#include <cetus/cetus.h>
#include <stdio.h>

int main(void) {
    CtInstance instance = NULL;
    CtResult result = ct_initialize();
    if (result != CT_OK) return 1;
    result = ct_instance_create(CT_BACKEND_AUTO, &instance);
    if (result != CT_OK) {
        fprintf(stderr, "instance failed: %s\n", ct_last_error());
        return 1;
    }
    printf("pkg-config consumer OK: %s\n", ct_instance_backend_name(instance));
    ct_instance_destroy(instance);
    ct_shutdown();
    return 0;
}
