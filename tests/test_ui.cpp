#include <cetus/ui.h>
#include <cassert>
#include <cstdio>
#include <string>

int main() {
    CtUiContext context = ct_ui_create(nullptr, nullptr);
    assert(context != nullptr);

    CtWidget root = ct_ui_root(context);
    assert(root != nullptr);

    CtWidget left = ct_widget_create(context, "left");
    CtWidget right = ct_widget_create(context, "right");
    assert(left != nullptr && right != nullptr);

    ct_widget_set_parent(left, root);
    ct_widget_set_parent(right, root);
    assert(ct_widget_child_count(root) == 2);
    assert(ct_widget_parent(left) == root);

    ct_widget_set_layout(root, CT_LAYOUT_HBOX, 10.0f, 8.0f);
    ct_widget_set_flex(left, 1.0f);
    ct_widget_set_flex(right, 3.0f);
    ct_widget_set_color(left, 0.2f, 0.4f, 0.8f, 1.0f);
    ct_widget_set_text(right, "hello world", 1.0f, 1.0f, 1.0f, 1.0f);
    ct_widget_set_text_layout(right, CT_TEXT_CENTER, 1);

    ct_widget_set_type(left, CT_WIDGET_SLIDER);
    ct_slider_set_value(left, 0.75f);
    assert(ct_widget_type(left) == CT_WIDGET_SLIDER);
    assert(ct_slider_value(left) > 0.74f && ct_slider_value(left) < 0.76f);

    ct_widget_set_type(right, CT_WIDGET_TEXTBOX);
    ct_textbox_set_text(right, "typed");
    assert(ct_widget_type(right) == CT_WIDGET_TEXTBOX);
    assert(std::string(ct_textbox_text(right)) == "typed");

    ct_widget_set_type(root, CT_WIDGET_SCROLL);
    ct_scroll_set_offset(root, 120.0f);
    assert(ct_scroll_offset(root) > 119.0f);

    ct_widget_set_type(root, CT_WIDGET_CHECKBOX);
    ct_checkbox_set_checked(root, 1);
    assert(ct_checkbox_checked(root) == 1);

    ct_widget_set_type(root, CT_WIDGET_PROGRESS);
    ct_progress_set_value(root, 0.5f);
    assert(ct_progress_value(root) > 0.49f);

    ct_widget_set_type(root, CT_WIDGET_COMBO);
    ct_combo_add_item(root, "one");
    ct_combo_add_item(root, "two");
    assert(ct_combo_item_count(root) == 2);
    ct_combo_set_selected(root, 1);
    assert(ct_combo_selected(root) == 1);
    ct_widget_set_visible(right, 0);
    assert(!ct_widget_is_hovered(left));
    assert(!ct_widget_is_pressed(left));

    ct_widget_destroy(left);
    assert(ct_widget_child_count(root) == 1);
    assert(ct_widget_child_at(root, 0) == right);

    CtWidget label = ct_widget_create(context, "label");
    ct_widget_set_type(label, CT_WIDGET_LABEL);
    ct_widget_set_text(label, "hello", 1.0f, 1.0f, 1.0f, 1.0f);

    CtWidget button = ct_widget_create(context, "button");
    ct_widget_set_type(button, CT_WIDGET_PUSH_BUTTON);
    assert(ct_widget_type(button) == CT_WIDGET_PUSH_BUTTON);

    CtWidget radio = ct_widget_create(context, "radio");
    ct_widget_set_type(radio, CT_WIDGET_RADIO_BUTTON);
    ct_radio_set_checked(radio, 1);
    assert(ct_radio_checked(radio) == 1);

    CtWidget tabs = ct_widget_create(context, "tabs");
    ct_widget_set_type(tabs, CT_WIDGET_TAB_WIDGET);
    ct_tab_widget_add_tab(tabs, "one");
    ct_tab_widget_add_tab(tabs, "two");
    assert(ct_tab_widget_tab_count(tabs) == 2);
    ct_tab_widget_set_current_index(tabs, 1);
    assert(ct_tab_widget_current_index(tabs) == 1);

    CtWidget splitter = ct_widget_create(context, "splitter");
    ct_widget_set_type(splitter, CT_WIDGET_SPLITTER);
    ct_splitter_set_horizontal(splitter, 0);
    ct_splitter_set_handle_size(splitter, 10.0f);

    ct_ui_layout(context);
    ct_ui_process_events(context);

    ct_ui_destroy(context);
    std::printf("Cetus UI API test passed\n");
    return 0;
}
