/* Cetus CtMarkdown — small Markdown tokenizer/parser. C++20, C ABI. */
#ifndef CETUS_MARKDOWN_H_INCLUDED
#define CETUS_MARKDOWN_H_INCLUDED

#include "cetus/cetus.h"
#include <cstddef>

#ifdef __cplusplus
extern "C" {
#define CT_NOEXCEPT noexcept
#else
#define CT_NOEXCEPT
#endif

typedef struct CtMarkdownImpl* CtMarkdown;

typedef enum CtMdTokenType {
    CT_MD_HEADING = 0,     // level 1..6 in `level`
    CT_MD_PARAGRAPH = 1,
    CT_MD_BOLD = 2,
    CT_MD_ITALIC = 3,
    CT_MD_CODE = 4,        // inline code
    CT_MD_CODE_BLOCK = 5,
    CT_MD_LINK = 6,        // text + `extra`=url
    CT_MD_LIST_ITEM = 7,   // ordered? level
    CT_MD_BLOCKQUOTE = 8,
    CT_MD_HR = 9,
    CT_MD_TEXT = 10
} CtMdTokenType;

typedef struct CtMdToken {
    CtMdTokenType type;
    int level;             // heading level / list ordered flag
    const char* text;      // token text (owned by CtMarkdown)
    const char* extra;     // link url or "" 
} CtMdToken;

CT_API CtMarkdown ct_markdown_parse(const char* text) CT_NOEXCEPT;
CT_API void ct_markdown_free(CtMarkdown md) CT_NOEXCEPT;
CT_API size_t ct_markdown_token_count(CtMarkdown md) CT_NOEXCEPT;
CT_API int ct_markdown_token(CtMarkdown md, size_t index, CtMdToken* out) CT_NOEXCEPT;
/* plain-text rendering (markup stripped) */
CT_API char* ct_markdown_to_plain(CtMarkdown md) CT_NOEXCEPT;
CT_API void ct_markdown_free_string(char* s) CT_NOEXCEPT;

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* CETUS_MARKDOWN_H_INCLUDED */
