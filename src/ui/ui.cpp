#include "ui_internal.h"
#include "core/model.h"
#include "cetus/style.h"
#include "cetus/application.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <functional>

namespace cetus::ui {

CtEventType mapEventType(WindowEventType type) {
    switch (type) {
    case WindowEventType::MouseMove: return CT_EVENT_MOUSE_MOVE;
    case WindowEventType::MouseDown: return CT_EVENT_MOUSE_DOWN;
    case WindowEventType::MouseUp:   return CT_EVENT_MOUSE_UP;
    case WindowEventType::MouseWheel: return CT_EVENT_MOUSE_WHEEL;
    case WindowEventType::KeyDown:   return CT_EVENT_KEY_DOWN;
    case WindowEventType::KeyUp:     return CT_EVENT_KEY_UP;
    case WindowEventType::TextInput: return CT_EVENT_TEXT_INPUT;
    case WindowEventType::Resize:    return CT_EVENT_RESIZE;
    case WindowEventType::Close:     return CT_EVENT_CLOSE;
    default:                         return CT_EVENT_CLOSE;
    }
}

struct TreeRow {
    CtModelIndex index;
    int depth = 0;
    bool hasChildren = false;
    bool expanded = false;
};

std::vector<TreeRow> flattenTree(CtModel model) {
    std::vector<TreeRow> rows;
    if (!model) return rows;
    std::function<void(CtModelIndex, int)> visit = [&](CtModelIndex parent, int depth) {
        const int count = ct_model_row_count_parent(model, parent);
        for (int i = 0; i < count; ++i) {
            const CtModelIndex index = ct_model_index_parent(i, 0, parent);
            const bool hasChildren = ct_model_has_children(model, index) != 0;
            const bool expanded = hasChildren && ct_model_is_expanded(model, index) != 0;
            rows.push_back({ index, depth, hasChildren, expanded });
            if (expanded) visit(index, depth + 1);
        }
    };
    visit(CtModelIndex{ -1, 0, nullptr }, 0);
    return rows;
}

namespace {
void offsetTree(Widget& widget, float dy) {
    widget.y += dy;
    for (auto* child : widget.children) offsetTree(*child, dy);
}

void pushRect(std::vector<CtVertex>& out, float x, float y, float w, float h,
              float viewWidth, float viewHeight,
              float r, float g, float b, float a) {
    if (w <= 0.0f || h <= 0.0f) return;
    const float x0 = (x / viewWidth) * 2.0f - 1.0f;
    const float x1 = ((x + w) / viewWidth) * 2.0f - 1.0f;
    const float y0 = 1.0f - (y / viewHeight) * 2.0f;
    const float y1 = 1.0f - ((y + h) / viewHeight) * 2.0f;
    const CtVertex vertices[6] = {
        { x0, y0, r, g, b, a, 0.0f, 0.0f }, { x1, y0, r, g, b, a, 0.0f, 0.0f }, { x1, y1, r, g, b, a, 0.0f, 0.0f },
        { x0, y0, r, g, b, a, 0.0f, 0.0f }, { x1, y1, r, g, b, a, 0.0f, 0.0f }, { x0, y1, r, g, b, a, 0.0f, 0.0f },
    };
    out.insert(out.end(), std::begin(vertices), std::end(vertices));
}
} // namespace

void arrange(Widget& widget, float x, float y, float width, float height) {
    widget.x = x;
    widget.y = y;
    widget.w = width;
    widget.h = height;

    if (widget.type == CT_WIDGET_SPLITTER) {
        const size_t count = widget.children.size();
        if (count >= 2) {
            const float handle = std::max(1.0f, widget.handleSize);
            const float total = widget.horizontal ? height : width;
            const float available = std::max(0.0f, total - handle);
            const float split = std::max(0.0f, std::min(1.0f, widget.value));
            const float firstSize = available * split;
            auto* first = widget.children[0];
            auto* second = widget.children[1];
            if (widget.horizontal) {
                arrange(*first, x, y, width, firstSize);
                arrange(*second, x, y + firstSize + handle, width, available - firstSize);
            } else {
                arrange(*first, x, y, firstSize, height);
                arrange(*second, x + firstSize + handle, y, available - firstSize, height);
            }
        } else {
            for (auto* child : widget.children) arrange(*child, child->x, child->y, child->w, child->h);
        }
        return;
    }

    if (widget.layoutMode == CT_LAYOUT_NONE) {
        for (auto* child : widget.children) {
            arrange(*child, child->x, child->y, child->w, child->h);
        }
    } else {

    const float px = x + widget.padding;
    const float py = y + widget.padding;
    const float pw = std::max(0.0f, width - 2.0f * widget.padding);
    const float ph = std::max(0.0f, height - 2.0f * widget.padding);
    const size_t count = widget.children.size();
    const float gaps = std::max<size_t>(0, count - 1) * widget.spacing;

    float totalFlex = 0.0f;
    for (auto* child : widget.children) totalFlex += std::max(0.0f, child->flex);
    if (totalFlex <= 0.0f) totalFlex = 1.0f;

    if (widget.layoutMode == CT_LAYOUT_HBOX) {
        const float available = std::max(0.0f, pw - gaps);
        float cursor = px;
        for (auto* child : widget.children) {
            const float cw = available * std::max(0.0f, child->flex) / totalFlex;
            arrange(*child, cursor, py, cw, ph);
            cursor += cw + widget.spacing;
        }
    } else {
        const float available = std::max(0.0f, ph - gaps);
        float cursor = py;
        for (auto* child : widget.children) {
            const float ch = available * std::max(0.0f, child->flex) / totalFlex;
            arrange(*child, px, cursor, pw, ch);
            cursor += ch + widget.spacing;
        }
    }
    }

    if (widget.type == CT_WIDGET_SCROLL) {
        for (auto* child : widget.children) offsetTree(*child, -widget.scrollOffset);
    }
}

// effective hot zone in absolute coords
void hitRect(const Widget& widget, float& x, float& y, float& w, float& h) {
    if (widget.hasHitArea) {
        x = widget.x + widget.hitX;
        y = widget.y + widget.hitY;
        w = widget.hitW;
        h = widget.hitH;
    } else {
        x = widget.x; y = widget.y; w = widget.w; h = widget.h;
    }
    const float inflate = widget.hitInflate;
    x -= inflate; y -= inflate; w += 2.0f * inflate; h += 2.0f * inflate;
    if (w < 0.0f) w = 0.0f;
    if (h < 0.0f) h = 0.0f;
}

Widget* hitTest(Widget& widget, float px, float py) {
    if (!widget.visible) return nullptr;
    for (auto it = widget.children.rbegin(); it != widget.children.rend(); ++it) {
        if (auto* hit = hitTest(**it, px, py)) return hit;
    }
    float hx, hy, hw, hh;
    hitRect(widget, hx, hy, hw, hh);
    if (px >= hx && px <= hx + hw && py >= hy && py <= hy + hh) {
        return &widget;
    }
    return nullptr;
}

void renderTree(const Widget& widget, std::vector<CtVertex>& out,
                float viewWidth, float viewHeight) {
    if (!widget.visible || viewWidth <= 0.0f || viewHeight <= 0.0f) return;

    CtStyle appStyle = ct_app_instance() ? ct_app_style(ct_app_instance()) : nullptr;
    auto* style = widget.style ? widget.style
                  : (appStyle ? reinterpret_cast<CtStyleImpl*>(appStyle)
                              : (widget.context ? widget.context->style : nullptr));
    float r = widget.r;
    float g = widget.g;
    float b = widget.b;
    float a = widget.a;

    CtColorRole backgroundRole = CT_COLOR_WINDOW;
    CtColorRole textRole = CT_COLOR_WINDOW_TEXT;
    switch (widget.type) {
    case CT_WIDGET_SLIDER:
    case CT_WIDGET_PROGRESS:
    case CT_WIDGET_CHECKBOX:
    case CT_WIDGET_COMBO:
        backgroundRole = CT_COLOR_BUTTON;
        textRole = CT_COLOR_BUTTON_TEXT;
        break;
    case CT_WIDGET_TEXTBOX:
    case CT_WIDGET_LIST_VIEW:
    case CT_WIDGET_TABLE_VIEW:
        backgroundRole = CT_COLOR_BASE;
        textRole = CT_COLOR_TEXT;
        break;
    default:
        break;
    }
    if (style && !widget.colorSet) {
        ct_style_color(reinterpret_cast<CtStyle>(style), backgroundRole, &r, &g, &b, &a);
    }
    float textR = widget.textR, textG = widget.textG, textB = widget.textB, textA = widget.textA;
    if (style) {
        ct_style_color(reinterpret_cast<CtStyle>(style), textRole,
                       &textR, &textG, &textB, &textA);
    }
    if (widget.hovered) {
        r = std::min(1.0f, r + 0.12f);
        g = std::min(1.0f, g + 0.12f);
        b = std::min(1.0f, b + 0.12f);
    }
    if (widget.pressed) {
        r *= 0.72f;
        g *= 0.72f;
        b *= 0.72f;
    }

    // ---- custom rendering (decoupled from hit area) ----
    if (widget.renderCb) {
        CtWidgetRenderInfo info{};
        info.x = widget.x; info.y = widget.y; info.w = widget.w; info.h = widget.h;
        info.r = r; info.g = g; info.b = b; info.a = a;
        info.hovered = widget.hovered ? 1 : 0;
        info.pressed = widget.pressed ? 1 : 0;
        info.focused = widget.focused ? 1 : 0;
        info.type = widget.type;
        info.text = widget.text.c_str();
        if (widget.renderCb(widget.object, &info,
                            reinterpret_cast<CtVertexSink*>(&out), widget.renderUser) != 0) {
            return; // fully handled; suppress default rendering for this widget
        }
    }

    if (a > 0.0f) {
        const float x0 = (widget.x / viewWidth) * 2.0f - 1.0f;
        const float x1 = ((widget.x + widget.w) / viewWidth) * 2.0f - 1.0f;
        const float y0 = 1.0f - (widget.y / viewHeight) * 2.0f;
        const float y1 = 1.0f - ((widget.y + widget.h) / viewHeight) * 2.0f;

        const float u = kFontWhiteU;
        const float v = kFontWhiteV;
        const CtVertex vertices[6] = {
            { x0, y0, r, g, b, a, u, v }, { x1, y0, r, g, b, a, u, v }, { x1, y1, r, g, b, a, u, v },
            { x0, y0, r, g, b, a, u, v }, { x1, y1, r, g, b, a, u, v }, { x0, y1, r, g, b, a, u, v },
        };
        out.insert(out.end(), std::begin(vertices), std::end(vertices));
    }

    if (widget.type == CT_WIDGET_SLIDER) {
        const float thumbWidth = 18.0f;
        const float thumbX = widget.x + widget.value * std::max(0.0f, widget.w - thumbWidth);
        pushRect(out, thumbX, widget.y + 2.0f, thumbWidth, widget.h - 4.0f,
                 viewWidth, viewHeight, 0.95f, 0.97f, 1.0f, 1.0f);
    } else if (widget.type == CT_WIDGET_TEXTBOX && widget.focused) {
        const float charWidth = widget.context && widget.context->font
                                ? widget.context->font->pixelHeight * 0.5f : 8.0f;
        const float caretX = widget.x + 6.0f + static_cast<float>(widget.text.size()) * charWidth;
        pushRect(out, caretX, widget.y + 6.0f, 2.0f,
                 widget.context && widget.context->font ? widget.context->font->pixelHeight : 16.0f,
                 viewWidth, viewHeight, 1.0f, 1.0f, 1.0f, 1.0f);
    } else if (widget.type == CT_WIDGET_PROGRESS) {
        const float fill = std::max(0.0f, std::min(1.0f, widget.value)) * widget.w;
        pushRect(out, widget.x, widget.y, fill, widget.h,
                 viewWidth, viewHeight, 0.25f, 0.75f, 0.95f, 1.0f);
    } else if (widget.type == CT_WIDGET_CHECKBOX) {
        pushRect(out, widget.x + 6.0f, widget.y + 8.0f, 14.0f, 14.0f,
                 viewWidth, viewHeight, 0.95f, 0.97f, 1.0f, 1.0f);
        if (widget.checked) {
            pushRect(out, widget.x + 9.0f, widget.y + 11.0f, 8.0f, 8.0f,
                     viewWidth, viewHeight, 0.15f, 0.55f, 0.85f, 1.0f);
        }
    } else if (widget.type == CT_WIDGET_RADIO_BUTTON) {
        pushRect(out, widget.x + 6.0f, widget.y + 8.0f, 14.0f, 14.0f,
                 viewWidth, viewHeight, 0.95f, 0.97f, 1.0f, 1.0f);
        if (widget.checked) {
            pushRect(out, widget.x + 9.0f, widget.y + 11.0f, 8.0f, 8.0f,
                     viewWidth, viewHeight, 0.20f, 0.55f, 0.90f, 1.0f);
        }
    } else if (widget.type == CT_WIDGET_TAB_WIDGET && !widget.tabLabels.empty()) {
        const CtFontImpl* font = widget.context ? widget.context->font : nullptr;
        const float tabHeight = font ? font->pixelHeight * 1.6f : 26.0f;
        const float tabWidth = widget.w / static_cast<float>(widget.tabLabels.size());
        pushRect(out, widget.x, widget.y, widget.w, tabHeight,
                 viewWidth, viewHeight, 0.10f, 0.14f, 0.22f, 1.0f);
        if (font) {
            for (size_t i = 0; i < widget.tabLabels.size(); ++i) {
                const bool active = static_cast<int>(i) == widget.currentTab;
                if (active) {
                    pushRect(out, widget.x + static_cast<float>(i) * tabWidth,
                             widget.y + 2.0f, tabWidth - 2.0f, tabHeight - 2.0f,
                             viewWidth, viewHeight, 0.20f, 0.52f, 0.85f, 1.0f);
                }
                fontBuildText(font, widget.tabLabels[i].c_str(),
                              widget.x + static_cast<float>(i) * tabWidth + 6.0f,
                              widget.y + 3.0f, 0.95f, 0.97f, 1.0f, 1.0f,
                              viewWidth, viewHeight, false,
                              tabWidth - 12.0f, tabHeight - 2.0f, CT_TEXT_CENTER, false, out);
            }
        }
    } else if (widget.type == CT_WIDGET_SPLITTER) {
        const float thickness = widget.handleSize;
        const float split = std::max(0.0f, std::min(1.0f, widget.value));
        if (widget.horizontal) {
            pushRect(out, widget.x, widget.y + split * std::max(0.0f, widget.h - thickness),
                     widget.w, thickness, viewWidth, viewHeight, 0.35f, 0.40f, 0.50f, 1.0f);
        } else {
            pushRect(out, widget.x + split * std::max(0.0f, widget.w - thickness),
                     widget.y, thickness, widget.h, viewWidth, viewHeight,
                     0.35f, 0.40f, 0.50f, 1.0f);
        }
    } else if (widget.type == CT_WIDGET_TREE_VIEW && widget.model) {
        const CtFontImpl* font = widget.context ? widget.context->font : nullptr;
        const float itemHeight = font ? font->pixelHeight * 1.5f : 26.0f;
        pushRect(out, widget.x, widget.y, widget.w, itemHeight,
                 viewWidth, viewHeight, 0.10f, 0.14f, 0.22f, 1.0f);
        if (font) {
            fontBuildText(font, "Tree", widget.x + 6.0f, widget.y + 2.0f,
                          0.90f, 0.94f, 1.0f, 1.0f, viewWidth, viewHeight, false,
                          widget.w - 12.0f, itemHeight - 2.0f, CT_TEXT_LEFT, false, out);
        }
        const auto rows = flattenTree(widget.model);
        const int first = std::max(0, static_cast<int>(widget.scrollOffset / itemHeight));
        const int last = std::min(static_cast<int>(rows.size()),
                                  first + static_cast<int>((widget.h - itemHeight) / itemHeight) + 2);
        for (int i = first; i < last; ++i) {
            const auto& row = rows[static_cast<size_t>(i)];
            const float y = widget.y + itemHeight + static_cast<float>(i) * itemHeight - widget.scrollOffset;
            if (y > widget.y + widget.h || y + itemHeight < widget.y + itemHeight) continue;
            const bool selected = widget.currentRow == i &&
                                  widget.currentIndex.internal == row.index.internal;
            pushRect(out, widget.x, y, widget.w, itemHeight - 2.0f,
                     viewWidth, viewHeight,
                     selected ? 0.25f : 0.12f, selected ? 0.52f : 0.16f,
                     selected ? 0.85f : 0.24f, 1.0f);
            if (!font) continue;
            const float indent = static_cast<float>(row.depth) * 16.0f;
            if (row.hasChildren) {
                pushRect(out, widget.x + indent + 6.0f, y + itemHeight * 0.35f,
                         8.0f, 8.0f, viewWidth, viewHeight, 0.70f, 0.78f, 0.92f, 1.0f);
                fontBuildText(font, row.expanded ? "-" : "+",
                              widget.x + indent + 6.0f, y + 1.0f,
                              0.05f, 0.10f, 0.18f, 1.0f, viewWidth, viewHeight, false,
                              8.0f, itemHeight - 2.0f, CT_TEXT_CENTER, false, out);
            }
            const char* text = ct_model_data(widget.model, row.index, CT_DISPLAY_ROLE);
            if (text) {
                fontBuildText(font, text, widget.x + indent + 22.0f, y + 2.0f,
                              0.95f, 0.97f, 1.0f, 1.0f, viewWidth, viewHeight, false,
                              widget.w - indent - 28.0f, itemHeight - 2.0f, CT_TEXT_LEFT, false, out);
            }
        }
    } else if (widget.type == CT_WIDGET_TABLE_VIEW && widget.model) {
        const CtFontImpl* font = widget.context ? widget.context->font : nullptr;
        const float itemHeight = font ? font->pixelHeight * 1.5f : 26.0f;
        const int columns = std::max(1, ct_model_column_count(widget.model));
        const float columnWidth = widget.w / static_cast<float>(columns);
        const float headerY = widget.y;

        pushRect(out, widget.x, headerY, widget.w, itemHeight,
                 viewWidth, viewHeight, 0.10f, 0.14f, 0.22f, 1.0f);
        if (font) {
            for (int column = 0; column < columns; ++column) {
                const char* header = ct_model_header_data(widget.model, column);
                if (header) {
                    fontBuildText(font, header, widget.x + column * columnWidth + 6.0f,
                                  headerY + 2.0f, 0.90f, 0.94f, 1.0f, 1.0f,
                                  viewWidth, viewHeight, false,
                                  columnWidth - 12.0f, itemHeight - 2.0f, CT_TEXT_LEFT, false, out);
                }
            }
        }

        const int count = ct_model_row_count(widget.model);
        const int first = std::max(0, static_cast<int>(widget.scrollOffset / itemHeight));
        const int last = std::min(count, first + static_cast<int>((widget.h - itemHeight) / itemHeight) + 2);
        auto* delegateData = widget.delegate ? static_cast<CtDelegateData*>(objectPtr(widget.delegate)->data) : nullptr;

        for (int row = first; row < last; ++row) {
            const float y = widget.y + itemHeight + static_cast<float>(row) * itemHeight - widget.scrollOffset;
            if (y + itemHeight < widget.y + itemHeight || y > widget.y + widget.h) continue;
            for (int column = 0; column < columns; ++column) {
                const float x = widget.x + static_cast<float>(column) * columnWidth;
                const bool selected = row == widget.currentRow && column == widget.currentColumn;
                pushRect(out, x, y, columnWidth - 2.0f, itemHeight - 2.0f,
                         viewWidth, viewHeight,
                         selected ? 0.25f : 0.13f, selected ? 0.52f : 0.17f,
                         selected ? 0.85f : 0.25f, 1.0f);
                if (!font) continue;
                char buffer[256]{};
                float cr = 0.95f, cg = 0.97f, cb = 1.0f;
                if (delegateData && delegateData->display) {
                    delegateData->display(widget.model, ct_model_index(row, column),
                                          buffer, sizeof(buffer), &cr, &cg, &cb, delegateData->user);
                } else {
                    const char* text = ct_model_data(widget.model, ct_model_index(row, column), CT_DISPLAY_ROLE);
                    if (text) {
                        std::snprintf(buffer, sizeof(buffer), "%s", text);
                    }
                }
                fontBuildText(font, buffer, x + 6.0f, y + 2.0f, cr, cg, cb, 1.0f,
                              viewWidth, viewHeight, false,
                              columnWidth - 12.0f, itemHeight - 2.0f, CT_TEXT_LEFT, false, out);
            }
        }
    } else if (widget.type == CT_WIDGET_LIST_VIEW && widget.model) {
        const CtFontImpl* font = widget.context ? widget.context->font : nullptr;
        const float itemHeight = font ? font->pixelHeight * 1.6f : 28.0f;
        const int count = ct_model_row_count(widget.model);
        const int first = std::max(0, static_cast<int>(widget.scrollOffset / itemHeight));
        const int last = std::min(count, first + static_cast<int>(widget.h / itemHeight) + 1);
        for (int row = first; row < last; ++row) {
            const float y = widget.y + static_cast<float>(row) * itemHeight - widget.scrollOffset;
            if (y + itemHeight < widget.y || y > widget.y + widget.h) continue;
            const bool selected = row == widget.currentRow;
            pushRect(out, widget.x, y, widget.w, itemHeight - 2.0f,
                     viewWidth, viewHeight,
                     selected ? 0.25f : 0.12f, selected ? 0.52f : 0.16f,
                     selected ? 0.85f : 0.24f, 1.0f);
            const char* text = ct_model_data(widget.model, ct_model_index(row, 0), CT_DISPLAY_ROLE);
            if (text && font) {
                fontBuildText(font, text, widget.x + 8.0f, y + 3.0f,
                              0.95f, 0.97f, 1.0f, 1.0f, viewWidth, viewHeight, false,
                              widget.w - 16.0f, itemHeight - 4.0f, CT_TEXT_LEFT, false, out);
            }
        }
    } else if (widget.type == CT_WIDGET_COMBO && widget.expanded) {
        const float itemHeight = widget.context && widget.context->font
                                 ? widget.context->font->pixelHeight * 1.4f : 24.0f;
        for (size_t i = 0; i < widget.items.size(); ++i) {
            pushRect(out, widget.x, widget.y + widget.h + static_cast<float>(i) * itemHeight,
                     widget.w, itemHeight, viewWidth, viewHeight,
                     static_cast<int>(i) == widget.selectedIndex ? 0.25f : 0.16f,
                     static_cast<int>(i) == widget.selectedIndex ? 0.50f : 0.20f,
                     static_cast<int>(i) == widget.selectedIndex ? 0.80f : 0.28f, 1.0f);
        }
    }

    const bool editable = widget.type == CT_WIDGET_TEXTBOX || widget.type == CT_WIDGET_TEXTAREA;
    std::string displayText = widget.text;
    if (editable && displayText.empty() && !widget.placeholder.empty()) displayText = widget.placeholder;
    else if (editable && widget.password && !displayText.empty()) displayText.assign(displayText.size(), '*');
    if (widget.type == CT_WIDGET_COMBO && widget.selectedIndex >= 0 &&
        widget.selectedIndex < static_cast<int>(widget.items.size())) {
        displayText = widget.items[static_cast<size_t>(widget.selectedIndex)];
    }
    const float textX = widget.x + ((widget.type == CT_WIDGET_CHECKBOX ||
                                     widget.type == CT_WIDGET_RADIO_BUTTON) ? 28.0f : 6.0f);
    if (!displayText.empty() && widget.context && widget.context->font) {
        const CtFontImpl* font = widget.context->font;
        fontBuildText(font, displayText.c_str(), textX, widget.y + 6.0f,
                      textR, textG, textB, textA,
                      viewWidth, viewHeight, false,
                      widget.w - 12.0f, font->pixelHeight * 1.3f,
                      widget.textAlign, widget.textWrap || widget.type == CT_WIDGET_TEXTAREA, out);
        if (widget.type == CT_WIDGET_COMBO && widget.expanded && widget.context->font) {
            const CtFontImpl* font = widget.context->font;
            const float itemHeight = font->pixelHeight * 1.4f;
            for (size_t i = 0; i < widget.items.size(); ++i) {
                fontBuildText(font, widget.items[i].c_str(), widget.x + 8.0f,
                              widget.y + widget.h + static_cast<float>(i) * itemHeight + 2.0f,
                              0.95f, 0.97f, 1.0f, 1.0f, viewWidth, viewHeight, false,
                              widget.w - 16.0f, itemHeight, CT_TEXT_LEFT, false, out);
            }
        }
    }

}

namespace {

void clearHover(Widget& widget) {
    widget.hovered = false;
    for (auto* child : widget.children) clearHover(*child);
}

CtSignal signalFor(CtEventType type) {
    switch (type) {
    case CT_EVENT_MOUSE_UP: return CT_SIGNAL_CLICKED;
    case CT_EVENT_RESIZE:   return CT_SIGNAL_RESIZED;
    case CT_EVENT_CLOSE:    return CT_SIGNAL_CLOSED;
    default:                return CT_SIGNAL_COUNT;
    }
}

void clearFocus(Context& context, Widget* focused) {
    for (auto* widget : context.widgets) widget->focused = (widget == focused);
    context.root.focused = (&context.root == focused);
}

Widget* scrollAncestor(Widget* widget) {
    while (widget) {
        if (widget->type == CT_WIDGET_SCROLL) return widget;
        widget = widget->parent;
    }
    return nullptr;
}

void updateSlider(Widget& widget, float px) {
    if (widget.w <= 0.0f) return;
    widget.value = std::max(0.0f, std::min(1.0f, (px - widget.x) / widget.w));
}

void updateSplitter(Widget& widget, float px, float py) {
    const float handle = std::max(1.0f, widget.handleSize);
    const float total = widget.horizontal ? widget.h : widget.w;
    const float available = std::max(1.0f, total - handle);
    const float offset = widget.horizontal
        ? (py - widget.y - handle * 0.5f)
        : (px - widget.x - handle * 0.5f);
    widget.value = std::max(0.0f, std::min(1.0f, offset / available));
}

} // namespace

} // namespace cetus::ui

namespace {
void destroyRootWidgetData(void*) {
    // The root Widget is embedded in CtUiContextImpl; its owner deletes it.
}

void destroyWidgetData(void* data) {
    auto* widget = static_cast<cetus::ui::Widget*>(data);
    if (widget->parent) {
        auto& siblings = widget->parent->children;
        siblings.erase(std::remove(siblings.begin(), siblings.end(), widget), siblings.end());
    }
    auto& list = widget->context->widgets;
    list.erase(std::remove(list.begin(), list.end(), widget), list.end());
    delete widget;
}
} // namespace

// ---- C ABI ----
extern "C" {

CtUiContext ct_ui_create(CtWindow window, CtDevice device) {
    auto* impl = new CtUiContextImpl();
    impl->context.windowHandle = window;
    impl->context.device = device;
    impl->context.style = reinterpret_cast<CtStyleImpl*>(ct_app_instance()
        ? ct_app_style(ct_app_instance()) : nullptr);
    impl->context.flipTextV = ct_device_backend(device) == CT_BACKEND_VULKAN;
    impl->context.window = cetus::ui::getWindowInternal(window);
    impl->context.root.context = &impl->context;
    impl->context.root.name = "root";
    impl->context.root.object = ct_object_createInternal(
        nullptr, "root", CtObjectKind::Widget, &impl->context.root, &destroyRootWidgetData);
    ct_object_set_class(impl->context.root.object, "CtWidget");
    const unsigned char white[4] = { 255, 255, 255, 255 };
    if (device) ct_texture_create(device, 1, 1, white, &impl->context.texture);
    return impl;
}

void ct_ui_destroy(CtUiContext context) {
    if (!context) return;
    if (context->context.texture) ct_texture_destroy(context->context.texture);
    while (!context->context.widgets.empty()) {
        auto* widget = context->context.widgets.front();
        ct_object_destroy(widget->object);
    }
    ct_object_destroy(context->context.root.object);
    delete context;
}

CtFont ct_font_create(CtDevice device, const char* ttfPath, float pixelSize) {
    return reinterpret_cast<CtFont>(fontCreate(device, ttfPath, pixelSize));
}

int ct_font_supports(const char* path) {
    if (!path) return 0;
    CtFontImpl* font = fontCreate(nullptr, path, 16.0f);
    if (!font) return 0;
    fontDestroy(font);
    return 1;
}

void ct_font_destroy(CtFont font) {
    fontDestroy(reinterpret_cast<CtFontImpl*>(font));
}

void ct_ui_set_font(CtUiContext context, CtFont font) {
    if (!context) return;
    auto* impl = reinterpret_cast<CtFontImpl*>(font);
    context->context.font = impl;
    CtTexture texture = impl && impl->texture ? impl->texture : nullptr;
    if (!texture && context->context.device) {
        const unsigned char white[4] = { 255, 255, 255, 255 };
        ct_texture_create(context->context.device, 1, 1, white, &texture);
    }
    if (context->context.texture && context->context.texture != texture) {
        ct_texture_destroy(context->context.texture);
    }
    context->context.texture = texture;
}

CtWidget ct_ui_root(CtUiContext context) {
    return context ? context->context.root.object : nullptr;
}

void ct_ui_process_events(CtUiContext context) {
    if (!context || !context->context.window) return;
    cetus::WindowEvent windowEvent;
    while (context->context.window->popEvent(windowEvent)) {
        cetus::ui::Context& ctx = context->context;
        CtEvent event{};
        event.type = cetus::ui::mapEventType(windowEvent.type);
        event.x = windowEvent.x;
        event.y = windowEvent.y;
        event.key = windowEvent.key;
        event.delta = windowEvent.delta;
        event.width = windowEvent.width;
        event.height = windowEvent.height;

        cetus::ui::Widget* target = nullptr;
        if (event.type == CT_EVENT_MOUSE_MOVE) {
            cetus::ui::clearHover(ctx.root);
            target = cetus::ui::hitTest(ctx.root, event.x, event.y);
            if (target) target->hovered = true;
            if (ctx.pressedTarget && ctx.pressedTarget->type == CT_WIDGET_SLIDER) {
                cetus::ui::updateSlider(*ctx.pressedTarget, event.x);
                ct_object_emit(ctx.pressedTarget->object, CT_SIGNAL_VALUE_CHANGED);
                target = ctx.pressedTarget;
            }
            if (ctx.pressedTarget && ctx.pressedTarget->type == CT_WIDGET_SPLITTER) {
                cetus::ui::updateSplitter(*ctx.pressedTarget, event.x, event.y);
                ct_object_emit(ctx.pressedTarget->object, CT_SIGNAL_VALUE_CHANGED);
                target = ctx.pressedTarget;
            }
        } else if (event.type == CT_EVENT_MOUSE_DOWN) {
            target = cetus::ui::hitTest(ctx.root, event.x, event.y);
            ctx.pressedTarget = target;
            if (target) {
                target->pressed = true;
                cetus::ui::clearFocus(ctx, target);
                if (target->type == CT_WIDGET_SLIDER) {
                    cetus::ui::updateSlider(*target, event.x);
                    ct_object_emit(target->object, CT_SIGNAL_VALUE_CHANGED);
                }
                if (target->type == CT_WIDGET_SPLITTER) {
                    cetus::ui::updateSplitter(*target, event.x, event.y);
                    ct_object_emit(target->object, CT_SIGNAL_VALUE_CHANGED);
                }
                if (target->type == CT_WIDGET_CHECKBOX) {
                    target->checked = !target->checked;
                    ct_object_emit(target->object, CT_SIGNAL_TOGGLED);
                }
                if (target->type == CT_WIDGET_TREE_VIEW && target->model) {
                    const float itemHeight = ctx.font ? ctx.font->pixelHeight * 1.5f : 26.0f;
                    const auto rows = cetus::ui::flattenTree(target->model);
                    const int index = static_cast<int>(
                        (event.y - target->y - itemHeight + target->scrollOffset) / itemHeight);
                    if (index >= 0 && index < static_cast<int>(rows.size())) {
                        const auto& row = rows[static_cast<size_t>(index)];
                        const float indent = static_cast<float>(row.depth) * 16.0f;
                        if (row.hasChildren && event.x >= target->x + indent + 6.0f &&
                            event.x <= target->x + indent + 14.0f) {
                            ct_model_set_expanded(target->model, row.index, row.expanded ? 0 : 1);
                        } else {
                            target->currentRow = index;
                            target->currentIndex = row.index;
                            ct_object_emit(target->object, CT_SIGNAL_SELECTION_CHANGED);
                        }
                    }
                }
                if (target->type == CT_WIDGET_TABLE_VIEW && target->model) {
                    const float itemHeight = ctx.font ? ctx.font->pixelHeight * 1.5f : 26.0f;
                    const int columns = std::max(1, ct_model_column_count(target->model));
                    const float columnWidth = target->w / static_cast<float>(columns);
                    const int rows = ct_model_row_count(target->model);
                    int column = static_cast<int>((event.x - target->x) / columnWidth);
                    int row = static_cast<int>((event.y - target->y - itemHeight + target->scrollOffset) / itemHeight);
                    column = std::max(0, std::min(columns - 1, column));
                    row = std::max(0, std::min(rows - 1, row));
                    target->currentColumn = column;
                    target->currentRow = row;
                    ct_object_emit(target->object, CT_SIGNAL_SELECTION_CHANGED);
                }
                if (target->type == CT_WIDGET_RADIO_BUTTON) {
                    target->checked = true;
                    if (target->parent) {
                        for (auto* sibling : target->parent->children) {
                            if (sibling != target && sibling->type == CT_WIDGET_RADIO_BUTTON) {
                                sibling->checked = false;
                            }
                        }
                    }
                    ct_object_emit(target->object, CT_SIGNAL_TOGGLED);
                }
                if (target->type == CT_WIDGET_TAB_WIDGET && !target->tabLabels.empty()) {
                    const float tabWidth = target->w / static_cast<float>(target->tabLabels.size());
                    int index = static_cast<int>((event.x - target->x) / tabWidth);
                    index = std::max(0, std::min(static_cast<int>(target->tabLabels.size()) - 1, index));
                    target->currentTab = index;
                    ct_object_emit(target->object, CT_SIGNAL_CURRENT_INDEX_CHANGED);
                }
                if (target->type == CT_WIDGET_LIST_VIEW && target->model) {
                    const float itemHeight = ctx.font ? ctx.font->pixelHeight * 1.6f : 28.0f;
                    const int count = ct_model_row_count(target->model);
                    int row = static_cast<int>((event.y - target->y + target->scrollOffset) / itemHeight);
                    row = std::max(0, std::min(count - 1, row));
                    target->currentRow = row;
                    ct_object_emit(target->object, CT_SIGNAL_SELECTION_CHANGED);
                }
                if (target->type == CT_WIDGET_COMBO) {
                    target->expanded = !target->expanded;
                    if (target->expanded && !target->items.empty()) {
                        const float itemHeight = ctx.font ? ctx.font->pixelHeight * 1.4f : 24.0f;
                        const int index = static_cast<int>((event.y - target->y - target->h) / itemHeight);
                        if (index >= 0 && index < static_cast<int>(target->items.size())) {
                            target->selectedIndex = index;
                            target->expanded = false;
                            ct_object_emit(target->object, CT_SIGNAL_CURRENT_INDEX_CHANGED);
                        }
                    }
                }
            }
        } else if (event.type == CT_EVENT_MOUSE_UP) {
            target = ctx.pressedTarget;
            if (target) {
                target->pressed = false;
                ctx.pressedTarget = nullptr;
            }
        } else if (event.type == CT_EVENT_MOUSE_WHEEL) {
            target = cetus::ui::hitTest(ctx.root, event.x, event.y);
            if (target && (target->type == CT_WIDGET_LIST_VIEW ||
                           target->type == CT_WIDGET_TABLE_VIEW ||
                           target->type == CT_WIDGET_TREE_VIEW)) {
                const float itemHeight = ctx.font ? ctx.font->pixelHeight * 1.6f : 28.0f;
                target->scrollOffset = std::max(0.0f,
                    target->scrollOffset - static_cast<float>(event.delta) / 120.0f * itemHeight);
            } else if (auto* scroll = cetus::ui::scrollAncestor(target)) {
                scroll->scrollOffset = std::max(0.0f,
                    scroll->scrollOffset - static_cast<float>(event.delta) / 120.0f * 40.0f);
                target = scroll;
            } else {
                target = &ctx.root;
            }
        } else if (event.type == CT_EVENT_TEXT_INPUT) {
            target = &ctx.root;
            for (auto* widget : ctx.widgets) {
                if (widget->focused && (widget->type == CT_WIDGET_TEXTBOX || widget->type == CT_WIDGET_TEXTAREA)) { target = widget; break; }
            }
            if (target != &ctx.root && !target->readOnly && event.key >= 32 && event.key < 127 &&
                target->text.size() < target->maxLength) {
                target->cursor = std::min<uint32_t>(target->cursor, static_cast<uint32_t>(target->text.size()));
                target->text.insert(target->text.begin() + target->cursor, static_cast<char>(event.key));
                ++target->cursor;
                ct_object_emit(target->object, CT_SIGNAL_TEXT_CHANGED);
            }
        } else if (event.type == CT_EVENT_KEY_DOWN) {
            target = &ctx.root;
            for (auto* widget : ctx.widgets) {
                if (widget->focused && (widget->type == CT_WIDGET_TEXTBOX || widget->type == CT_WIDGET_TEXTAREA)) { target = widget; break; }
            }
            if (target != &ctx.root && !target->readOnly && event.key == 8 && !target->text.empty() && target->cursor > 0) {
                target->cursor = std::min<uint32_t>(target->cursor, static_cast<uint32_t>(target->text.size()));
                if (target->cursor > 0) {
                    target->text.erase(target->text.begin() + target->cursor - 1);
                    --target->cursor;
                    ct_object_emit(target->object, CT_SIGNAL_TEXT_CHANGED);
                }
            }
        } else {
            target = &ctx.root;
        }

        if (target && target->handler) {
            target->handler(target->object, &event, target->user);
        }
        if (target) {
            const CtSignal signal = cetus::ui::signalFor(event.type);
            if (signal != CT_SIGNAL_COUNT) ct_object_emit(target->object, signal);
        }
    }
}

void ct_ui_layout(CtUiContext context) {
    if (!context) return;
    uint32_t width = 0, height = 0;
    if (context->context.windowHandle) {
        width = ct_window_width(context->context.windowHandle);
        height = ct_window_height(context->context.windowHandle);
    }
    cetus::ui::arrange(context->context.root, 0.0f, 0.0f,
                       static_cast<float>(width), static_cast<float>(height));
    for (auto* widget : context->context.widgets) {
        if (widget->type != CT_WIDGET_TAB_WIDGET) continue;
        for (size_t i = 0; i < widget->children.size(); ++i) {
            widget->children[i]->visible = static_cast<int>(i) == widget->currentTab;
        }
    }
}

CtResult ct_ui_render(CtUiContext context, CtSwapchain swapchain, CtPipeline pipeline) {
    if (!context || !swapchain || !pipeline) return CT_ERR_INVALID_ARGUMENT;
    uint32_t width = 0, height = 0;
    ct_swapchain_get_size(swapchain, &width, &height);
    const float viewW = static_cast<float>(width);
    const float viewH = static_cast<float>(height);

    struct Renderer {
        CtSwapchain swapchain;
        CtPipeline pipeline;
        CtTexture texture;
        float viewW;
        float viewH;
        std::vector<const cetus::ui::Widget*> deferred;

        void drawOne(const cetus::ui::Widget& widget) {
            if (!widget.visible) return;
            std::vector<CtVertex> vertices;
            cetus::ui::renderTree(widget, vertices, viewW, viewH);
            if (!vertices.empty()) {
                ct_bind_texture(swapchain, texture);
                ct_draw_vertices(swapchain, pipeline, vertices.data(),
                                 static_cast<uint32_t>(vertices.size()));
            }
            if (widget.type == CT_WIDGET_VIEWPORT_3D && widget.viewportTexture) {
                const float pad = std::max(0.0f, widget.padding);
                const float vx = widget.x + pad;
                const float vy = widget.y + pad;
                const float vw = std::max(0.0f, widget.w - pad * 2.0f);
                const float vh = std::max(0.0f, widget.h - pad * 2.0f);
                if (vw > 0.0f && vh > 0.0f) {
                    const float x0 = (vx / viewW) * 2.0f - 1.0f;
                    const float x1 = ((vx + vw) / viewW) * 2.0f - 1.0f;
                    const float y0 = 1.0f - (vy / viewH) * 2.0f;
                    const float y1 = 1.0f - ((vy + vh) / viewH) * 2.0f;
                    const CtVertex viewport[6] = {
                        { x0, y0, 1.f, 1.f, 1.f, 1.f, 0.f, 0.f },
                        { x1, y0, 1.f, 1.f, 1.f, 1.f, 1.f, 0.f },
                        { x1, y1, 1.f, 1.f, 1.f, 1.f, 1.f, 1.f },
                        { x0, y0, 1.f, 1.f, 1.f, 1.f, 0.f, 0.f },
                        { x1, y1, 1.f, 1.f, 1.f, 1.f, 1.f, 1.f },
                        { x0, y1, 1.f, 1.f, 1.f, 1.f, 0.f, 1.f },
                    };
                    ct_set_scissor(swapchain, vx, vy, vw, vh);
                    ct_bind_texture(swapchain, widget.viewportTexture);
                    ct_draw_vertices(swapchain, pipeline, viewport, 6);
                    ct_clear_scissor(swapchain);
                }
            }
        }

        void draw(const cetus::ui::Widget& widget) {
            if (!widget.visible) return;
            const bool clip = widget.type == CT_WIDGET_SCROLL;
            if (clip) ct_set_scissor(swapchain, widget.x, widget.y, widget.w, widget.h);

            if (widget.type == CT_WIDGET_COMBO && widget.expanded) {
                deferred.push_back(&widget);
            } else {
                drawOne(widget);
            }
            for (auto* child : widget.children) draw(*child);
            if (clip) ct_clear_scissor(swapchain);
        }
    };

    Renderer renderer{ swapchain, pipeline, context->context.texture, viewW, viewH };
    renderer.draw(context->context.root);
    for (auto* widget : renderer.deferred) renderer.drawOne(*widget);
    return CT_OK;
}

CtWidget ct_widget_create(CtUiContext context, const char* name) {
    if (!context) return nullptr;
    auto* widget = new cetus::ui::Widget();
    widget->context = &context->context;
    widget->name = name ? name : "widget";
    widget->object = ct_object_createInternal(nullptr, widget->name.c_str(),
        CtObjectKind::Widget, widget, &destroyWidgetData);
    ct_object_set_class(widget->object, "CtWidget");
    context->context.widgets.push_back(widget);
    return widget->object;
}

void ct_widget_destroy(CtWidget widget) {
    if (!widget) return;
    ct_object_destroy(widget);
}

static cetus::ui::Widget* widgetPtr(CtWidget widget) {
    if (!widget) return nullptr;
    auto* object = objectPtr(widget);
    if (object->kind != CtObjectKind::Widget) return nullptr;
    return static_cast<cetus::ui::Widget*>(object->data);
}

void ct_widget_set_parent(CtWidget widget, CtWidget parent) {
    auto* w = widgetPtr(widget);
    if (!w || !w->context) return;
    if (w->parent) {
        auto& old = w->parent->children;
        old.erase(std::remove(old.begin(), old.end(), w), old.end());
    }
    auto* p = parent ? widgetPtr(parent) : &w->context->root;
    w->parent = p;
    if (p) p->children.push_back(w);
    ct_object_set_parent(widget, p ? p->object : nullptr);
}

void ct_widget_add_child(CtWidget parent, CtWidget child) {
    ct_widget_set_parent(child, parent);
}

const char* ct_widget_name(CtWidget widget) {
    auto* w = widgetPtr(widget);
    return w ? w->name.c_str() : nullptr;
}

CtWidget ct_widget_parent(CtWidget widget) {
    auto* w = widgetPtr(widget);
    return w && w->parent ? w->parent->object : nullptr;
}

uint32_t ct_widget_child_count(CtWidget widget) {
    auto* w = widgetPtr(widget);
    return w ? static_cast<uint32_t>(w->children.size()) : 0;
}

CtWidget ct_widget_child_at(CtWidget widget, uint32_t index) {
    auto* w = widgetPtr(widget);
    if (!w || index >= w->children.size()) return nullptr;
    return w->children[index]->object;
}

void ct_widget_set_bounds(CtWidget widget, float x, float y, float width, float height) {
    auto* w = widgetPtr(widget);
    if (!w) return;
    w->x = x; w->y = y; w->w = width; w->h = height;
}

void ct_widget_get_bounds(CtWidget widget, float* x, float* y, float* width, float* height) {
    auto* w = widgetPtr(widget);
    if (!w) return;
    if (x) *x = w->x;
    if (y) *y = w->y;
    if (width) *width = w->w;
    if (height) *height = w->h;
}

void ct_widget_set_color(CtWidget widget, float r, float g, float b, float a) {
    auto* w = widgetPtr(widget);
    if (!w) return;
    w->r = r; w->g = g; w->b = b; w->a = a;
    w->colorSet = true;
}

void ct_widget_set_visible(CtWidget widget, int visible) {
    auto* w = widgetPtr(widget);
    if (w) w->visible = visible != 0;
}

void ct_widget_set_layout(CtWidget widget, CtLayoutMode mode, float padding, float spacing) {
    auto* w = widgetPtr(widget);
    if (!w) return;
    w->layoutMode = mode;
    w->padding = padding;
    w->spacing = spacing;
}

void ct_widget_set_flex(CtWidget widget, float flex) {
    auto* w = widgetPtr(widget);
    if (w) w->flex = flex;
}

void ct_widget_set_handler(CtWidget widget, CtWidgetEventHandler handler, void* user) {
    auto* w = widgetPtr(widget);
    if (!w) return;
    w->handler = handler;
    w->user = user;
}

void ct_widget_set_text(CtWidget widget, const char* text, float r, float g, float b, float a) {
    auto* w = widgetPtr(widget);
    if (!w) return;
    w->text = text ? text : "";
    w->textR = r; w->textG = g; w->textB = b; w->textA = a;
    ct_object_set_property(widget, "text", w->text.c_str());
    ct_object_emit(widget, CT_SIGNAL_TEXT_CHANGED);
}

int ct_widget_connect(CtWidget widget, CtSignal signal, CtSlot slot, void* user) {
    return ct_object_connect(widget, signal, nullptr, slot, user);
}

void ct_widget_set_text_layout(CtWidget widget, CtTextAlign align, int wrap) {
    auto* w = widgetPtr(widget);
    if (!w) return;
    w->textAlign = align;
    w->textWrap = wrap != 0;
}

int ct_widget_is_hovered(CtWidget widget) {
    auto* w = widgetPtr(widget);
    return w && w->hovered ? 1 : 0;
}

int ct_widget_is_pressed(CtWidget widget) {
    auto* w = widgetPtr(widget);
    return w && w->pressed ? 1 : 0;
}

int ct_widget_is_focused(CtWidget widget) {
    auto* w = widgetPtr(widget);
    return w && w->focused ? 1 : 0;
}

void ct_widget_set_type(CtWidget widget, CtWidgetType type) {
    auto* w = widgetPtr(widget);
    if (!w) return;
    if (type == CT_WIDGET_SPLITTER && w->type != CT_WIDGET_SPLITTER) w->value = 0.5f;
    w->type = type;
}

CtWidgetType ct_widget_type(CtWidget widget) {
    auto* w = widgetPtr(widget);
    return w ? w->type : CT_WIDGET_PANEL;
}

float ct_slider_value(CtWidget widget) {
    auto* w = widgetPtr(widget);
    return w ? w->value : 0.0f;
}

void ct_slider_set_value(CtWidget widget, float value) {
    auto* w = widgetPtr(widget);
    if (!w) return;
    w->value = std::max(0.0f, std::min(1.0f, value));
    ct_object_set_property(widget, "value", std::to_string(w->value).c_str());
    ct_object_emit(widget, CT_SIGNAL_VALUE_CHANGED);
}

const char* ct_textbox_text(CtWidget widget) {
    auto* w = widgetPtr(widget);
    return w ? w->text.c_str() : nullptr;
}

void ct_textbox_set_text(CtWidget widget, const char* text) {
    auto* w = widgetPtr(widget);
    if (!w) return;
    w->text = text ? text : "";
    if (w->text.size() > w->maxLength) w->text.resize(w->maxLength);
    w->cursor = std::min<uint32_t>(w->cursor, static_cast<uint32_t>(w->text.size()));
    ct_object_set_property(widget, "text", w->text.c_str());
    ct_object_emit(widget, CT_SIGNAL_TEXT_CHANGED);
}

void ct_textbox_set_read_only(CtWidget widget, int read_only) {
    auto* w = widgetPtr(widget);
    if (w) w->readOnly = read_only != 0;
}

int ct_textbox_read_only(CtWidget widget) {
    auto* w = widgetPtr(widget);
    return w && w->readOnly ? 1 : 0;
}

void ct_textbox_set_placeholder(CtWidget widget, const char* text) {
    auto* w = widgetPtr(widget);
    if (w) w->placeholder = text ? text : "";
}

const char* ct_textbox_placeholder(CtWidget widget) {
    auto* w = widgetPtr(widget);
    return w ? w->placeholder.c_str() : nullptr;
}

void ct_textbox_set_max_length(CtWidget widget, uint32_t max_length) {
    auto* w = widgetPtr(widget);
    if (!w) return;
    w->maxLength = max_length;
    if (w->text.size() > max_length) w->text.resize(max_length);
    w->cursor = std::min<uint32_t>(w->cursor, static_cast<uint32_t>(w->text.size()));
}

uint32_t ct_textbox_max_length(CtWidget widget) {
    auto* w = widgetPtr(widget);
    return w ? w->maxLength : 0;
}

void ct_textbox_set_password(CtWidget widget, int password) {
    auto* w = widgetPtr(widget);
    if (w) w->password = password != 0;
}

int ct_textbox_password(CtWidget widget) {
    auto* w = widgetPtr(widget);
    return w && w->password ? 1 : 0;
}

void ct_textbox_set_cursor(CtWidget widget, uint32_t cursor) {
    auto* w = widgetPtr(widget);
    if (w) w->cursor = std::min<uint32_t>(cursor, static_cast<uint32_t>(w->text.size()));
}

uint32_t ct_textbox_cursor(CtWidget widget) {
    auto* w = widgetPtr(widget);
    return w ? w->cursor : 0;
}

void ct_textbox_set_selection(CtWidget widget, uint32_t start, uint32_t end) {
    auto* w = widgetPtr(widget);
    if (!w) return;
    const uint32_t length = static_cast<uint32_t>(w->text.size());
    start = std::min(start, length);
    end = std::min(end, length);
    w->selectionAnchor = start;
    w->cursor = end;
}

uint32_t ct_textbox_selection_start(CtWidget widget) {
    auto* w = widgetPtr(widget);
    if (!w) return 0;
    return std::min(w->selectionAnchor, w->cursor);
}

uint32_t ct_textbox_selection_end(CtWidget widget) {
    auto* w = widgetPtr(widget);
    if (!w) return 0;
    return std::max(w->selectionAnchor, w->cursor);
}

void ct_textbox_select_all(CtWidget widget) {
    auto* w = widgetPtr(widget);
    if (!w) return;
    w->selectionAnchor = 0;
    w->cursor = static_cast<uint32_t>(w->text.size());
}

void ct_textbox_copy(CtWidget widget) {
    auto* w = widgetPtr(widget);
    CtApplication app = ct_app_instance();
    if (!w || !app || w->text.empty()) return;
    const uint32_t start = std::min(w->selectionAnchor, w->cursor);
    const uint32_t end = std::max(w->selectionAnchor, w->cursor);
    if (start == end) return;
    ct_app_set_clipboard(app, w->text.substr(start, end - start).c_str());
}

void ct_textbox_cut(CtWidget widget) {
    auto* w = widgetPtr(widget);
    if (!w || w->readOnly) return;
    ct_textbox_copy(widget);
    const uint32_t start = std::min(w->selectionAnchor, w->cursor);
    const uint32_t end = std::max(w->selectionAnchor, w->cursor);
    if (start != end) {
        w->text.erase(start, end - start);
        w->cursor = start;
        w->selectionAnchor = start;
        ct_object_emit(widget, CT_SIGNAL_TEXT_CHANGED);
    }
}

void ct_textbox_paste(CtWidget widget) {
    auto* w = widgetPtr(widget);
    CtApplication app = ct_app_instance();
    if (!w || w->readOnly || !app) return;
    const char* clipboard = ct_app_clipboard(app);
    if (!clipboard || !*clipboard) return;
    const uint32_t start = std::min(w->selectionAnchor, w->cursor);
    const uint32_t end = std::max(w->selectionAnchor, w->cursor);
    if (start != end) w->text.erase(start, end - start);
    w->text.insert(start, clipboard);
    w->cursor = start + static_cast<uint32_t>(std::strlen(clipboard));
    w->selectionAnchor = w->cursor;
    if (w->text.size() > w->maxLength) w->text.resize(w->maxLength);
    w->cursor = std::min<uint32_t>(w->cursor, static_cast<uint32_t>(w->text.size()));
    w->selectionAnchor = w->cursor;
    ct_object_emit(widget, CT_SIGNAL_TEXT_CHANGED);
}

float ct_scroll_offset(CtWidget widget) {
    auto* w = widgetPtr(widget);
    return w ? w->scrollOffset : 0.0f;
}

void ct_scroll_set_offset(CtWidget widget, float offset) {
    auto* w = widgetPtr(widget);
    if (w) w->scrollOffset = std::max(0.0f, offset);
}

int ct_checkbox_checked(CtWidget widget) {
    auto* w = widgetPtr(widget);
    return w && w->checked ? 1 : 0;
}

void ct_checkbox_set_checked(CtWidget widget, int checked) {
    auto* w = widgetPtr(widget);
    if (!w) return;
    w->checked = checked != 0;
    ct_object_set_property(widget, "checked", w->checked ? "1" : "0");
    ct_object_emit(widget, CT_SIGNAL_TOGGLED);
}

float ct_progress_value(CtWidget widget) {
    auto* w = widgetPtr(widget);
    return w ? w->value : 0.0f;
}

void ct_progress_set_value(CtWidget widget, float value) {
    auto* w = widgetPtr(widget);
    if (!w) return;
    w->value = std::max(0.0f, std::min(1.0f, value));
    ct_object_set_property(widget, "value", std::to_string(w->value).c_str());
    ct_object_emit(widget, CT_SIGNAL_VALUE_CHANGED);
}

void ct_combo_add_item(CtWidget widget, const char* item) {
    auto* w = widgetPtr(widget);
    if (w && item) w->items.push_back(item);
}

int ct_combo_item_count(CtWidget widget) {
    auto* w = widgetPtr(widget);
    return w ? static_cast<int>(w->items.size()) : 0;
}

int ct_combo_selected(CtWidget widget) {
    auto* w = widgetPtr(widget);
    return w ? w->selectedIndex : -1;
}

void ct_combo_set_selected(CtWidget widget, int index) {
    auto* w = widgetPtr(widget);
    if (!w) return;
    w->selectedIndex = (index >= 0 && index < static_cast<int>(w->items.size())) ? index : -1;
    ct_object_set_property(widget, "selectedIndex", std::to_string(w->selectedIndex).c_str());
    ct_object_emit(widget, CT_SIGNAL_CURRENT_INDEX_CHANGED);
}

CtModelIndex ct_tree_view_current_index(CtWidget view) {
    auto* w = widgetPtr(view);
    return w ? w->currentIndex : CtModelIndex{ -1, -1, nullptr };
}

int ct_radio_checked(CtWidget widget) {
    auto* w = widgetPtr(widget);
    return w && w->checked ? 1 : 0;
}

void ct_radio_set_checked(CtWidget widget, int checked) {
    auto* w = widgetPtr(widget);
    if (!w) return;
    w->checked = checked != 0;
    ct_object_set_property(widget, "checked", w->checked ? "1" : "0");
}

void ct_tab_widget_add_tab(CtWidget widget, const char* label) {
    auto* w = widgetPtr(widget);
    if (w && label) w->tabLabels.push_back(label);
}

int ct_tab_widget_tab_count(CtWidget widget) {
    auto* w = widgetPtr(widget);
    return w ? static_cast<int>(w->tabLabels.size()) : 0;
}

int ct_tab_widget_current_index(CtWidget widget) {
    auto* w = widgetPtr(widget);
    return w ? w->currentTab : 0;
}

void ct_tab_widget_set_current_index(CtWidget widget, int index) {
    auto* w = widgetPtr(widget);
    if (!w || w->tabLabels.empty()) return;
    w->currentTab = std::max(0, std::min(static_cast<int>(w->tabLabels.size()) - 1, index));
    ct_object_emit(widget, CT_SIGNAL_CURRENT_INDEX_CHANGED);
}

void ct_splitter_set_horizontal(CtWidget widget, int horizontal) {
    auto* w = widgetPtr(widget);
    if (w) w->horizontal = horizontal != 0;
}

void ct_splitter_set_handle_size(CtWidget widget, float size) {
    auto* w = widgetPtr(widget);
    if (w) w->handleSize = std::max(1.0f, size);
}

void ct_splitter_set_position(CtWidget widget, float position) {
    auto* w = widgetPtr(widget);
    if (!w || w->type != CT_WIDGET_SPLITTER) return;
    w->value = std::max(0.0f, std::min(1.0f, position));
    ct_object_emit(widget, CT_SIGNAL_VALUE_CHANGED);
}

float ct_splitter_position(CtWidget widget) {
    auto* w = widgetPtr(widget);
    return w && w->type == CT_WIDGET_SPLITTER ? w->value : 0.0f;
}

void ct_viewport3d_set_texture(CtWidget widget, CtTexture texture) {
    auto* w = widgetPtr(widget);
    if (!w || w->type != CT_WIDGET_VIEWPORT_3D) return;
    w->viewportTexture = texture;
}

void ct_viewport3d_set_render_target(CtWidget widget, CtRenderTarget target) {
    auto* w = widgetPtr(widget);
    if (!w || w->type != CT_WIDGET_VIEWPORT_3D) return;
    w->viewportTexture = target ? ct_render_target_texture(target) : nullptr;
}

CtTexture ct_viewport3d_texture(CtWidget widget) {
    auto* w = widgetPtr(widget);
    return w && w->type == CT_WIDGET_VIEWPORT_3D ? w->viewportTexture : nullptr;
}

void ct_table_view_set_delegate(CtWidget view, CtDelegate delegate) {
    auto* w = widgetPtr(view);
    if (!w) return;
    w->delegate = delegate;
    ct_object_set_property(view, "delegate", delegate ? ct_object_name(delegate) : "");
}

int ct_table_view_current_column(CtWidget view) {
    auto* w = widgetPtr(view);
    return w ? w->currentColumn : 0;
}

void ct_list_view_set_model(CtWidget view, CtModel model) {
    auto* w = widgetPtr(view);
    if (!w) return;
    w->model = model;
    w->currentRow = -1;
    w->scrollOffset = 0.0f;
    ct_object_set_property(view, "model", model ? ct_object_name(model) : "");
}

CtModel ct_list_view_model(CtWidget view) {
    auto* w = widgetPtr(view);
    return w ? w->model : nullptr;
}

int ct_list_view_current_row(CtWidget view) {
    auto* w = widgetPtr(view);
    return w ? w->currentRow : -1;
}

void ct_list_view_set_current_row(CtWidget view, int row) {
    auto* w = widgetPtr(view);
    if (!w || !w->model) return;
    const int count = ct_model_row_count(w->model);
    w->currentRow = (row >= 0 && row < count) ? row : -1;
    ct_object_set_property(view, "currentRow", std::to_string(w->currentRow).c_str());
    ct_object_emit(view, CT_SIGNAL_SELECTION_CHANGED);
}

int ct_combo_expanded(CtWidget widget) {
    auto* w = widgetPtr(widget);
    return w && w->expanded ? 1 : 0;
}

void ct_vertex_sink_add(CtVertexSink* sink, CtVertex vertex) {
    if (!sink) return;
    reinterpret_cast<std::vector<CtVertex>*>(sink)->push_back(vertex);
}

void ct_widget_set_render(CtWidget widget, CtWidgetRenderCallback cb, void* user) {
    auto* w = widgetPtr(widget);
    if (!w) return;
    w->renderCb = cb;
    w->renderUser = user;
}

void ct_widget_set_hit_area(CtWidget widget, float x, float y, float w, float h) {
    auto* wid = widgetPtr(widget);
    if (!wid) return;
    wid->hasHitArea = true;
    wid->hitX = x; wid->hitY = y; wid->hitW = w; wid->hitH = h;
}

void ct_widget_clear_hit_area(CtWidget widget) {
    auto* w = widgetPtr(widget);
    if (!w) return;
    w->hasHitArea = false;
    w->hitX = w->hitY = w->hitW = w->hitH = 0.0f;
}

void ct_widget_set_hit_area_inflate(CtWidget widget, float amount) {
    auto* w = widgetPtr(widget);
    if (w) w->hitInflate = amount;
}

void ct_widget_hit_area(CtWidget widget, float* x, float* y, float* w, float* h) {
    auto* wid = widgetPtr(widget);
    float hx = 0.0f, hy = 0.0f, hw = 0.0f, hh = 0.0f;
    if (wid) {
        // effective relative area + inflate
        if (wid->hasHitArea) { hx = wid->hitX; hy = wid->hitY; hw = wid->hitW; hh = wid->hitH; }
        else { hw = wid->w; hh = wid->h; }
        hx -= wid->hitInflate; hy -= wid->hitInflate;
        hw += 2.0f * wid->hitInflate; hh += 2.0f * wid->hitInflate;
        if (hw < 0.0f) hw = 0.0f;
        if (hh < 0.0f) hh = 0.0f;
    }
    if (x) *x = hx; if (y) *y = hy; if (w) *w = hw; if (h) *h = hh;
}

int ct_widget_contains(CtWidget widget, float px, float py) {
    auto* w = widgetPtr(widget);
    if (!w) return 0;
    float hx, hy, hw, hh;
    hitRect(*w, hx, hy, hw, hh);
    return (px >= hx && px <= hx + hw && py >= hy && py <= hy + hh) ? 1 : 0;
}

CtWidget ct_widget_hit_test(CtWidget root, float px, float py) {
    auto* w = widgetPtr(root);
    if (!w) return nullptr;
    cetus::ui::Widget* hit = cetus::ui::hitTest(*w, px, py);
    return hit ? hit->object : nullptr;
}

} // extern "C"
