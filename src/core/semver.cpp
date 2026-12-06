/* Cetus CtSemver. C++20, exception-safe across C ABI. */
#include "cetus/semver.h"

#include <cctype>
#include <cstdlib>
#include <cstring>
#include <new>
#include <string>
#include <vector>

namespace {

struct Ver { unsigned major = 0, minor = 0, patch = 0; std::string pre, build; bool ok = false; };

std::vector<std::string> split(const std::string& s, char d) {
    std::vector<std::string> out; std::string cur;
    for (char c : s) { if (c == d) { out.push_back(cur); cur.clear(); } else cur += c; }
    out.push_back(cur); return out;
}

bool numericIdent(const std::string& s) { if (s.empty()) return false; for (char c : s) if (!std::isdigit((unsigned char)c)) return false; return true; }

Ver parseVer(const std::string& in) {
    Ver v; std::string s = in;
    if (!s.empty() && (s[0] == 'v' || s[0] == '=')) s = s.substr(1); // allow leading v
    // split build
    const size_t plus = s.find('+');
    if (plus != std::string::npos) { v.build = s.substr(plus + 1); s = s.substr(0, plus); }
    const size_t dash = s.find('-');
    if (dash != std::string::npos) { v.pre = s.substr(dash + 1); s = s.substr(0, dash); }
    std::vector<std::string> core = split(s, '.');
    if (core.size() != 3) return v;
    if (!numericIdent(core[0]) || !numericIdent(core[1]) || !numericIdent(core[2])) return v;
    // no leading zeros in numeric core (semver rule); lenient here
    v.major = (unsigned)std::strtoul(core[0].c_str(), nullptr, 10);
    v.minor = (unsigned)std::strtoul(core[1].c_str(), nullptr, 10);
    v.patch = (unsigned)std::strtoul(core[2].c_str(), nullptr, 10);
    v.ok = true; return v;
}

// semver precedence (ignores build)
int cmpPre(const std::string& a, const std::string& b) {
    if (a.empty() && b.empty()) return 0;
    if (a.empty()) return 1;  // no prerelease > prerelease
    if (b.empty()) return -1;
    std::vector<std::string> A = split(a, '.'), B = split(b, '.');
    for (size_t i = 0; i < A.size() || i < B.size(); ++i) {
        if (i >= A.size()) return -1; // shorter < longer
        if (i >= B.size()) return 1;
        const std::string& x = A[i]; const std::string& y = B[i];
        const bool xn = numericIdent(x), yn = numericIdent(y);
        if (xn && yn) { unsigned long xa = std::strtoul(x.c_str(), nullptr, 10), ya = std::strtoul(y.c_str(), nullptr, 10); if (xa < ya) return -1; if (xa > ya) return 1; }
        else if (xn) return -1;       // numeric < alphanumeric
        else if (yn) return 1;
        else { int c = x.compare(y); if (c < 0) return -1; if (c > 0) return 1; }
    }
    return 0;
}

int cmpVer(const Ver& a, const Ver& b) {
    if (a.major != b.major) return a.major < b.major ? -1 : 1;
    if (a.minor != b.minor) return a.minor < b.minor ? -1 : 1;
    if (a.patch != b.patch) return a.patch < b.patch ? -1 : 1;
    return cmpPre(a.pre, b.pre);
}

} // namespace

extern "C" {

int ct_semver_parse(const char* s, unsigned int* major, unsigned int* minor, unsigned int* patch, char** prerelease, char** build) noexcept {
    if (!s) return 0;
    try {
        Ver v = parseVer(s); if (!v.ok) return 0;
        if (major) *major = v.major; if (minor) *minor = v.minor; if (patch) *patch = v.patch;
        if (prerelease) { *prerelease = (char*)std::malloc(v.pre.size() + 1); if (*prerelease) std::memcpy(*prerelease, v.pre.c_str(), v.pre.size() + 1); }
        if (build) { *build = (char*)std::malloc(v.build.size() + 1); if (*build) std::memcpy(*build, v.build.c_str(), v.build.size() + 1); }
        return 1;
    } catch (...) { return 0; }
}

void ct_semver_free_string(char* s) noexcept { std::free(s); }

int ct_semver_compare(const char* a, const char* b) noexcept {
    if (!a || !b) return 2;
    try { Ver va = parseVer(a), vb = parseVer(b); if (!va.ok || !vb.ok) return 2; return cmpVer(va, vb); }
    catch (...) { return 2; }
}

int ct_semver_satisfies(const char* version, const char* range) noexcept {
    if (!version || !range) return 0;
    try {
        std::string r = range; // trim
        while (!r.empty() && std::isspace((unsigned char)r.front())) r.erase(r.begin());
        while (!r.empty() && std::isspace((unsigned char)r.back())) r.pop_back();
        Ver v = parseVer(version); if (!v.ok) return 0;
        if (r.empty() || r == "*" || r == "x" || r == "X") return 1;
        // exact / operator
        std::string op; std::string rest = r;
        if (rest.rfind(">=", 0) == 0) { op = ">="; rest = rest.substr(2); }
        else if (rest.rfind("<=", 0) == 0) { op = "<="; rest = rest.substr(2); }
        else if (rest.rfind(">", 0) == 0) { op = ">"; rest = rest.substr(1); }
        else if (rest.rfind("<", 0) == 0) { op = "<"; rest = rest.substr(1); }
        else if (rest.rfind("=", 0) == 0) { op = "="; rest = rest.substr(1); }
        else if (rest.rfind("^", 0) == 0) { op = "^"; rest = rest.substr(1); }
        else if (rest.rfind("~", 0) == 0) { op = "~"; rest = rest.substr(1); }
        while (!rest.empty() && std::isspace((unsigned char)rest.front())) rest.erase(rest.begin());
        Ver base = parseVer(rest); if (!base.ok) return 0;
        const int c = cmpVer(v, base);
        if (op == ">=") return c >= 0;
        if (op == "<=") return c <= 0;
        if (op == ">") return c > 0;
        if (op == "<") return c < 0;
        if (op == "=" || op.empty()) return c == 0;
        if (op == "~") return c >= 0 && v.major == base.major && v.minor == base.minor;
        if (op == "^") {
            if (c < 0) return 0;
            if (base.major > 0) return v.major == base.major;
            if (base.minor > 0) return v.major == 0 && v.minor == base.minor;
            return v.major == 0 && v.minor == 0; // ^0.0.x exact patch handled by c>=0
        }
        return c == 0;
    } catch (...) { return 0; }
}

} /* extern "C" */
