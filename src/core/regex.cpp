/* Cetus CtRegex — real regex via C++20 std::regex (ECMAScript). Exception-safe C ABI. */
#include "cetus/regex.h"

#include <new>
#include <regex>
#include <string>

struct CtRegexImpl {
    std::regex re;
};

extern "C" {

CtRegex ct_regex_compile(const char* pattern, const char** errorOut) noexcept {
    if (errorOut) *errorOut = nullptr;
    if (!pattern) { if (errorOut) *errorOut = "null pattern"; return nullptr; }
    try {
        CtRegexImpl* re = new (std::nothrow) CtRegexImpl();
        if (!re) return nullptr;
        try { re->re = std::regex(pattern, std::regex::ECMAScript); }
        catch (const std::regex_error&) { if (errorOut) *errorOut = "invalid regex"; delete re; return nullptr; }
        return re;
    } catch (...) { if (errorOut) *errorOut = "out of memory"; return nullptr; }
}

void ct_regex_free(CtRegex re) noexcept { delete re; }

int ct_regex_match(CtRegex re, const char* text) noexcept {
    if (!re || !text) return 0;
    try { return std::regex_match(std::string(text), re->re) ? 1 : 0; } catch (...) { return 0; }
}

int ct_regex_search(CtRegex re, const char* text) noexcept {
    if (!re || !text) return 0;
    try { return std::regex_search(std::string(text), re->re) ? 1 : 0; } catch (...) { return 0; }
}

int ct_regex_search_pos(CtRegex re, const char* text, size_t* start, size_t* end) noexcept {
    if (!re || !text) return 0;
    try {
        const std::string s = text;
        std::smatch m;
        if (!std::regex_search(s, m, re->re)) return 0;
        if (start) *start = (size_t)m.position(0);
        if (end) *end = (size_t)(m.position(0) + m.length(0));
        return 1;
    } catch (...) { return 0; }
}

int ct_regex_match_simple(const char* pattern, const char* text) noexcept {
    const char* err = nullptr;
    CtRegex re = ct_regex_compile(pattern, &err);
    if (!re) return 0;
    int r = ct_regex_match(re, text);
    ct_regex_free(re);
    return r;
}

} /* extern "C" */
