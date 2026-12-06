/* Cetus CtStringUtil. C++20, exception-safe across C ABI. */
#include "cetus/stringutil.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace { char* dup(const std::string& s) { char* b = (char*)std::malloc(s.size() + 1); if (!b) return nullptr; std::memcpy(b, s.c_str(), s.size() + 1); return b; } }

extern "C" {

void ct_str_free(char* s) noexcept { std::free(s); }

size_t ct_str_levenshtein(const char* a, const char* b) noexcept {
    if (!a) return b ? std::strlen(b) : 0; if (!b) return std::strlen(a);
    const size_t la = std::strlen(a), lb = std::strlen(b);
    try {
        std::vector<size_t> prev(lb + 1), cur(lb + 1);
        for (size_t j = 0; j <= lb; ++j) prev[j] = j;
        for (size_t i = 1; i <= la; ++i) {
            cur[0] = i;
            for (size_t j = 1; j <= lb; ++j) {
                const size_t cost = a[i - 1] == b[j - 1] ? 0 : 1;
                cur[j] = std::min(prev[j] + 1, std::min(cur[j - 1] + 1, prev[j - 1] + cost));
            }
            prev.swap(cur);
        }
        return prev[lb];
    } catch (...) { return la + lb; }
}

size_t ct_str_word_count(const char* s) noexcept {
    if (!s) return 0; size_t count = 0; bool inWord = false;
    for (const unsigned char* p = (const unsigned char*)s; *p; ++p) {
        if (std::isspace(*p)) { inWord = false; }
        else if (!inWord) { inWord = true; ++count; }
    }
    return count;
}

size_t ct_str_line_count(const char* s) noexcept {
    if (!s || !*s) return 0; size_t lines = 1;
    for (const char* p = s; *p; ++p) if (*p == '\n') ++lines;
    return lines;
}

char* ct_str_trim(const char* s) noexcept { try { if (!s) return dup(""); std::string x = s; size_t a = 0, b = x.size(); while (a < b && std::isspace((unsigned char)x[a])) ++a; while (b > a && std::isspace((unsigned char)x[b - 1])) --b; return dup(x.substr(a, b - a)); } catch (...) { return nullptr; } }
char* ct_str_to_lower(const char* s) noexcept { try { std::string x = s ? s : ""; std::transform(x.begin(), x.end(), x.begin(), [](unsigned char c) { return (char)std::tolower(c); }); return dup(x); } catch (...) { return nullptr; } }
char* ct_str_to_upper(const char* s) noexcept { try { std::string x = s ? s : ""; std::transform(x.begin(), x.end(), x.begin(), [](unsigned char c) { return (char)std::toupper(c); }); return dup(x); } catch (...) { return nullptr; } }

char* ct_str_replace(const char* s, const char* find, const char* replacement) noexcept {
    try {
        if (!s) return dup(""); std::string x = s, f = find ? find : "", r = replacement ? replacement : "";
        if (f.empty()) return dup(x); size_t pos = 0; while ((pos = x.find(f, pos)) != std::string::npos) { x.replace(pos, f.size(), r); pos += r.size(); } return dup(x);
    } catch (...) { return nullptr; }
}

int ct_str_starts_with(const char* s, const char* prefix) noexcept { if (!s || !prefix) return 0; const size_t n = std::strlen(prefix); return std::strncmp(s, prefix, n) == 0 ? 1 : 0; }
int ct_str_ends_with(const char* s, const char* suffix) noexcept { if (!s || !suffix) return 0; const size_t ls = std::strlen(s), lf = std::strlen(suffix); return ls >= lf && std::strcmp(s + ls - lf, suffix) == 0 ? 1 : 0; }
int ct_str_contains(const char* s, const char* needle) noexcept { return (s && needle && std::strstr(s, needle)) ? 1 : 0; }
int ct_str_case_equal(const char* a, const char* b) noexcept { if (!a || !b) return 0; while (*a && *b) { if (std::tolower((unsigned char)*a) != std::tolower((unsigned char)*b)) return 0; ++a; ++b; } return *a == *b ? 1 : 0; }

char* ct_str_repeat(const char* s, size_t n) noexcept { try { std::string out; const std::string x = s ? s : ""; for (size_t i = 0; i < n; ++i) out += x; return dup(out); } catch (...) { return nullptr; } }

char* ct_str_join(const char* const* parts, size_t count, const char* sep) noexcept {
    try { std::string out; const std::string s = sep ? sep : ""; for (size_t i = 0; i < count; ++i) { if (i) out += s; out += parts[i] ? parts[i] : ""; } return dup(out); } catch (...) { return nullptr; }
}

size_t ct_str_split(const char* s, const char* delim, char*** out) noexcept {
    if (out) *out = nullptr; if (!s || !out) return 0;
    try {
        std::vector<std::string> parts; const std::string x = s; const std::string d = delim ? delim : "";
        if (d.empty()) { parts.push_back(x); }
        else { size_t start = 0, pos; while ((pos = x.find(d, start)) != std::string::npos) { parts.push_back(x.substr(start, pos - start)); start = pos + d.size(); } parts.push_back(x.substr(start)); }
        char** arr = (char**)std::malloc(parts.size() * sizeof(char*)); if (!arr) return 0;
        for (size_t i = 0; i < parts.size(); ++i) { arr[i] = dup(parts[i]); }
        *out = arr; return parts.size();
    } catch (...) { return 0; }
}

void ct_str_split_free(char** parts, size_t count) noexcept { if (!parts) return; for (size_t i = 0; i < count; ++i) std::free(parts[i]); std::free(parts); }

} /* extern "C" */
