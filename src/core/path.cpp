/* Cetus CtPath. C++20, exception-safe across C ABI. */
#include "cetus/path.h"

#include <cctype>
#include <cstdlib>
#include <cstring>
#include <new>
#include <string>
#include <vector>

namespace {

std::string toSlashes(std::string s) { for (char& c : s) if (c == '\\') c = '/'; return s; }

char* dup(const std::string& s) { char* b = (char*)std::malloc(s.size() + 1); if (!b) return nullptr; std::memcpy(b, s.c_str(), s.size() + 1); return b; }

std::string stripTrailingSlash(std::string s) { while (s.size() > 1 && s.back() == '/') s.pop_back(); return s; }

} // namespace

extern "C" {

void ct_path_free_string(char* s) noexcept { std::free(s); }

int ct_path_is_absolute(const char* path) noexcept {
    if (!path || !*path) return 0;
    std::string s = toSlashes(path);
    if (s[0] == '/') return 1;
    // Windows drive: C:/...
    if (s.size() >= 3 && std::isalpha((unsigned char)s[0]) && s[1] == ':' && s[2] == '/') return 1;
    if (s.size() >= 2 && std::isalpha((unsigned char)s[0]) && s[1] == ':') return 1; // C:rel hmm treat abs
    return 0;
}

char* ct_path_normalize(const char* path) noexcept {
    if (!path) return dup("");
    try {
        std::string s = toSlashes(path);
        const bool abs = ct_path_is_absolute(s.c_str());
        std::string prefix;
        if (s.size() >= 2 && std::isalpha((unsigned char)s[0]) && s[1] == ':') { prefix = s.substr(0, 2); s = s.substr(2); }
        // split
        std::vector<std::string> out; std::string cur;
        std::vector<std::string> parts;
        for (size_t i = 0; i <= s.size(); ++i) { if (i == s.size() || s[i] == '/') { parts.push_back(cur); cur.clear(); } else cur += s[i]; }
        for (const std::string& p : parts) {
            if (p.empty() || p == ".") continue;
            if (p == "..") { if (!out.empty() && out.back() != "..") out.pop_back(); else if (!abs) out.push_back(".."); }
            else out.push_back(p);
        }
        std::string res = prefix;
        if (abs) res += '/';
        for (size_t i = 0; i < out.size(); ++i) { if (i) res += '/'; res += out[i]; }
        if (res.empty()) res = abs ? "/" : ".";
        return dup(res);
    } catch (...) { return nullptr; }
}

char* ct_path_join(const char* a, const char* b) noexcept {
    try {
        std::string sa = a ? toSlashes(a) : "", sb = b ? toSlashes(b) : "";
        if (sa.empty()) return dup(sb);
        if (sb.empty()) return dup(sa);
        if (ct_path_is_absolute(sb.c_str())) return dup(sb); // b absolute replaces
        if (sa.back() == '/') return dup(sa + sb);
        return dup(sa + "/" + sb);
    } catch (...) { return nullptr; }
}

char* ct_path_dirname(const char* path) noexcept {
    try {
        std::string s = stripTrailingSlash(toSlashes(path ? path : ""));
        const size_t slash = s.find_last_of('/');
        if (slash == std::string::npos) return dup(".");
        if (slash == 0) return dup("/");
        return dup(s.substr(0, slash));
    } catch (...) { return nullptr; }
}

char* ct_path_basename(const char* path) noexcept {
    try {
        std::string s = stripTrailingSlash(toSlashes(path ? path : ""));
        const size_t slash = s.find_last_of('/');
        return dup(slash == std::string::npos ? s : s.substr(slash + 1));
    } catch (...) { return nullptr; }
}

char* ct_path_extension(const char* path) noexcept {
    try {
        std::string b; { char* t = ct_path_basename(path); b = t ? t : ""; ct_path_free_string(t); }
        const size_t dot = b.find_last_of('.');
        if (dot == std::string::npos || dot == 0) return dup("");
        return dup(b.substr(dot));
    } catch (...) { return nullptr; }
}

char* ct_path_stem(const char* path) noexcept {
    try {
        char* t = ct_path_basename(path); std::string b = t ? t : ""; ct_path_free_string(t);
        const size_t dot = b.find_last_of('.');
        if (dot != std::string::npos && dot != 0) b = b.substr(0, dot);
        return dup(b);
    } catch (...) { return nullptr; }
}

char* ct_path_with_extension(const char* path, const char* ext) noexcept {
    try {
        char* d = ct_path_dirname(path); std::string dir = d ? d : "."; ct_path_free_string(d);
        char* s = ct_path_stem(path); std::string stem = s ? s : ""; ct_path_free_string(s);
        std::string e = ext ? ext : ""; if (!e.empty() && e[0] != '.') e = "." + e;
        return dup(dir == "." ? stem + e : dir + "/" + stem + e);
    } catch (...) { return nullptr; }
}

int ct_path_has_extension(const char* path, const char* ext) noexcept {
    if (!path || !ext) return 0;
    char* e = ct_path_extension(path); std::string got = e ? e : ""; ct_path_free_string(e);
    std::string want = ext; if (!want.empty() && want[0] != '.') want = "." + want;
    if (got.size() != want.size()) return 0;
    for (size_t i = 0; i < got.size(); ++i) if (std::tolower((unsigned char)got[i]) != std::tolower((unsigned char)want[i])) return 0;
    return 1;
}

} /* extern "C" */
