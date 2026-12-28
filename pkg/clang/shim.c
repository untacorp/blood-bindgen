/* Minimal C11 AST child-collector & macro-token helper shim for Blood `bindgen.clang`. */
#include <clang-c/Index.h>
#include <limits.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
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

/* Returns 1 when a `CXCursor_LinkageSpec` begins with `extern "C"`. */
int32_t blood_clang_linkage_is_c(CXTranslationUnit tu, CXCursor c) {
    CXSourceRange range = clang_getCursorExtent(c);
    CXToken *tokens = NULL;
    unsigned num_tokens = 0;
    clang_tokenize(tu, range, &tokens, &num_tokens);
    int is_c = 0;
    if (tokens && num_tokens >= 2) {
        CXString s0 = clang_getTokenSpelling(tu, tokens[0]);
        CXString s1 = clang_getTokenSpelling(tu, tokens[1]);
        const char *cs0 = clang_getCString(s0);
        const char *cs1 = clang_getCString(s1);
        if (cs0 && cs1 && strcmp(cs0, "extern") == 0 && strcmp(cs1, "\"C\"") == 0) {
            is_c = 1;
        }
        clang_disposeString(s0);
        clang_disposeString(s1);
    }
    if (tokens) {
        clang_disposeTokens(tu, tokens, num_tokens);
    }
    return is_c;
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

static int str_in_list(const char *s, const char *const *list, size_t n) {
    if (!s) {
        return 0;
    }
    for (size_t i = 0; i < n; i++) {
        if (strcmp(s, list[i]) == 0) {
            return 1;
        }
    }
    return 0;
}

static int is_volatile_token(const char *cs) {
    static const char *const VOLATILE_BUILTIN_TOKENS[] = {
        "__LINE__", "__FILE__", "__FILE_NAME__", "__BASE_FILE__",
        "__DATE__", "__TIME__", "__TIMESTAMP__", "__COUNTER__",
        "__INCLUDE_LEVEL__", "__FUNCTION__", "__PRETTY_FUNCTION__", "__func__",
    };
    return str_in_list(cs, VOLATILE_BUILTIN_TOKENS, sizeof(VOLATILE_BUILTIN_TOKENS) / sizeof(VOLATILE_BUILTIN_TOKENS[0]));
}

/* Filters object-like `#define` cursors to safe candidates for C constant-expression probing. */
int32_t blood_clang_macro_is_expr_candidate(CXTranslationUnit tu, CXCursor macro_cursor) {
    if (clang_Cursor_isMacroFunctionLike(macro_cursor) || clang_Cursor_isMacroBuiltin(macro_cursor)) {
        return 0;
    }
    CXSourceRange range = clang_getCursorExtent(macro_cursor);
    CXToken *tokens = NULL;
    unsigned num_tokens = 0;
    clang_tokenize(tu, range, &tokens, &num_tokens);
    if (!tokens || num_tokens < 2) {
        if (tokens) {
            clang_disposeTokens(tu, tokens, num_tokens);
        }
        return 0;
    }

    static const char *const STMT_OR_ATTR_KW[] = {
        "__attribute__", "__declspec", "__extension__", "__asm", "__asm__", "asm",
        "do", "if", "for", "while", "switch", "case", "break", "continue", "return", "goto",
        "typedef", "extern", "static", "inline", "__inline", "__inline__", "_Noreturn",
    };
    static const char *const SOLO_TYPE_KW[] = {
        "void", "char", "short", "int", "long", "float", "double",
        "signed", "unsigned", "_Bool", "bool", "const", "volatile", "restrict",
        "auto", "register", "struct", "union", "enum",
    };

    int ok = 1;
    int32_t paren_depth = 0;
    int32_t bracket_depth = 0;

    for (unsigned i = 1; i < num_tokens && ok; i++) {
        CXTokenKind kind = clang_getTokenKind(tokens[i]);
        CXString sp = clang_getTokenSpelling(tu, tokens[i]);
        const char *cs = clang_getCString(sp);
        if (!cs) {
            ok = 0;
        } else if (kind == CXToken_Punctuation) {
            if (strcmp(cs, "{") == 0 || strcmp(cs, "}") == 0 || strcmp(cs, ";") == 0) {
                ok = 0;
            } else if (strcmp(cs, "(") == 0) {
                paren_depth++;
            } else if (strcmp(cs, ")") == 0) {
                paren_depth--;
                if (paren_depth < 0) {
                    ok = 0;
                }
            } else if (strcmp(cs, "[") == 0) {
                bracket_depth++;
            } else if (strcmp(cs, "]") == 0) {
                bracket_depth--;
                if (bracket_depth < 0) {
                    ok = 0;
                }
            }
        } else {
            if (str_in_list(cs, STMT_OR_ATTR_KW, sizeof(STMT_OR_ATTR_KW) / sizeof(STMT_OR_ATTR_KW[0])) ||
                is_volatile_token(cs)) {
                ok = 0;
            } else if (i == 1 && (strcmp(cs, "struct") == 0 || strcmp(cs, "union") == 0 || strcmp(cs, "enum") == 0 || strcmp(cs, "else") == 0)) {
                ok = 0;
            } else if (num_tokens == 2 && str_in_list(cs, SOLO_TYPE_KW, sizeof(SOLO_TYPE_KW) / sizeof(SOLO_TYPE_KW[0]))) {
                ok = 0;
            }
        }
        clang_disposeString(sp);
    }

    if (paren_depth != 0 || bracket_depth != 0) {
        ok = 0;
    }
    clang_disposeTokens(tu, tokens, num_tokens);
    return ok ? 1 : 0;
}

typedef struct {
    uint64_t str_ptr;
} BloodClangOwnedStr;

/* Returns space-separated identifier tokens referenced in a `#define` body for transitive volatile filtering. */
BloodClangOwnedStr blood_clang_macro_body_idents(CXTranslationUnit tu, CXCursor macro_cursor) {
    BloodClangOwnedStr res = { 0 };
    if (clang_Cursor_isMacroBuiltin(macro_cursor)) {
        return res;
    }
    CXSourceRange range = clang_getCursorExtent(macro_cursor);
    CXToken *tokens = NULL;
    unsigned num_tokens = 0;
    clang_tokenize(tu, range, &tokens, &num_tokens);
    if (!tokens || num_tokens < 2) {
        if (tokens) {
            clang_disposeTokens(tu, tokens, num_tokens);
        }
        return res;
    }
    size_t cap = 64;
    size_t len = 0;
    char *buf = (char *)malloc(cap);
    if (!buf) {
        clang_disposeTokens(tu, tokens, num_tokens);
        return res;
    }
    buf[0] = '\0';
    for (unsigned i = 1; i < num_tokens; i++) {
        CXTokenKind kind = clang_getTokenKind(tokens[i]);
        if (kind != CXToken_Identifier && kind != CXToken_Keyword) {
            continue;
        }
        CXString sp = clang_getTokenSpelling(tu, tokens[i]);
        const char *cs = clang_getCString(sp);
        if (cs && cs[0] != '\0') {
            size_t slen = strlen(cs);
            if (len + slen + 2 > cap) {
                size_t next_cap = (cap * 2 > len + slen + 2) ? (cap * 2) : (len + slen + 16);
                char *next_buf = (char *)realloc(buf, next_cap);
                if (!next_buf) {
                    clang_disposeString(sp);
                    free(buf);
                    clang_disposeTokens(tu, tokens, num_tokens);
                    return res;
                }
                buf = next_buf;
                cap = next_cap;
            }
            if (len > 0) {
                buf[len++] = ' ';
            }
            memcpy(buf + len, cs, slen);
            len += slen;
            buf[len] = '\0';
        }
        clang_disposeString(sp);
    }
    clang_disposeTokens(tu, tokens, num_tokens);
    if (len == 0) {
        free(buf);
        return res;
    }
    res.str_ptr = (uint64_t)(uintptr_t)buf;
    return res;
}

const char *blood_clang_owned_str_view(BloodClangOwnedStr s) {
    return (const char *)(uintptr_t)s.str_ptr;
}

void blood_clang_owned_str_free(BloodClangOwnedStr s) {
    if (s.str_ptr != 0) {
        free((void *)(uintptr_t)s.str_ptr);
    }
}

typedef struct {
    int32_t kind;     /* 0 = none, 1 = signed i64, 2 = unsigned u64, 3 = f64 text, 4 = str text */
    int32_t _pad;
    int64_t i_val;
    uint64_t u_val;
    double f_val;
    uint64_t str_ptr; /* heap-allocated NUL-terminated UTF-8 string when kind == 3 or 4 */
} BloodClangMacroEval;

static uint64_t dup_heap_str(const char *s) {
    if (!s) {
        return 0;
    }
    size_t len = strlen(s) + 1;
    char *copy = (char *)malloc(len);
    if (!copy) {
        return 0;
    }
    memcpy(copy, s, len);
    return (uint64_t)(uintptr_t)copy;
}

static int is_eval_integer_type(CXType can) {
    switch (can.kind) {
        case CXType_Bool:
        case CXType_Char_U:
        case CXType_UChar:
        case CXType_UShort:
        case CXType_UInt:
        case CXType_ULong:
        case CXType_ULongLong:
        case CXType_Char_S:
        case CXType_SChar:
        case CXType_Short:
        case CXType_Int:
        case CXType_Long:
        case CXType_LongLong:
        case CXType_Enum: {
            long long sz = clang_Type_getSizeOf(can);
            return sz >= 1 && sz <= 8;
        }
        default:
            return 0;
    }
}

static int is_single_byte_char_type(CXType can) {
    switch (can.kind) {
        case CXType_Char_U:
        case CXType_UChar:
        case CXType_Char_S:
        case CXType_SChar:
            return clang_Type_getSizeOf(can) == 1;
        default:
            return 0;
    }
}

/* Evaluates a probe `VarDecl` initializer as a constant `i64`/`u64`/`f64`/`str`. */
BloodClangMacroEval blood_clang_eval_var_cursor(CXCursor c) {
    BloodClangMacroEval out;
    out.kind = 0;
    out._pad = 0;
    out.i_val = 0;
    out.u_val = 0;
    out.f_val = 0.0;
    out.str_ptr = 0;

    if (clang_getCursorKind(c) != CXCursor_VarDecl) {
        return out;
    }
    CXEvalResult ev = clang_Cursor_Evaluate(c);
    if (!ev) {
        return out;
    }

    CXType can = clang_getCanonicalType(clang_getCursorType(c));
    CXEvalResultKind ek = clang_EvalResult_getKind(ev);

    if (ek == CXEval_Int) {
        if (is_eval_integer_type(can)) {
            if (clang_EvalResult_isUnsignedInt(ev)) {
                out.kind = 2;
                out.u_val = (uint64_t)clang_EvalResult_getAsUnsigned(ev);
            } else {
                out.kind = 1;
                out.i_val = (int64_t)clang_EvalResult_getAsLongLong(ev);
            }
        }
    } else if (ek == CXEval_Float) {
        if (can.kind == CXType_Float || can.kind == CXType_Double) {
            double d = clang_EvalResult_getAsDouble(ev);
            if (isfinite(d)) {
                char buf[64];
                int n = snprintf(buf, sizeof(buf), "%.17g", d);
                if (n > 0 && (size_t)n + 3 < sizeof(buf)) {
                    if (!strchr(buf, '.') && !strchr(buf, 'e') && !strchr(buf, 'E')) {
                        strcat(buf, ".0");
                    }
                    uint64_t sp = dup_heap_str(buf);
                    if (sp != 0) {
                        out.kind = 3;
                        out.f_val = d;
                        out.str_ptr = sp;
                    }
                }
            }
        }
    } else if (ek == CXEval_StrLiteral) {
        const char *s = clang_EvalResult_getAsStr(ev);
        if (s != NULL) {
            int char_ok = 0;
            if (can.kind == CXType_ConstantArray) {
                CXType elem = clang_getCanonicalType(clang_getArrayElementType(can));
                long long arr_sz = clang_Type_getSizeOf(can);
                if (is_single_byte_char_type(elem) && arr_sz > 0 && strlen(s) + 1 == (size_t)arr_sz) {
                    char_ok = 1;
                }
            } else if (can.kind == CXType_Pointer) {
                CXType pt = clang_getCanonicalType(clang_getPointeeType(can));
                if (is_single_byte_char_type(pt)) {
                    char_ok = 1;
                }
            }
            if (char_ok) {
                uint64_t sp = dup_heap_str(s);
                if (sp != 0) {
                    out.kind = 4;
                    out.str_ptr = sp;
                }
            }
        }
    }

    clang_EvalResult_dispose(ev);
    return out;
}

const char *blood_clang_macro_eval_str(BloodClangMacroEval ev) {
    return (const char *)(uintptr_t)ev.str_ptr;
}

void blood_clang_macro_eval_free(BloodClangMacroEval ev) {
    if (ev.str_ptr != 0) {
        free((void *)(uintptr_t)ev.str_ptr);
    }
}

static int32_t parse_tu_common(
    CXIndex index,
    const char *source_filename,
    struct CXUnsavedFile *unsaved_files,
    unsigned num_unsaved,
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
        unsaved_files,
        num_unsaved,
        (unsigned)options,
        out_tu
    );
    free(argv);
    return (int32_t)err;
}

int32_t blood_clang_parse_tu(
    CXIndex index,
    const char *source_filename,
    const uint64_t *arg_ptrs,
    size_t num_args,
    uint32_t options,
    CXTranslationUnit *out_tu
) {
    return parse_tu_common(index, source_filename, NULL, 0, arg_ptrs, num_args, options, out_tu);
}

int32_t blood_clang_parse_tu_unsaved(
    CXIndex index,
    const char *source_filename,
    const char *unsaved_contents,
    size_t unsaved_len,
    const uint64_t *arg_ptrs,
    size_t num_args,
    uint32_t options,
    CXTranslationUnit *out_tu
) {
    struct CXUnsavedFile uf;
    uf.Filename = source_filename;
    uf.Contents = unsaved_contents;
    uf.Length = (unsigned long)unsaved_len;
    return parse_tu_common(index, source_filename, &uf, 1, arg_ptrs, num_args, options, out_tu);
}
