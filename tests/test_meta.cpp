#include <cetus/meta.h>
#include <cetus/ui.h>
#include <cassert>
#include <cstdio>
#include <string>

static const CtMetaProperty kProps[] = {
    { "title", CT_META_STRING, 1, 1 },
    { "count", CT_META_INT, 1, 1 },
};
static const CtSignal kSignals[] = { CT_SIGNAL_CLICKED, CT_SIGNAL_DESTROYED };

int main() {
    assert(ct_meta_register("Custom", kProps, 2, kSignals, 2) == 1);

    CtMetaObject meta = ct_meta_find("Custom");
    assert(meta != nullptr);
    assert(std::string(ct_meta_class_name(meta)) == "Custom");
    assert(ct_meta_property_count(meta) == 2);
    assert(std::string(ct_meta_property_at(meta, 0).name) == "title");
    assert(ct_meta_property_at(meta, 1).type == CT_META_INT);
    assert(ct_meta_signal_count(meta) == 2);

    CtObject object = ct_object_create(nullptr, "instance");
    ct_object_set_class(object, "Custom");
    assert(ct_object_meta(object) == meta);
    assert(std::string(ct_object_class_name(object)) == "Custom");

    assert(ct_meta_invoke(object, "title", "hello") == 1);
    assert(std::string(ct_object_property(object, "title")) == "hello");
    assert(ct_meta_invoke(object, "title", nullptr) == 1);
    assert(ct_meta_invoke(object, "missing", nullptr) == 0);

    CtUiContext ui = ct_ui_create(nullptr, nullptr);
    CtWidget widget = ct_widget_create(ui, "w");
    assert(std::string(ct_object_class_name(widget)) == "CtWidget");
    assert(ct_meta_property_count(ct_object_meta(widget)) == 5);
    assert(ct_meta_signal_count(ct_object_meta(widget)) == 7);

    ct_ui_destroy(ui);
    ct_object_destroy(object);
    std::printf("Cetus meta-object test passed\n");
    return 0;
}
