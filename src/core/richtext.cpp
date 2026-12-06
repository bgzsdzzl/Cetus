/* Cetus CtRichText. C++20, exception-safe across C ABI. */
#include "cetus/richtext.h"

#include <cstdlib>
#include <cstring>
#include <new>
#include <string>
#include <vector>

namespace { struct SpanImpl { std::string text; CtTextStyle style; }; }

struct CtRichTextImpl { std::vector<SpanImpl> spans; };

extern "C" {

CtRichText ct_richtext_create(void) noexcept { return new (std::nothrow) CtRichTextImpl(); }
void ct_richtext_destroy(CtRichText rt) noexcept { delete rt; }
void ct_richtext_clear(CtRichText rt) noexcept { if (rt) rt->spans.clear(); }

int ct_richtext_add(CtRichText rt, const char* text, CtTextStyle style) noexcept {
    if (!rt || !text) return 0;
    try { rt->spans.push_back({ text, style }); return 1; } catch (...) { return 0; }
}

size_t ct_richtext_span_count(CtRichText rt) noexcept { return rt ? rt->spans.size() : 0; }

int ct_richtext_span(CtRichText rt, size_t index, CtSpan* out) noexcept {
    if (!rt || !out || index >= rt->spans.size()) return 0;
    out->text = rt->spans[index].text.c_str();
    out->style = rt->spans[index].style;
    return 1;
}

char* ct_richtext_to_plain(CtRichText rt) noexcept {
    try {
        std::string out; if (rt) for (const SpanImpl& s : rt->spans) out += s.text;
        char* buf = (char*)std::malloc(out.size() + 1); if (!buf) return nullptr; std::memcpy(buf, out.c_str(), out.size() + 1); return buf;
    } catch (...) { return nullptr; }
}

void ct_richtext_free_string(char* s) noexcept { std::free(s); }

float ct_richtext_width(CtRichText rt, float fontSize, float charWidthFactor) noexcept {
    if (!rt) return 0.f;
    float w = 0.f;
    for (const SpanImpl& s : rt->spans) w += (float)s.text.size() * fontSize * s.style.size * charWidthFactor;
    return w;
}

} /* extern "C" */
