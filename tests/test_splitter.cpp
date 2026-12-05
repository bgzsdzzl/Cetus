#include <cetus/ui.h>
#include <cassert>
#include <cmath>

int main() {
    CtUiContext ui = ct_ui_create(nullptr, nullptr);
    assert(ui != nullptr);
    CtWidget splitter = ct_widget_create(ui, "splitter");
    assert(splitter != nullptr);
    ct_widget_set_type(splitter, CT_WIDGET_SPLITTER);
    ct_widget_set_handler(splitter, nullptr, nullptr);
    ct_splitter_set_horizontal(splitter, 1);
    ct_splitter_set_handle_size(splitter, 8.0f);
    ct_splitter_set_position(splitter, 0.25f);
    assert(std::fabs(ct_splitter_position(splitter) - 0.25f) < 0.0001f);
    ct_splitter_set_position(splitter, -1.0f);
    assert(ct_splitter_position(splitter) == 0.0f);
    ct_splitter_set_position(splitter, 2.0f);
    assert(ct_splitter_position(splitter) == 1.0f);
    ct_ui_destroy(ui);
    return 0;
}
