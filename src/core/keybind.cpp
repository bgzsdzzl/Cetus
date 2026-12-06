/* Cetus CtKeybind. C++20, exception-safe across C ABI. */
#include "cetus/keybind.h"

#include <new>
#include <string>
#include <vector>

namespace {
struct Binding { uint32_t key; uint32_t mods; std::string id; CtKeybindHandler handler; void* user; int conn; };
}

struct CtKeybindImpl { std::vector<Binding> bindings; int nextConn = 1; };

extern "C" {

CtKeybind ct_keybind_create(void) noexcept { return new (std::nothrow) CtKeybindImpl(); }
void ct_keybind_destroy(CtKeybind kb) noexcept { delete kb; }

int ct_keybind_bind(CtKeybind kb, uint32_t key, uint32_t mods, const char* id, CtKeybindHandler handler, void* user) noexcept {
    if (!kb || !handler) return 0;
    try {
        Binding b{ key, mods, id ? id : "", handler, user, kb->nextConn++ };
        kb->bindings.push_back(b); return b.conn;
    } catch (...) { return 0; }
}

int ct_keybind_unbind(CtKeybind kb, int connection) noexcept {
    if (!kb) return 0;
    for (size_t i = 0; i < kb->bindings.size(); ++i) if (kb->bindings[i].conn == connection) { kb->bindings.erase(kb->bindings.begin() + (long)i); return 1; }
    return 0;
}

int ct_keybind_unbind_id(CtKeybind kb, const char* id) noexcept {
    if (!kb || !id) return 0; int removed = 0;
    for (size_t i = kb->bindings.size(); i-- > 0;) if (kb->bindings[i].id == id) { kb->bindings.erase(kb->bindings.begin() + (long)i); ++removed; }
    return removed;
}

void ct_keybind_clear(CtKeybind kb) noexcept { if (kb) kb->bindings.clear(); }
size_t ct_keybind_count(CtKeybind kb) noexcept { return kb ? kb->bindings.size() : 0; }

int ct_keybind_dispatch(CtKeybind kb, uint32_t key, uint32_t mods) noexcept {
    if (!kb) return 0; int handled = 0;
    // iterate copy so handlers can unbind safely
    std::vector<Binding> snap;
    try { snap = kb->bindings; } catch (...) { return 0; }
    for (const Binding& b : snap)
        if (b.key == key && b.mods == mods) { if (b.handler(key, mods, b.user)) handled = 1; }
    return handled;
}

int ct_keybind_matches(CtKeybind kb, uint32_t key, uint32_t mods) noexcept {
    if (!kb) return 0;
    for (const Binding& b : kb->bindings) if (b.key == key && b.mods == mods) return 1;
    return 0;
}

} /* extern "C" */
