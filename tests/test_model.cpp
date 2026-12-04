#include <cetus/model.h>
#include <cetus/ui.h>
#include <cassert>
#include <cstdio>
#include <string>
#include <string>

static int g_dataChanged = 0;
static int g_inserted = 0;

static void onData(CtObject, CtSignal, void*) { ++g_dataChanged; }
static void onInsert(CtObject, CtSignal, void*) { ++g_inserted; }

int main() {
    CtModel model = ct_model_create(nullptr);
    assert(model != nullptr);
    assert(ct_model_row_count(model) == 1);
    assert(ct_model_column_count(model) == 1);

    ct_object_connect(model, CT_SIGNAL_DATA_CHANGED, nullptr, &onData, nullptr);
    ct_object_connect(model, CT_SIGNAL_ROWS_INSERTED, nullptr, &onInsert, nullptr);

    ct_model_set_data(model, ct_model_index(0, 0), CT_DISPLAY_ROLE, "first");
    assert(std::string(ct_model_data(model, ct_model_index(0, 0), CT_DISPLAY_ROLE)) == "first");
    assert(g_dataChanged == 1);

    ct_model_set_column_count(model, 2);
    ct_model_set_header_data(model, 0, "Name");
    ct_model_set_header_data(model, 1, "Value");
    assert(ct_model_column_count(model) == 2);
    assert(std::string(ct_model_header_data(model, 1)) == "Value");

    ct_model_insert_rows(model, 1, 2);
    assert(ct_model_row_count(model) == 3);
    assert(g_inserted == 1);
    ct_model_set_data(model, ct_model_index(1, 0), CT_DISPLAY_ROLE, "second");
    ct_model_set_data(model, ct_model_index(2, 0), CT_DISPLAY_ROLE, "third");

    CtUiContext ui = ct_ui_create(nullptr, nullptr);
    CtWidget view = ct_widget_create(ui, "view");
    ct_widget_set_type(view, CT_WIDGET_LIST_VIEW);
    ct_list_view_set_model(view, model);
    assert(ct_list_view_model(view) == model);
    assert(std::string(ct_object_property(view, "model")) == "model");

    int selected = 0;
    ct_object_connect(view, CT_SIGNAL_SELECTION_CHANGED, nullptr,
        [](CtObject, CtSignal, void* user) { ++*static_cast<int*>(user); }, &selected);
    ct_list_view_set_current_row(view, 2);
    assert(ct_list_view_current_row(view) == 2);
    assert(selected == 1);

    const char* childValues[] = { "child", "42" };
    CtModelIndex child = ct_model_append_child(model, ct_model_index(0, 0), childValues, 2);
    assert(child.internal != nullptr);
    assert(ct_model_has_children(model, ct_model_index(0, 0)) == 1);
    assert(ct_model_row_count_parent(model, ct_model_index(0, 0)) == 1);
    assert(std::string(ct_model_data(model, child, CT_DISPLAY_ROLE)) == "child");
    ct_model_set_expanded(model, ct_model_index(0, 0), 1);
    assert(ct_model_is_expanded(model, ct_model_index(0, 0)) == 1);
    CtModelIndex parent = ct_model_parent(child);
    assert(parent.row == 0 && parent.internal == nullptr);

    CtDelegate delegate = ct_delegate_create(nullptr,
        [](CtModel m, CtModelIndex index, char* buffer, size_t size, float*, float*, float*, void*) {
            const char* text = ct_model_data(m, index, CT_DISPLAY_ROLE);
            if (text) std::snprintf(buffer, size, "[%s]", text);
        }, nullptr);
    assert(delegate != nullptr);

    CtWidget table = ct_widget_create(ui, "table");
    ct_widget_set_type(table, CT_WIDGET_TABLE_VIEW);
    ct_list_view_set_model(table, model);
    ct_table_view_set_delegate(table, delegate);
    assert(std::string(ct_object_property(table, "delegate")) == "delegate");

    CtWidget tree = ct_widget_create(ui, "tree");
    ct_widget_set_type(tree, CT_WIDGET_TREE_VIEW);
    ct_list_view_set_model(tree, model);
    assert(ct_tree_view_current_index(tree).row == -1);

    ct_model_remove_rows(model, 0, 1);
    assert(ct_model_row_count(model) == 2);

    ct_ui_destroy(ui);
    ct_delegate_destroy(delegate);
    ct_model_destroy(model);
    std::printf("Cetus model/view test passed\n");
    return 0;
}
