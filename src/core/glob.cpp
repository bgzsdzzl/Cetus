/* Cetus CtGlob. C++20, exception-safe across C ABI. */
#include "cetus/glob.h"

#include <cctype>
#include <string>

namespace {

char lc(char c) { return (char)std::tolower((unsigned char)c); }

bool matchHere(const char* pat, const char* str, bool nocase, bool path) {
    while (*pat) {
        if (*pat == '*') {
            bool doubleStar = pat[1] == '*';
            const char* p = pat + (doubleStar ? 2 : 1);
            // skip extra *
            while (*p == '*') { ++p; doubleStar = true; }
            if (*p == '\0') {
                // trailing *: match rest (respect path for single *)
                if (!path) return true;
                if (doubleStar) return true;
                for (const char* s = str; ; ++s) { if (*s == '/') return false; if (*s == '\0') return true; }
            }
            // try to match rest at any position
            for (const char* s = str; ; ++s) {
                if (matchHere(p, s, nocase, path)) return true;
                if (*s == '\0') break;
                if (!doubleStar && path && *s == '/') break; // single * doesn't cross /
            }
            return false;
        }
        if (*pat == '?') {
            if (*str == '\0') return false;
            if (path && *str == '/') return false;
            ++pat; ++str; continue;
        }
        if (*pat == '[') {
            if (*str == '\0') return false;
            bool negate = false; const char* p = pat + 1;
            if (*p == '^' || *p == '!') { negate = true; ++p; }
            bool inside = false; bool first = true;
            char prev = 0; bool havePrev = false;
            while (*p && (*p != ']' || first)) {
                first = false;
                char lo = *p++;
                if (lo == '\\' && *p) lo = *p++;
                if (*p == '-' && p[1] && p[1] != ']') {
                    ++p; char hi = *p++; if (hi == '\\' && *p) hi = *p++;
                    char c = nocase ? lc(*str) : *str; char cl = nocase ? lc(lo) : lo; char ch = nocase ? lc(hi) : hi;
                    if (c >= cl && c <= ch) inside = true;
                } else {
                    char c = nocase ? lc(*str) : *str; char l = nocase ? lc(lo) : lo;
                    if (c == l) inside = true;
                }
                prev = lo; havePrev = true; (void)prev; (void)havePrev;
            }
            if (*p == ']') ++p; // else unterminated -> literal? treat as no match
            if (inside == negate) return false;
            ++str; pat = p; continue;
        }
        // literal (with escape)
        char pc = *pat;
        if (pc == '\\' && pat[1]) pc = pat[1], pat += 2; else ++pat;
        char sc = *str; if (sc == '\0') return false;
        char a = nocase ? lc(pc) : pc, b = nocase ? lc(sc) : sc;
        if (a != b) return false;
        ++str;
    }
    return *str == '\0';
}

} // namespace

extern "C" {

int ct_glob_match(const char* pattern, const char* text, uint32_t flags) noexcept {
    if (!pattern || !text) return 0;
    const bool nocase = (flags & CT_GLOB_NOCASE) != 0;
    const bool path = (flags & CT_GLOB_PATH) != 0;
    bool negate = false;
    if (*pattern == '!') { negate = true; ++pattern; }
    bool res;
    try { res = matchHere(pattern, text, nocase, path); } catch (...) { res = false; }
    return negate ? !res : res;
}

int ct_glob_match_simple(const char* pattern, const char* text) noexcept { return ct_glob_match(pattern, text, CT_GLOB_NONE); }

} /* extern "C" */
