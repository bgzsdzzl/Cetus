#pragma once

#include "cetus/ui.h"
#include "core/object.h"
#include "font.h"
#include "platform/window.h"
#include <string>
#include <vector>

struct CtStyleImpl;

namespace cetus::ui {

struct Widget {
    CtObject object = nullptr;
    std::string name;
    struct Context* context = nullptr;
    Widget* parent = nullptr;
    std::vector<Widget*> children;

    float x = 0.0f, y = 0.0f, w = 0.0f, h = 0.0f;
    float r = 0.55f, g = 0.58f, b = 0.65f, a = 1.0f;
    bool visible = true;

    CtLayoutMode layoutMode = CT_LAYOUT_NONE;
    float padding = 8.0f;
    float spacing = 8.0f;
    float flex = 1.0f;

    CtWidgetEventHandler handler = nullptr;
    void* user = nullptr;
    bool hovered = false;
    bool pressed = false;

    std::string text;
    float textR = 1.0f, textG = 1.0f, textB = 1.0f, textA = 1.0f;
    CtStyleImpl* style = nullptr;
    bool colorSet = false;
    CtTextAlign textAlign = CT_TEXT_LEFT;
    bool textWrap = false;
    CtWidgetType type = CT_WIDGET_PANEL;
    float value = 0.0f;
    bool focused = false;
    float scrollOffset = 0.0f;
    bool checked = false;
    std::vector<std::string> items;
    int selectedIndex = -1;
    bool expanded = false;
    CtModel model = nullptr;
    int currentRow = -1;
    int currentColumn = 0;
    CtDelegate delegate = nullptr;
    CtModelIndex currentIndex{ -1, -1, nullptr };
    std::vector<std::string> tabLabels;
    int currentTab = 0;
    bool horizontal = true;
    float handleSize = 6.0f;
    CtTexture viewportTexture = nullptr;
    std::string placeholder;
    uint32_t maxLength = UINT32_MAX;
    uint32_t cursor = 0;
    uint32_t selectionAnchor = 0;
    bool readOnly = false;
    bool password = false;
    /* hot zones: hit area relative to bounds; default full bounds */
    bool hasHitArea = false;
    float hitX = 0.0f, hitY = 0.0f, hitW = 0.0f, hitH = 0.0f;
    float hitInflate = 0.0f;
    /* custom rendering */
    CtWidgetRenderCallback renderCb = nullptr;
    void* renderUser = nullptr;
};

struct Context {
    CtWindow windowHandle = nullptr;
    CtDevice device = nullptr;
    IWindow* window = nullptr;
    Widget root;
    std::vector<Widget*> widgets;
    Widget* pressedTarget = nullptr;
    CtFontImpl* font = nullptr;
    CtTexture texture = nullptr;
    CtStyleImpl* style = nullptr;
    bool flipTextV = false;
};

IWindow* getWindowInternal(CtWindow window);

void arrange(Widget& widget, float x, float y, float width, float height);
Widget* hitTest(Widget& widget, float px, float py);
void renderTree(const Widget& widget, std::vector<CtVertex>& out, float viewWidth, float viewHeight);
CtEventType mapEventType(WindowEventType type);

} // namespace cetus::ui

struct CtUiContextImpl {
    cetus::ui::Context context;
};
