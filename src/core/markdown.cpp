/* Cetus CtMarkdown. C++20, exception-safe across C ABI. */
#include "cetus/markdown.h"

#include <cctype>
#include <cstdlib>
#include <cstring>
#include <new>
#include <string>
#include <vector>

struct CtMdTokenImpl {
    CtMdTokenType type;
    int level;
    std::string text;
    std::string extra;
};

struct CtMarkdownImpl { std::vector<CtMdTokenImpl> tokens; };

namespace {

std::string trim(const std::string& s) {
    size_t a = 0, b = s.size();
    while (a < b && std::isspace((unsigned char)s[a])) ++a;
    while (b > a && std::isspace((unsigned char)s[b - 1])) --b;
    return s.substr(a, b - a);
}

// inline scan: **bold**, *italic*, `code`, [text](url)
void parseInline(const std::string& line, CtMdTokenType base, std::vector<CtMdTokenImpl>& out, int level = 0) {
    std::string buf;
    auto flushText = [&]() { if (!buf.empty()) { out.push_back({ base, level, trim(buf), "" }); buf.clear(); } };
    for (size_t i = 0; i < line.size();) {
        if (line.compare(i, 2, "**") == 0 || line.compare(i, 2, "__") == 0) {
            const std::string mark = line.substr(i, 2);
            const size_t end = line.find(mark, i + 2);
            if (end != std::string::npos) { flushText(); out.push_back({ CT_MD_BOLD, level, line.substr(i + 2, end - i - 2), "" }); i = end + 2; continue; }
        }
        if (line[i] == '*' || line[i] == '_') {
            const char mark = line[i];
            const size_t end = line.find(mark, i + 1);
            if (end != std::string::npos && end > i + 1) { flushText(); out.push_back({ CT_MD_ITALIC, level, line.substr(i + 1, end - i - 1), "" }); i = end + 1; continue; }
        }
        if (line[i] == '`') {
            const size_t end = line.find('`', i + 1);
            if (end != std::string::npos) { flushText(); out.push_back({ CT_MD_CODE, level, line.substr(i + 1, end - i - 1), "" }); i = end + 1; continue; }
        }
        if (line[i] == '[') {
            const size_t close = line.find(']', i + 1);
            if (close != std::string::npos && close + 1 < line.size() && line[close + 1] == '(') {
                const size_t urlEnd = line.find(')', close + 2);
                if (urlEnd != std::string::npos) { flushText(); out.push_back({ CT_MD_LINK, level, line.substr(i + 1, close - i - 1), line.substr(close + 2, urlEnd - close - 2) }); i = urlEnd + 1; continue; }
            }
        }
        buf += line[i++];
    }
    flushText();
}

} // namespace

extern "C" {

CtMarkdown ct_markdown_parse(const char* text) noexcept {
    CtMarkdownImpl* md = new (std::nothrow) CtMarkdownImpl();
    if (!md) return nullptr;
    try {
        if (!text) return md;
        std::vector<std::string> lines;
        std::string cur;
        for (const char* p = text; ; ++p) {
            if (*p == '\n' || *p == '\0') { lines.push_back(cur); cur.clear(); if (*p == '\0') break; }
            else cur += *p;
        }
        bool inCodeBlock = false;
        std::string codeBlock;
        for (const std::string& raw : lines) {
            std::string line = raw;
            if (!line.empty() && line.back() == '\r') line.pop_back();
            // fenced code block
            if (line.compare(0, 3, "```") == 0) {
                if (inCodeBlock) { md->tokens.push_back({ CT_MD_CODE_BLOCK, 0, codeBlock, "" }); codeBlock.clear(); inCodeBlock = false; }
                else inCodeBlock = true;
                continue;
            }
            if (inCodeBlock) { codeBlock += line; codeBlock += '\n'; continue; }
            std::string t = trim(line);
            if (t.empty()) continue;
            // horizontal rule
            if (t == "---" || t == "***" || t == "___") { md->tokens.push_back({ CT_MD_HR, 0, "", "" }); continue; }
            // heading
            if (t[0] == '#') {
                size_t h = 0; while (h < t.size() && t[h] == '#') ++h;
                if (h >= 1 && h <= 6 && h < t.size() && t[h] == ' ') { parseInline(trim(t.substr(h + 1)), CT_MD_HEADING, md->tokens, (int)h); continue; }
            }
            // blockquote
            if (t[0] == '>') { parseInline(trim(t.substr(1)), CT_MD_BLOCKQUOTE, md->tokens); continue; }
            // list item
            if (t.size() > 1 && (t[0] == '-' || t[0] == '*' || t[0] == '+') && t[1] == ' ') { parseInline(trim(t.substr(2)), CT_MD_LIST_ITEM, md->tokens, 0); continue; }
            // ordered list
            size_t d = 0; while (d < t.size() && std::isdigit((unsigned char)t[d])) ++d;
            if (d > 0 && d + 1 < t.size() && t[d] == '.' && t[d + 1] == ' ') { parseInline(trim(t.substr(d + 2)), CT_MD_LIST_ITEM, md->tokens, 1); continue; }
            // paragraph
            parseInline(t, CT_MD_PARAGRAPH, md->tokens);
        }
        if (inCodeBlock && !codeBlock.empty()) md->tokens.push_back({ CT_MD_CODE_BLOCK, 0, codeBlock, "" });
    } catch (...) {}
    return md;
}

void ct_markdown_free(CtMarkdown md) noexcept { delete md; }
size_t ct_markdown_token_count(CtMarkdown md) noexcept { return md ? md->tokens.size() : 0; }

int ct_markdown_token(CtMarkdown md, size_t index, CtMdToken* out) noexcept {
    if (!md || !out || index >= md->tokens.size()) return 0;
    const CtMdTokenImpl& t = md->tokens[index];
    out->type = t.type; out->level = t.level; out->text = t.text.c_str(); out->extra = t.extra.c_str();
    return 1;
}

char* ct_markdown_to_plain(CtMarkdown md) noexcept {
    try {
        std::string out;
        if (md) for (const CtMdTokenImpl& t : md->tokens) { if (!out.empty()) out += ' '; out += t.text; }
        char* buf = (char*)std::malloc(out.size() + 1);
        if (!buf) return nullptr; std::memcpy(buf, out.c_str(), out.size() + 1); return buf;
    } catch (...) { return nullptr; }
}

void ct_markdown_free_string(char* s) noexcept { std::free(s); }

} /* extern "C" */
