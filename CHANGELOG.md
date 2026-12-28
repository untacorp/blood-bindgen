# Changelog

All notable changes to `blood-bindgen` are documented in this file.

## [Unreleased]

### Added
- C wrapper generation (`--wrap-c <FILE>`, `--wrap-prefix <PREFIX>`) via [`emit_wrap.blood`](pkg/codegen/emit_wrap.blood) supporting `static inline` C helpers, `extern` global variables (`GlobalVarDecl` getters, array-decay pointers, and mutable setters), and `--variadic <FN=TYPES>` fixed-arity specializations (`i32`, `u32`, `i64`, `u64`, `long`, `ulong`, `size`, `ssize`, `f64`, `cstr`, `ptr`, `mut_ptr`, `void`).
- Automatic `c_sources` / `c_flags` emission and wrapper symbol glob inclusion in `render_manifest_snippet`, plus `$BLOOD_CC` C syntax verification of generated wrappers during `--verify`.
- Explicit `--slice <FN.PARAM>` opt-in (wildcard `<function_glob>.<param_glob>`) mapping C pointer/array buffer parameters to safe `@ptr Option<[T]>` (for `const` pointees) or `@ptr mut [T]` (for mutable pointees) via `ParamPassing`, failing closed on invalid/unmatched patterns or non-buffer/opaque parameters.
- Real-world `libzstd` roundtrip example in [`examples/zstd`](examples/zstd/README.md) combining `--pkg-config libzstd` and `--slice` with zero `std.Unsafe`.
- `--pkg-config <PKG>` (using `$PKG_CONFIG` or `pkg-config`) and `-l`/`--lib`, `-L`/`--lib-dir` CLI options to resolve preprocessor/linker flags automatically across Clang, `--verify`, and generated `package.blood` `ffi` snippets.
- `ManifestLinkConfig` and `common: Link { libs, ld_flags }` generation in `render_manifest_snippet`, enforcing Blood's allowed `-L` whitelist prefixes.

### Changed
- Modularized pure codegen (`pkg/codegen`) into dedicated `names.blood`, `layout.blood`, `type_map.blood`, and `mapper.blood` files.

## [0.1.0] - 2026-12-28

### Added
- Four-layer workspace architecture (`pkg/ir`, `pkg/codegen`, `pkg/clang`, `app/blood-bindgen`) pinned to Blood `0.0.25`.
- Flat-arena C ABI IR (`bindgen.ir`) with `TypeId`, `DeclId`, and interned `FileId`, USR deduplication, prototype parameter/doc merging, and structural/cycle/layout invariant validation.
- `libclang-22` FFI frontend (`bindgen.clang`) with `linear` RAII wrappers (`Index`, `TranslationUnit`, `CursorList`), `CxTypeKey` memoization, `#define` literal constant extraction via `clang_tokenize`, `static`/`inline` function exclusion, `--allow-prefix` multi-header filtering, and `va_list` / unprototyped function handling.
- Deterministic Blood codegen (`bindgen.codegen`) with `@repr(C)` layout parity simulation, fixed-point skipped-record pruning, external non-top-level type degradation/guarding, C array parameter decay (`T[N]` / `const T[N]` to pointers), top-level collision avoidance, target-sized integer checks on callbacks and `@repr(C, union)` members, and `--opaque-unsupported` byte-padded storage.
- Dual C11 `_Static_assert` + Blood `size_of`/`align_of` verification harness (`--verify`, `--verify-c`, `--verify-blood`), `Ffi { symbols }` manifest generation (`--manifest`, `--symbol-glob`), and unified compiler flags (`--std`, `--isystem`, `--clang-arg`, `--target`, `$BLOOD_CC`).
- Self-contained C FFI example in [`examples/c_vec`](examples/c_vec/README.md).
