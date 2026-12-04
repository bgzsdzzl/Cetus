#pragma once

#include "cetus/object.h"
#include "cetus/meta.h"
#include <functional>
#include <string>
#include <unordered_map>
#include <vector>

enum class CtObjectKind { Plain = 0, Widget = 1 };

struct CtObjectImpl {
    CtObjectKind kind = CtObjectKind::Plain;
    CtMetaObject meta = nullptr;
    std::string name;
    CtObject parent = nullptr;
    std::vector<CtObject> children;

    struct Connection {
        int id = 0;
        CtSignal signal = CT_SIGNAL_DESTROYED;
        CtObject receiver = nullptr;
        CtSlot slot = nullptr;
        void* user = nullptr;
        bool active = true;
    };
    std::vector<Connection> connections;
    std::vector<std::pair<CtObject, int>> incoming;

    std::unordered_map<std::string, std::string> properties;
    int nextConnectionId = 1;
    bool destroying = false;

    void* data = nullptr;
    void (*destroyData)(void*) = nullptr;
};

CtObject ct_object_createInternal(CtObject parent, const char* name,
                                  CtObjectKind kind, void* data,
                                  void (*destroyData)(void*));
CtObjectImpl* objectPtr(CtObject object);
