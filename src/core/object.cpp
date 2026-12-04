#include "object.h"
#include <algorithm>
#include <utility>

CtObjectImpl* objectPtr(CtObject object) { return static_cast<CtObjectImpl*>(object); }

CtObject ct_object_createInternal(CtObject parent, const char* name,
                                  CtObjectKind kind, void* data,
                                  void (*destroyData)(void*)) {
    auto* object = new CtObjectImpl();
    object->kind = kind;
    object->name = name ? name : "object";
    object->data = data;
    object->destroyData = destroyData;
    if (parent) {
        object->parent = parent;
        parent->children.push_back(object);
    }
    return object;
}

extern "C" {

CtObject ct_object_create(CtObject parent, const char* name) {
    return ct_object_createInternal(parent, name, CtObjectKind::Plain, nullptr, nullptr);
}

void ct_object_destroy(CtObject object) {
    if (!object) return;
    auto* impl = objectPtr(object);
    if (impl->destroying) return;
    impl->destroying = true;

    while (!impl->children.empty()) {
        ct_object_destroy(impl->children.front());
    }

    for (const auto& incoming : impl->incoming) {
        auto* sender = objectPtr(incoming.first);
        for (auto& connection : sender->connections) {
            if (connection.id == incoming.second) connection.active = false;
        }
    }

    ct_object_emit(object, CT_SIGNAL_DESTROYED);
    impl->connections.clear();

    if (impl->parent) {
        auto& siblings = impl->parent->children;
        siblings.erase(std::remove(siblings.begin(), siblings.end(), object), siblings.end());
    }
    if (impl->destroyData && impl->data) impl->destroyData(impl->data);
    delete impl;
}

void ct_object_set_parent(CtObject object, CtObject parent) {
    if (!object || object == parent) return;
    auto* impl = objectPtr(object);
    if (impl->parent) {
        auto& siblings = impl->parent->children;
        siblings.erase(std::remove(siblings.begin(), siblings.end(), object), siblings.end());
    }
    impl->parent = parent;
    if (parent) objectPtr(parent)->children.push_back(object);
}

CtObject ct_object_parent(CtObject object) {
    return object ? objectPtr(object)->parent : nullptr;
}

uint32_t ct_object_child_count(CtObject object) {
    return object ? static_cast<uint32_t>(objectPtr(object)->children.size()) : 0;
}

CtObject ct_object_child_at(CtObject object, uint32_t index) {
    if (!object || index >= objectPtr(object)->children.size()) return nullptr;
    return objectPtr(object)->children[index];
}

const char* ct_object_name(CtObject object) {
    return object ? objectPtr(object)->name.c_str() : nullptr;
}

void ct_object_set_name(CtObject object, const char* name) {
    if (object && name) objectPtr(object)->name = name;
}

int ct_object_connect(CtObject sender, CtSignal signal,
                      CtObject receiver, CtSlot slot, void* user) {
    if (!sender || !slot) return 0;
    auto* impl = objectPtr(sender);
    const int id = impl->nextConnectionId++;
    impl->connections.push_back({ id, signal, receiver, slot, user, true });
    if (receiver) objectPtr(receiver)->incoming.push_back({ sender, id });
    return id;
}

void ct_object_disconnect(CtObject sender, CtSignal signal, int connection) {
    if (!sender || connection == 0) return;
    for (auto& item : objectPtr(sender)->connections) {
        if (item.id == connection && item.signal == signal) item.active = false;
    }
}

void ct_object_emit(CtObject sender, CtSignal signal) {
    if (!sender) return;
    auto connections = objectPtr(sender)->connections; // snapshot
    for (const auto& connection : connections) {
        if (connection.active && connection.signal == signal && connection.slot) {
            connection.slot(sender, signal, connection.user);
        }
    }
}

void ct_object_set_property(CtObject object, const char* key, const char* value) {
    if (!object || !key || !value) return;
    objectPtr(object)->properties[key] = value;
}

const char* ct_object_property(CtObject object, const char* key) {
    if (!object || !key) return nullptr;
    const auto& properties = objectPtr(object)->properties;
    auto it = properties.find(key);
    return it != properties.end() ? it->second.c_str() : nullptr;
}

int ct_object_has_property(CtObject object, const char* key) {
    return object && key && objectPtr(object)->properties.count(key) != 0 ? 1 : 0;
}

} // extern "C"
