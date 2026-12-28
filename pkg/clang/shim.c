/* Minimal C11 AST child-collector & macro-token helper shim for Blood `bindgen.clang`. */
#include <clang-c/Index.h>
#include <limits.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    CXCursor *items;
    uint64_t len;
    uint64_t cap;
    int oom;
} BloodClangCollector;

static enum CXChildVisitResult collect_direct_visitor(
    CXCursor cursor,
    CXCursor parent,
    CXClientData client_data
) {
    (void)parent;
    BloodClangCollector *col = (BloodClangCollector *)client_data;
    if (col->oom) {
        return CXChildVisit_Break;
    }
    if (col->len == col->cap) {
        uint64_t next_cap = col->cap == 0 ? 16 : col->cap * 2;
        if (next_cap < col->cap || next_cap > SIZE_MAX / sizeof(CXCursor)) {
            col->oom = 1;
            return CXChildVisit_Break;
        }
        CXCursor *next_items = (CXCursor *)realloc(col->items, (size_t)next_cap * sizeof(CXCursor));
        if (!next_items) {
            col->oom = 1;
            return CXChildVisit_Break;
        }
        col->items = next_items;
        col->cap = next_cap;
    }
    col->items[col->len++] = cursor;
    return CXChildVisit_Continue;
}

typedef struct {
    uint64_t raw_ptr;
    uint64_t len;
    int32_t oom;
    int32_t _pad;
} BloodClangCursorList;

BloodClangCursorList blood_clang_collect_direct_children(CXCursor parent) {
    BloodClangCollector col = {NULL, 0, 0, 0};
    clang_visitChildren(parent, collect_direct_visitor, &col);
    BloodClangCursorList out;
    if (col.oom) {
        free(col.items);
        out.raw_ptr = 0;
        out.len = 0;
        out.oom = 1;
        out._pad = 0;
        return out;
    }
    out.raw_ptr = (uint64_t)(uintptr_t)col.items;
    out.len = col.len;
    out.oom = 0;
    out._pad = 0;
    return out;
}

CXCursor blood_clang_cursor_list_get(BloodClangCursorList list, uint64_t index) {
    if (list.raw_ptr == 0 || index >= list.len) {
        return clang_getNullCursor();
    }
    const CXCursor *items = (const CXCursor *)(uintptr_t)list.raw_ptr;
    return items[index];
}

void blood_clang_cursor_list_free(BloodClangCursorList list) {
    if (list.raw_ptr != 0) {
        free((void *)(uintptr_t)list.raw_ptr);
    }
}

typedef struct {
    CXString spelling;
    int32_t has_literal;
    int32_t is_negative;
} BloodClangMacroToken;

static int tok_is_punct(CXTranslationUnit tu, CXToken tok, const char *want) {
    if (clang_getTokenKind(tok) != CXToken_Punctuation) {
        return 0;
    }
    CXString s = clang_getTokenSpelling(tu, tok);
    const char *cs = clang_getCString(s);
    int eq = cs != NULL && strcmp(cs, want) == 0;
    clang_disposeString(s);
    return eq;
}

/* Extracts single-literal object-like `#define NAME <lit>` or `#define NAME (-<lit>)`. */
BloodClangMacroToken blood_clang_macro_literal(CXTranslationUnit tu, CXCursor macro_cursor) {
    BloodClangMacroToken out;
    out.spelling.data = NULL;
    out.spelling.private_flags = 0;
    out.has_literal = 0;
    out.is_negative = 0;

    if (clang_Cursor_isMacroFunctionLike(macro_cursor) || clang_Cursor_isMacroBuiltin(macro_cursor)) {
        return out;
    }
    CXSourceRange range = clang_getCursorExtent(macro_cursor);
    CXToken *tokens = NULL;
    unsigned num_tokens = 0;
    clang_tokenize(tu, range, &tokens, &num_tokens);
    if (!tokens || num_tokens < 2) {
        if (tokens) {
            clang_disposeTokens(tu, tokens, num_tokens);
        }
        return out;
    }

    unsigned start = 1;
    unsigned end = num_tokens;
    if (end - start >= 3 && tok_is_punct(tu, tokens[start], "(") && tok_is_punct(tu, tokens[end - 1], ")")) {
        start++;
        end--;
    }
    int neg = 0;
    if (end - start == 2 && tok_is_punct(tu, tokens[start], "-")) {
        neg = 1;
        start++;
    } else if (end - start == 2 && tok_is_punct(tu, tokens[start], "+")) {
        start++;
    }
    if (end - start == 1 && clang_getTokenKind(tokens[start]) == CXToken_Literal) {
        out.spelling = clang_getTokenSpelling(tu, tokens[start]);
        out.has_literal = 1;
        out.is_negative = neg;
    }
    clang_disposeTokens(tu, tokens, num_tokens);
    return out;
}

int32_t blood_clang_parse_tu(
    CXIndex index,
    const char *source_filename,
    const uint64_t *arg_ptrs,
    size_t num_args,
    uint32_t options,
    CXTranslationUnit *out_tu
) {
    const char **argv = NULL;
    if (num_args > 0) {
        if (num_args > (size_t)INT_MAX || num_args > SIZE_MAX / sizeof(const char *)) {
            return (int32_t)CXError_Failure;
        }
        argv = (const char **)malloc(num_args * sizeof(const char *));
        if (!argv) {
            return (int32_t)CXError_Failure;
        }
        for (size_t i = 0; i < num_args; i++) {
            argv[i] = (const char *)(uintptr_t)arg_ptrs[i];
        }
    }
    enum CXErrorCode err = clang_parseTranslationUnit2(
        index,
        source_filename,
        argv,
        (int)num_args,
        NULL,
        0,
        (unsigned)options,
        out_tu
    );
    free(argv);
    return (int32_t)err;
}
