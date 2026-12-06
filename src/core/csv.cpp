/* Cetus CtCsv. C++20, exception-safe across C ABI. */
#include "cetus/csv.h"

#include <cstdlib>
#include <cstring>
#include <new>
#include <string>
#include <vector>

struct CtCsvImpl { std::vector<std::vector<std::string>> rows; };

namespace {

void parseCsv(const std::string& in, char delim, std::vector<std::vector<std::string>>& out) {
    std::vector<std::string> row; std::string field; bool inQuotes = false;
    for (size_t i = 0; i < in.size(); ++i) {
        const char c = in[i];
        if (inQuotes) {
            if (c == '"') { if (i + 1 < in.size() && in[i + 1] == '"') { field += '"'; ++i; } else inQuotes = false; }
            else field += c;
        } else {
            if (c == '"') inQuotes = true;
            else if (c == delim) { row.push_back(field); field.clear(); }
            else if (c == '\n') { row.push_back(field); out.push_back(row); row.clear(); field.clear(); }
            else if (c == '\r') { /* skip; handled with \n */ }
            else field += c;
        }
    }
    // last field/row
    if (!field.empty() || !row.empty()) { row.push_back(field); out.push_back(row); }
}

void appendEscaped(std::string& out, const std::string& f, char delim) {
    const bool needQuote = f.find(delim) != std::string::npos || f.find('"') != std::string::npos || f.find('\n') != std::string::npos || f.find('\r') != std::string::npos;
    if (!needQuote) { out += f; return; }
    out += '"';
    for (char c : f) { if (c == '"') out += "\"\""; else out += c; }
    out += '"';
}

} // namespace

extern "C" {

CtCsv ct_csv_parse(const char* text, char delimiter) noexcept {
    CtCsvImpl* csv = new (std::nothrow) CtCsvImpl(); if (!csv) return nullptr;
    try { if (text) parseCsv(text, delimiter ? delimiter : ',', csv->rows); } catch (...) {}
    return csv;
}

CtCsv ct_csv_create(void) noexcept { return new (std::nothrow) CtCsvImpl(); }
void ct_csv_free(CtCsv csv) noexcept { delete csv; }

size_t ct_csv_row_count(CtCsv csv) noexcept { return csv ? csv->rows.size() : 0; }
size_t ct_csv_col_count(CtCsv csv, size_t row) noexcept { return (csv && row < csv->rows.size()) ? csv->rows[row].size() : 0; }
const char* ct_csv_cell(CtCsv csv, size_t row, size_t col) noexcept { return (csv && row < csv->rows.size() && col < csv->rows[row].size()) ? csv->rows[row][col].c_str() : ""; }

char* ct_csv_serialize(CtCsv csv, char delimiter) noexcept {
    try {
        const char d = delimiter ? delimiter : ','; std::string out;
        if (csv) for (size_t r = 0; r < csv->rows.size(); ++r) {
            for (size_t c = 0; c < csv->rows[r].size(); ++c) { if (c) out += d; appendEscaped(out, csv->rows[r][c], d); }
            out += '\n';
        }
        char* buf = (char*)std::malloc(out.size() + 1); if (!buf) return nullptr; std::memcpy(buf, out.c_str(), out.size() + 1); return buf;
    } catch (...) { return nullptr; }
}

void ct_csv_free_string(char* s) noexcept { std::free(s); }

int ct_csv_add_row(CtCsv csv) noexcept { if (!csv) return 0; try { csv->rows.emplace_back(); return 1; } catch (...) { return 0; } }

int ct_csv_add_cell(CtCsv csv, size_t row, const char* text) noexcept {
    if (!csv || !text) return 0;
    try { if (row >= csv->rows.size()) csv->rows.resize(row + 1); csv->rows[row].push_back(text); return 1; } catch (...) { return 0; }
}

} /* extern "C" */
