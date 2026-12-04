#include <cetus/object.h>
#include <cassert>
#include <cstdio>
#include <string>

static int g_calls = 0;
static CtSignal g_last = CT_SIGNAL_COUNT;

static void onSignal(CtObject, CtSignal signal, void*) {
    ++g_calls;
    g_last = signal;
}

int main() {
    CtObject root = ct_object_create(nullptr, "root");
    CtObject child = ct_object_create(root, "child");
    CtObject grandchild = ct_object_create(child, "grandchild");
    assert(root && child && grandchild);

    assert(ct_object_parent(child) == root);
    assert(ct_object_child_count(root) == 1);
    assert(ct_object_child_at(root, 0) == child);
    assert(ct_object_child_count(child) == 1);

    ct_object_set_property(child, "text", "hello");
    assert(ct_object_has_property(child, "text"));
    assert(std::string(ct_object_property(child, "text")) == "hello");

    const int connection = ct_object_connect(child, CT_SIGNAL_CLICKED, nullptr, &onSignal, nullptr);
    assert(connection != 0);
    ct_object_emit(child, CT_SIGNAL_CLICKED);
    assert(g_calls == 1 && g_last == CT_SIGNAL_CLICKED);

    ct_object_disconnect(child, CT_SIGNAL_CLICKED, connection);
    ct_object_emit(child, CT_SIGNAL_CLICKED);
    assert(g_calls == 1);

    int destroyed = 0;
    ct_object_connect(grandchild, CT_SIGNAL_DESTROYED, nullptr,
        [](CtObject, CtSignal, void* user) { ++*static_cast<int*>(user); }, &destroyed);
    ct_object_destroy(child);
    assert(destroyed == 1);
    assert(ct_object_child_count(root) == 0);

    ct_object_destroy(root);
    std::printf("Cetus object model test passed\n");
    return 0;
}
