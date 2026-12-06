/* Cetus retained-mode UI layer. Built on top of the C ABI + RHI. */
#ifndef CETUS_UI_H_INCLUDED
#define CETUS_UI_H_INCLUDED

#include "cetus/cetus.h"
#include "cetus/object.h"
#include "cetus/model.h"
#include "cetus/font.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct CtUiContextImpl* CtUiContext;
typedef struct CtFontImpl*      CtFont;

/* Every widget is a CtObject: ownership, signals and properties work uniformly. */
typedef CtObject CtWidget;

typedef enum CtEventType {
    CT_EVENT_MOUSE_MOVE = 0,
    CT_EVENT_MOUSE_DOWN = 1,
    CT_EVENT_MOUSE_UP   = 2,
    CT_EVENT_MOUSE_WHEEL= 3,
    CT_EVENT_KEY_DOWN   = 4,
    CT_EVENT_KEY_UP     = 5,
    CT_EVENT_TEXT_INPUT = 6,
    CT_EVENT_RESIZE     = 7,
    CT_EVENT_CLOSE      = 8
} CtEventType;

typedef enum CtLayoutMode {
    CT_LAYOUT_NONE = 0,
    CT_LAYOUT_HBOX = 1,
    CT_LAYOUT_VBOX = 2
} CtLayoutMode;

typedef enum CtWidgetType {
    CT_WIDGET_PANEL = 0,
    CT_WIDGET_SLIDER = 1,
    CT_WIDGET_TEXTBOX = 2,
    CT_WIDGET_SCROLL = 3,
    CT_WIDGET_CHECKBOX = 4,
    CT_WIDGET_PROGRESS = 5,
    CT_WIDGET_COMBO = 6,
    CT_WIDGET_LIST_VIEW = 7,
    CT_WIDGET_TABLE_VIEW = 8,
    CT_WIDGET_TREE_VIEW = 9,
    CT_WIDGET_LABEL = 10,
    CT_WIDGET_PUSH_BUTTON = 11,
    CT_WIDGET_RADIO_BUTTON = 12,
    CT_WIDGET_TAB_WIDGET = 13,
    CT_WIDGET_SPLITTER = 14,
    CT_WIDGET_VIEWPORT_3D = 15,
    CT_WIDGET_TEXTAREA = 16
} CtWidgetType;

typedef enum CtTextAlign {
    CT_TEXT_LEFT = 0,
    CT_TEXT_CENTER = 1,
    CT_TEXT_RIGHT = 2
} CtTextAlign;

typedef struct CtEvent {
    CtEventType type;
    float       x;
    float       y;
    uint32_t    key;
    int32_t     delta;
    uint32_t    width;
    uint32_t    height;
} CtEvent;

typedef void (*CtWidgetEventHandler)(CtWidget widget, const CtEvent* event, void* user);

/* ---- custom rendering ---- */
typedef struct CtVertexSink CtVertexSink; /* append CtVertex into the current draw batch */
CT_API void ct_vertex_sink_add(CtVertexSink* sink, CtVertex vertex);

typedef struct CtWidgetRenderInfo {
    float x, y, w, h;          /* widget bounds */
    float r, g, b, a;          /* effective background color (style/hover/pressed applied) */
    int   hovered;
    int   pressed;
    int   focused;
    CtWidgetType type;
    const char*  text;
} CtWidgetRenderInfo;

/* Return nonzero if you fully handled rendering for this widget (Cetus then
 * suppresses its default rendering for it). You may add custom geometry via
 * `sink`. Default rendering still emits nothing extra when handled. */
typedef int (*CtWidgetRenderCallback)(CtWidget widget, const CtWidgetRenderInfo* info,
                                      CtVertexSink* sink, void* user);

/* context */
CT_API CtUiContext ct_ui_create(CtWindow window, CtDevice device);
CT_API void        ct_ui_destroy(CtUiContext context);
CT_API CtWidget    ct_ui_root(CtUiContext context);
CT_API void        ct_ui_set_font(CtUiContext context, CtFont font);
CT_API CtFont      ct_font_create(CtDevice device, const char* ttf_path, float pixel_size);
CT_API int         ct_font_supports(const char* path);
CT_API void        ct_font_destroy(CtFont font);
CT_API void        ct_ui_process_events(CtUiContext context);
CT_API void        ct_ui_layout(CtUiContext context);
CT_API CtResult    ct_ui_render(CtUiContext context, CtSwapchain swapchain, CtPipeline pipeline);

/* widget tree */
CT_API CtWidget ct_widget_create(CtUiContext context, const char* name);
CT_API void     ct_widget_destroy(CtWidget widget);
CT_API void     ct_widget_set_parent(CtWidget widget, CtWidget parent);
CT_API void     ct_widget_add_child(CtWidget parent, CtWidget child);
CT_API const char* ct_widget_name(CtWidget widget);
CT_API CtWidget ct_widget_parent(CtWidget widget);
CT_API uint32_t ct_widget_child_count(CtWidget widget);
CT_API CtWidget ct_widget_child_at(CtWidget widget, uint32_t index);

/* geometry, appearance, layout */
CT_API void ct_widget_set_bounds(CtWidget widget, float x, float y, float w, float h);
CT_API void ct_widget_get_bounds(CtWidget widget, float* x, float* y, float* w, float* h);
CT_API void ct_widget_set_color(CtWidget widget, float r, float g, float b, float a);
CT_API void ct_widget_set_visible(CtWidget widget, int visible);
CT_API void ct_widget_set_layout(CtWidget widget, CtLayoutMode mode, float padding, float spacing);
CT_API void ct_widget_set_flex(CtWidget widget, float flex);
CT_API void ct_widget_set_handler(CtWidget widget, CtWidgetEventHandler handler, void* user);
CT_API void ct_widget_set_text(CtWidget widget, const char* text, float r, float g, float b, float a);
CT_API void ct_widget_set_text_layout(CtWidget widget, CtTextAlign align, int wrap);
CT_API void  ct_widget_set_type(CtWidget widget, CtWidgetType type);
CT_API CtWidgetType ct_widget_type(CtWidget widget);
CT_API int  ct_widget_is_hovered(CtWidget widget);
CT_API int  ct_widget_is_pressed(CtWidget widget);
CT_API int  ct_widget_is_focused(CtWidget widget);

CT_API float ct_slider_value(CtWidget widget);
CT_API void  ct_slider_set_value(CtWidget widget, float value);
CT_API const char* ct_textbox_text(CtWidget widget);
CT_API void  ct_textbox_set_text(CtWidget widget, const char* text);
CT_API void  ct_textbox_set_read_only(CtWidget widget, int read_only);
CT_API int   ct_textbox_read_only(CtWidget widget);
CT_API void  ct_textbox_set_placeholder(CtWidget widget, const char* text);
CT_API const char* ct_textbox_placeholder(CtWidget widget);
CT_API void  ct_textbox_set_max_length(CtWidget widget, uint32_t max_length);
CT_API uint32_t ct_textbox_max_length(CtWidget widget);
CT_API void  ct_textbox_set_password(CtWidget widget, int password);
CT_API int   ct_textbox_password(CtWidget widget);
CT_API void  ct_textbox_set_cursor(CtWidget widget, uint32_t cursor);
CT_API uint32_t ct_textbox_cursor(CtWidget widget);
CT_API void  ct_textbox_set_selection(CtWidget widget, uint32_t start, uint32_t end);
CT_API uint32_t ct_textbox_selection_start(CtWidget widget);
CT_API uint32_t ct_textbox_selection_end(CtWidget widget);
CT_API void  ct_textbox_select_all(CtWidget widget);
CT_API void  ct_textbox_copy(CtWidget widget);
CT_API void  ct_textbox_cut(CtWidget widget);
CT_API void  ct_textbox_paste(CtWidget widget);
CT_API float ct_scroll_offset(CtWidget widget);
CT_API void  ct_scroll_set_offset(CtWidget widget, float offset);

CT_API int   ct_checkbox_checked(CtWidget widget);
CT_API void  ct_checkbox_set_checked(CtWidget widget, int checked);
CT_API float ct_progress_value(CtWidget widget);
CT_API void  ct_progress_set_value(CtWidget widget, float value);
CT_API void  ct_combo_add_item(CtWidget widget, const char* item);
CT_API int   ct_combo_item_count(CtWidget widget);
CT_API int   ct_combo_selected(CtWidget widget);
CT_API void  ct_combo_set_selected(CtWidget widget, int index);
CT_API int   ct_combo_expanded(CtWidget widget);

/* convenience: signal/slot connection on a widget */
CT_API int   ct_widget_connect(CtWidget widget, CtSignal signal, CtSlot slot, void* user);

/* custom rendering: `cb` called before default rendering; return nonzero to suppress default */
CT_API void  ct_widget_set_render(CtWidget widget, CtWidgetRenderCallback cb, void* user);

/* ---- hot zones (hit area decoupled from visual bounds) ----
 * `x,y,w,h` are relative to the widget's bounds. Default = full bounds. */
CT_API void  ct_widget_set_hit_area(CtWidget widget, float x, float y, float w, float h);
CT_API void  ct_widget_clear_hit_area(CtWidget widget);
CT_API void  ct_widget_set_hit_area_inflate(CtWidget widget, float amount); /* grow/shrink hot zone, px */
CT_API void  ct_widget_hit_area(CtWidget widget, float* x, float* y, float* w, float* h); /* effective, relative */
CT_API int   ct_widget_contains(CtWidget widget, float px, float py); /* point inside hot zone */
CT_API CtWidget ct_widget_hit_test(CtWidget root, float px, float py); /* deepest topmost hit, or NULL */

/* model/view */
CT_API void ct_list_view_set_model(CtWidget view, CtModel model);
CT_API CtModel ct_list_view_model(CtWidget view);
CT_API int  ct_list_view_current_row(CtWidget view);
CT_API void ct_list_view_set_current_row(CtWidget view, int row);
CT_API void ct_table_view_set_delegate(CtWidget view, CtDelegate delegate);
CT_API int  ct_table_view_current_column(CtWidget view);
CT_API CtModelIndex ct_tree_view_current_index(CtWidget view);

CT_API int  ct_radio_checked(CtWidget widget);
CT_API void ct_radio_set_checked(CtWidget widget, int checked);
CT_API void ct_tab_widget_add_tab(CtWidget widget, const char* label);
CT_API int  ct_tab_widget_tab_count(CtWidget widget);
CT_API int  ct_tab_widget_current_index(CtWidget widget);
CT_API void ct_tab_widget_set_current_index(CtWidget widget, int index);
CT_API void ct_splitter_set_horizontal(CtWidget widget, int horizontal);
CT_API void ct_splitter_set_handle_size(CtWidget widget, float size);
CT_API void ct_splitter_set_position(CtWidget widget, float position);
CT_API float ct_splitter_position(CtWidget widget);

/* 3D viewport embedding: app renders a scene into CtRenderTarget/CtTexture, widget displays it. */
CT_API void     ct_viewport3d_set_texture(CtWidget widget, CtTexture texture);
CT_API void     ct_viewport3d_set_render_target(CtWidget widget, CtRenderTarget target);
CT_API CtTexture ct_viewport3d_texture(CtWidget widget);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* CETUS_UI_H_INCLUDED */
