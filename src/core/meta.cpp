#include "cetus/meta.h"
#include "core/object.h"
#include <map>
#include <memory>
#include <string>
#include <vector>

struct CtMetaObjectImpl {
    std::string className;
    std::vector<std::string> propertyNames;
    std::vector<CtMetaProperty> properties;
    std::vector<CtSignal> signals;
};

namespace {
std::map<std::string, std::unique_ptr<CtMetaObjectImpl>>& registry() {
    static std::map<std::string, std::unique_ptr<CtMetaObjectImpl>> instance;
    return instance;
}

void ensureBuiltins() {
    static bool initialized = false;
    if (initialized) return;
    initialized = true;

    const CtSignal objectSignals[] = { CT_SIGNAL_DESTROYED };
    ct_meta_register("CtObject", nullptr, 0, objectSignals, 1);

    const CtMetaProperty widgetProps[] = {
        { "name", CT_META_STRING, 1, 1 },
        { "text", CT_META_STRING, 1, 1 },
        { "value", CT_META_FLOAT, 1, 1 },
        { "checked", CT_META_BOOL, 1, 1 },
        { "visible", CT_META_BOOL, 1, 1 },
    };
    const CtSignal widgetSignals[] = {
        CT_SIGNAL_CLICKED, CT_SIGNAL_VALUE_CHANGED, CT_SIGNAL_TEXT_CHANGED,
        CT_SIGNAL_TOGGLED, CT_SIGNAL_CURRENT_INDEX_CHANGED, CT_SIGNAL_RESIZED,
        CT_SIGNAL_DESTROYED
    };
    ct_meta_register("CtWidget", widgetProps, 5, widgetSignals, 7);

    const CtSignal modelSignals[] = {
        CT_SIGNAL_DATA_CHANGED, CT_SIGNAL_ROWS_INSERTED, CT_SIGNAL_ROWS_REMOVED,
        CT_SIGNAL_DESTROYED
    };
    ct_meta_register("CtModel", nullptr, 0, modelSignals, 4);

    const CtSignal timerSignals[] = { CT_SIGNAL_TIMEOUT, CT_SIGNAL_DESTROYED };
    ct_meta_register("CtTimer", nullptr, 0, timerSignals, 2);

    ct_meta_register("CtDelegate", nullptr, 0, objectSignals, 1);
}
} // namespace

extern "C" {

int ct_meta_register(const char* className,
                     const CtMetaProperty* properties, int propertyCount,
                     const CtSignal* signalNames, int signalCount) {
    if (!className) return 0;
    auto meta = std::make_unique<CtMetaObjectImpl>();
    meta->className = className;
    for (int i = 0; i < propertyCount; ++i) {
        if (!properties || !properties[i].name) continue;
        meta->propertyNames.push_back(properties[i].name);
        meta->properties.push_back(properties[i]);
    }
    for (size_t i = 0; i < meta->propertyNames.size(); ++i) {
        meta->properties[i].name = meta->propertyNames[i].c_str();
    }
    for (int i = 0; i < signalCount; ++i) {
        if (signalNames) meta->signals.push_back(signalNames[i]);
    }
    registry()[className] = std::move(meta);
    return 1;
}

CtMetaObject ct_meta_find(const char* className) {
    if (!className) return nullptr;
    ensureBuiltins();
    auto it = registry().find(className);
    return it != registry().end() ? it->second.get() : nullptr;
}

const char* ct_meta_class_name(CtMetaObject meta) {
    return meta ? meta->className.c_str() : nullptr;
}

int ct_meta_property_count(CtMetaObject meta) {
    return meta ? static_cast<int>(meta->properties.size()) : 0;
}

CtMetaProperty ct_meta_property_at(CtMetaObject meta, int index) {
    if (!meta || index < 0 || index >= static_cast<int>(meta->properties.size())) {
        return { nullptr, CT_META_VOID, 0, 0 };
    }
    return meta->properties[static_cast<size_t>(index)];
}

int ct_meta_signal_count(CtMetaObject meta) {
    return meta ? static_cast<int>(meta->signals.size()) : 0;
}

CtSignal ct_meta_signal_at(CtMetaObject meta, int index) {
    if (!meta || index < 0 || index >= static_cast<int>(meta->signals.size())) return CT_SIGNAL_COUNT;
    return meta->signals[static_cast<size_t>(index)];
}

void ct_object_set_class(CtObject object, const char* className) {
    if (!object) return;
    objectPtr(object)->meta = ct_meta_find(className);
}

CtMetaObject ct_object_meta(CtObject object) {
    if (!object) return nullptr;
    auto* impl = objectPtr(object);
    if (impl->meta) return impl->meta;
    ensureBuiltins();
    if (impl->kind == CtObjectKind::Widget) return ct_meta_find("CtWidget");
    return ct_meta_find("CtObject");
}

const char* ct_object_class_name(CtObject object) {
    return ct_meta_class_name(ct_object_meta(object));
}

int ct_meta_invoke(CtObject object, const char* name, const char* value) {
    if (!object || !name) return 0;
    if (value) {
        ct_object_set_property(object, name, value);
        return 1;
    }
    return ct_object_has_property(object, name) ? 1 : 0;
}

} // extern "C"
