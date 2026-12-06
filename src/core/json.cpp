/* Cetus CtJson. C++20, exception-safe across the C ABI. */
#include "cetus/json.h"

#include <cctype>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <new>
#include <string>
#include <utility>
#include <vector>

struct CtJsonImpl {
    CtJsonType type = CT_JSON_NULL;
    bool boolean = false;
    double number = 0.0;
    std::string str;
    std::vector<CtJson> array;                          // owned
    std::vector<std::pair<std::string, CtJson>> object; // owned
};

namespace {

struct Parser {
    const char* p;
    const char* err = nullptr;

    void ws() { while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r') ++p; }
    bool expect(char c) { ws(); if (*p != c) { err = "unexpected character"; return false; } ++p; return true; }

    CtJson parseValue() {
        ws();
        switch (*p) {
            case 'n': return parseLit("null", ct_json_null());
            case 't': return parseLit("true", ct_json_bool(1));
            case 'f': return parseLit("false", ct_json_bool(0));
            case '"': { std::string s; if (!parseString(s)) return nullptr; return ct_json_string(s.c_str()); }
            case '[': return parseArray();
            case '{': return parseObject();
            default: return parseNumber();
        }
    }

    CtJson parseLit(const char* lit, CtJson v) {
        const size_t n = std::strlen(lit);
        if (std::strncmp(p, lit, n) != 0) { err = "invalid literal"; ct_json_free(v); return nullptr; }
        p += n; return v;
    }

    bool parseString(std::string& out) {
        if (*p != '"') { err = "expected string"; return false; }
        ++p; out.clear();
        while (*p && *p != '"') {
            if (*p == '\\') {
                ++p;
                switch (*p) {
                    case '"': out += '"'; break;
                    case '\\': out += '\\'; break;
                    case '/': out += '/'; break;
                    case 'b': out += '\b'; break;
                    case 'f': out += '\f'; break;
                    case 'n': out += '\n'; break;
                    case 'r': out += '\r'; break;
                    case 't': out += '\t'; break;
                    case 'u': {
                        unsigned code = 0;
                        for (int i = 0; i < 4; ++i) {
                            ++p; if (!std::isxdigit((unsigned char)*p)) { err = "bad \\u"; return false; }
                            code = code * 16 + (unsigned)(std::isdigit((unsigned char)*p) ? *p - '0'
                                : (std::tolower((unsigned char)*p) - 'a' + 10));
                        }
                        // UTF-8 encode (basic; surrogate pairs combined)
                        if (code >= 0xD800 && code <= 0xDBFF && p[1] == '\\' && p[2] == 'u') {
                            unsigned lo = 0; const char* q = p + 3; bool ok = true;
                            for (int i = 0; i < 4; ++i) { if (!std::isxdigit((unsigned char)q[i])) { ok = false; break; }
                                lo = lo * 16 + (unsigned)(std::isdigit((unsigned char)q[i]) ? q[i] - '0' : (std::tolower((unsigned char)q[i]) - 'a' + 10)); }
                            if (ok && lo >= 0xDC00 && lo <= 0xDFFF) { code = 0x10000 + ((code - 0xD800) << 10) + (lo - 0xDC00); p = q + 3; }
                        }
                        if (code < 0x80) out += (char)code;
                        else if (code < 0x800) { out += (char)(0xC0 | (code >> 6)); out += (char)(0x80 | (code & 0x3F)); }
                        else if (code < 0x10000) { out += (char)(0xE0 | (code >> 12)); out += (char)(0x80 | ((code >> 6) & 0x3F)); out += (char)(0x80 | (code & 0x3F)); }
                        else { out += (char)(0xF0 | (code >> 18)); out += (char)(0x80 | ((code >> 12) & 0x3F)); out += (char)(0x80 | ((code >> 6) & 0x3F)); out += (char)(0x80 | (code & 0x3F)); }
                        break;
                    }
                    default: err = "bad escape"; return false;
                }
                ++p;
            } else {
                out += *p++;
            }
        }
        if (*p != '"') { err = "unterminated string"; return false; }
        ++p; return true;
    }

    CtJson parseNumber() {
        ws();
        const char* start = p;
        if (*p == '-' || *p == '+') ++p;
        while (std::isdigit((unsigned char)*p)) ++p;
        if (*p == '.') { ++p; while (std::isdigit((unsigned char)*p)) ++p; }
        if (*p == 'e' || *p == 'E') { ++p; if (*p == '-' || *p == '+') ++p; while (std::isdigit((unsigned char)*p)) ++p; }
        if (p == start) { err = "invalid number"; return nullptr; }
        std::string num(start, p - start);
        return ct_json_number(std::strtod(num.c_str(), nullptr));
    }

    CtJson parseArray() {
        ++p; CtJson arr = ct_json_array();
        ws();
        if (*p == ']') { ++p; return arr; }
        while (true) {
            CtJson item = parseValue();
            if (!item) { ct_json_free(arr); return nullptr; }
            ct_json_push(arr, item);
            ws();
            if (*p == ',') { ++p; continue; }
            if (*p == ']') { ++p; break; }
            err = "expected , or ]"; ct_json_free(arr); return nullptr;
        }
        return arr;
    }

    CtJson parseObject() {
        ++p; CtJson obj = ct_json_object();
        ws();
        if (*p == '}') { ++p; return obj; }
        while (true) {
            ws();
            std::string key;
            if (!parseString(key)) { ct_json_free(obj); return nullptr; }
            if (!expect(':')) { ct_json_free(obj); return nullptr; }
            CtJson val = parseValue();
            if (!val) { ct_json_free(obj); return nullptr; }
            ct_json_set(obj, key.c_str(), val);
            ws();
            if (*p == ',') { ++p; continue; }
            if (*p == '}') { ++p; break; }
            err = "expected , or }"; ct_json_free(obj); return nullptr;
        }
        return obj;
    }
};

void escapeString(const std::string& s, std::string& out) {
    out += '"';
    for (char c : s) {
        switch (c) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\b': out += "\\b"; break;
            case '\f': out += "\\f"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if ((unsigned char)c < 0x20) { char buf[8]; std::snprintf(buf, sizeof buf, "\\u%04x", c); out += buf; }
                else out += c;
        }
    }
    out += '"';
}

void serialize(const CtJsonImpl* v, std::string& out) {
    if (!v) { out += "null"; return; }
    switch (v->type) {
        case CT_JSON_NULL: out += "null"; break;
        case CT_JSON_BOOL: out += v->boolean ? "true" : "false"; break;
        case CT_JSON_NUMBER: {
            if (std::isfinite(v->number)) { char buf[32]; std::snprintf(buf, sizeof buf, "%.17g", v->number); out += buf; }
            else out += "null"; break;
        }
        case CT_JSON_STRING: escapeString(v->str, out); break;
        case CT_JSON_ARRAY:
            out += '[';
            for (size_t i = 0; i < v->array.size(); ++i) { if (i) out += ','; serialize(v->array[i], out); }
            out += ']'; break;
        case CT_JSON_OBJECT:
            out += '{';
            for (size_t i = 0; i < v->object.size(); ++i) { if (i) out += ','; escapeString(v->object[i].first, out); out += ':'; serialize(v->object[i].second, out); }
            out += '}'; break;
    }
}

} // namespace

extern "C" {

CtJson ct_json_null(void) noexcept { CtJson v = new (std::nothrow) CtJsonImpl(); return v; }
CtJson ct_json_bool(int b) noexcept { CtJson v = ct_json_null(); if (v) { v->type = CT_JSON_BOOL; v->boolean = b != 0; } return v; }
CtJson ct_json_number(double n) noexcept { CtJson v = ct_json_null(); if (v) { v->type = CT_JSON_NUMBER; v->number = n; } return v; }
CtJson ct_json_string(const char* s) noexcept { CtJson v = ct_json_null(); if (v) { v->type = CT_JSON_STRING; try { v->str = s ? s : ""; } catch (...) {} } return v; }
CtJson ct_json_array(void) noexcept { CtJson v = ct_json_null(); if (v) v->type = CT_JSON_ARRAY; return v; }
CtJson ct_json_object(void) noexcept { CtJson v = ct_json_null(); if (v) v->type = CT_JSON_OBJECT; return v; }

void ct_json_free(CtJson v) noexcept {
    if (!v) return;
    for (CtJson c : v->array) ct_json_free(c);
    for (auto& kv : v->object) ct_json_free(kv.second);
    delete v;
}

CtJson ct_json_parse(const char* text, const char** errorOut) noexcept {
    if (errorOut) *errorOut = nullptr;
    if (!text) { if (errorOut) *errorOut = "null input"; return nullptr; }
    try {
        Parser parser{ text, nullptr };
        CtJson v = parser.parseValue();
        if (v) { parser.ws(); if (*parser.p != '\0') { parser.err = "trailing characters"; ct_json_free(v); v = nullptr; } }
        if (!v && errorOut) *errorOut = parser.err ? parser.err : "parse error";
        return v;
    } catch (...) { if (errorOut) *errorOut = "out of memory"; return nullptr; }
}

CtJsonType ct_json_type(CtJson v) noexcept { return v ? v->type : CT_JSON_NULL; }
int ct_json_is_null(CtJson v) noexcept { return !v || v->type == CT_JSON_NULL; }
int ct_json_bool_value(CtJson v) noexcept { return (v && v->type == CT_JSON_BOOL && v->boolean) ? 1 : 0; }
double ct_json_number_value(CtJson v) noexcept { return (v && v->type == CT_JSON_NUMBER) ? v->number : 0.0; }
const char* ct_json_string_value(CtJson v) noexcept { return (v && v->type == CT_JSON_STRING) ? v->str.c_str() : ""; }
size_t ct_json_size(CtJson v) noexcept { if (!v) return 0; if (v->type == CT_JSON_ARRAY) return v->array.size(); if (v->type == CT_JSON_OBJECT) return v->object.size(); return 0; }

CtJson ct_json_at(CtJson v, size_t index) noexcept { if (v && v->type == CT_JSON_ARRAY && index < v->array.size()) return v->array[index]; return nullptr; }

int ct_json_push(CtJson v, CtJson item) noexcept {
    if (!v || v->type != CT_JSON_ARRAY || !item) return 0;
    try { v->array.push_back(item); return 1; } catch (...) { return 0; }
}

CtJson ct_json_get(CtJson v, const char* key) noexcept {
    if (!v || v->type != CT_JSON_OBJECT || !key) return nullptr;
    for (auto& kv : v->object) if (kv.first == key) return kv.second;
    return nullptr;
}

const char* ct_json_key_at(CtJson v, size_t index) noexcept { if (v && v->type == CT_JSON_OBJECT && index < v->object.size()) return v->object[index].first.c_str(); return ""; }
CtJson ct_json_value_at(CtJson v, size_t index) noexcept { if (v && v->type == CT_JSON_OBJECT && index < v->object.size()) return v->object[index].second; return nullptr; }

int ct_json_set(CtJson v, const char* key, CtJson item) noexcept {
    if (!v || v->type != CT_JSON_OBJECT || !key || !item) return 0;
    try {
        for (auto& kv : v->object) if (kv.first == key) { ct_json_free(kv.second); kv.second = item; return 1; }
        v->object.emplace_back(key, item); return 1;
    } catch (...) { return 0; }
}

int ct_json_remove(CtJson v, const char* key) noexcept {
    if (!v || v->type != CT_JSON_OBJECT || !key) return 0;
    for (size_t i = 0; i < v->object.size(); ++i) if (v->object[i].first == key) { ct_json_free(v->object[i].second); v->object.erase(v->object.begin() + (long)i); return 1; }
    return 0;
}

char* ct_json_serialize(CtJson v) noexcept {
    try { std::string out; serialize(v, out); char* buf = (char*)std::malloc(out.size() + 1); if (!buf) return nullptr; std::memcpy(buf, out.c_str(), out.size() + 1); return buf; }
    catch (...) { return nullptr; }
}

void ct_json_free_string(char* s) noexcept { std::free(s); }

} /* extern "C" */
