# Changelog

All notable changes to `blood-bindgen` are documented in this file.

## [Unreleased]

## [0.1.1] - 2026-12-29

### Added
- Nine new verified FFI examples under `examples/` alongside `c_vec` and `zstd`: [`lz4`](examples/lz4/README.md), [`zlib`](examples/zlib/README.md), [`sqlite`](examples/sqlite/README.md), [`expat`](examples/expat/README.md), [`png`](examples/png/README.md), [`cairo`](examples/cairo/README.md), [`libuv`](examples/libuv/README.md), [`curl`](examples/curl/README.md), and [`cpp_extern_c`](examples/cpp_extern_c/README.md), all audited with `blood-bindgen check --strict` and verified in CI.
- `blood-bindgen check <HEADER> <BINDINGS...>` subcommand (plus explicit `generate` alias preserving default `<HEADER>` invocation), powered by pure (`caps: []`) [`blood_parse.blood`](pkg/codegen/blood_parse.blood) and [`audit.blood`](pkg/codegen/audit.blood), auditing multi-file `.blood` FFI declarations against C or `extern "C"` C++ headers (`--format text|json`, `--allow-missing-symbols`, `--strict` exit code `2` on warnings, `1` on errors).
- `extern "C"` linkage block traversal (`CXCursor_LinkageSpec` via `blood_clang_linkage_is_c` in [`shim.c`](pkg/clang/shim.c) and [`translate.blood`](pkg/clang/translate.blood)) with automatic `-x c++ -std=c++17` default detection for `.hpp`/`.hh`/`.hxx`/`.cpp`/`.cc`/`.cxx` headers while excluding C++-linkage declarations.
- Multi-token `#define` constant expression probing (`--no-macro-probe` to disable) via in-memory `libclang` `CXUnsavedFile` virtual translation units and `clang_Cursor_Evaluate`, resolving arithmetic/bitmask/shift constants (`ZSTD_CONTENTSIZE_ERROR`, `SQLITE_ERROR_MISSING_COLLSEQ`), enum aliases (`CURLOPT_ENCODING`), concatenated string macros (`ZSTD_VERSION_STRING`), and float expressions while filtering non-constant/runtime/location-dependent macros (`__LINE__`/`__FILE__`, `NaN`/`Inf`, `__int128`, wide/NUL-embedded strings).
- Constant parity `_Static_assert` checks (enum items and `#define` signed/unsigned constants) in `render_verify_c` and full C <-> Blood runtime ABI roundtrip verification (`--verify-roundtrip`) via `render_roundtrip_bundle` / `run_roundtrip_verify` (testing constants, enums, opaque handle null niches, callbacks, and `@repr(C)` struct/union crossings).
- Deduplication preventing self-shadowing C macros (`#define FOO FOO`) from colliding with or renaming identically valued enum constants.
- C wrapper generation (`--wrap-c <FILE>`, `--wrap-prefix <PREFIX>`) via [`emit_wrap.blood`](pkg/codegen/emit_wrap.blood) supporting `static inline` C helpers, `extern` global variables (`GlobalVarDecl` getters, array-decay pointers, and mutable setters), and `--variadic <FN=TYPES>` fixed-arity specializations (`i32`, `u32`, `i64`, `u64`, `long`, `ulong`, `size`, `ssize`, `f64`, `cstr`, `ptr`, `mut_ptr`, `void`).
- Automatic `c_sources` / `c_flags` emission and wrapper symbol glob inclusion in `render_manifest_snippet`, plus `$BLOOD_CC` C syntax verification of generated wrappers during `--verify`.
- Explicit `--slice <FN.PARAM>` opt-in (wildcard `<function_glob>.<param_glob>`) mapping C pointer/array buffer parameters to safe `@ptr Option<[T]>` (for `const` pointees) or `@ptr mut [T]` (for mutable pointees) via `ParamPassing`, failing closed on invalid/unmatched patterns or non-buffer/opaque parameters.
- Real-world `libzstd` roundtrip example in [`examples/zstd`](examples/zstd/README.md) combining `--pkg-config libzstd` and `--slice` with zero `std.Unsafe`.
- `--pkg-config <PKG>` (using `$PKG_CONFIG` or `pkg-config`) and `-l`/`--lib`, `-L`/`--lib-dir` CLI options to resolve preprocessor/linker flags automatically across Clang, `--verify`, and generated `package.blood` `ffi` snippets.
- `ManifestLinkConfig` and `common: Link { libs, ld_flags }` generation in `render_manifest_snippet`, enforcing Blood's allowed `-L` whitelist prefixes.

### Changed
- Modularized pure codegen (`pkg/codegen`) into dedicated `names.blood`, `layout.blood`, `type_map.blood`, and `mapper.blood` files.

### Fixed
- Pruned `#undef`-ed and empty `#define` macro names from macro probing and `roundtrip_probe.c` compilation in [`translate.blood`](pkg/clang/translate.blood).
- Wrapped `--verify-roundtrip` / wrapper symbols in `extern "C"` under `__cplusplus`, aliased `_Static_assert` for C++ headers, and archived compiled wrapper objects into `libbg_roundtrip.a` across [`emit_verify.blood`](pkg/codegen/emit_verify.blood), [`emit_wrap.blood`](pkg/codegen/emit_wrap.blood), and [`verify_runner.blood`](app/blood-bindgen/verify_runner.blood).
- Rejected invalid `--slice` `@ptr mut [...]` bindings on pointer, opaque-handle, or pointer-containing struct elements in [`layout.blood`](pkg/codegen/layout.blood) and [`type_map.blood`](pkg/codegen/type_map.blood), matching Blood `0.0.25` compiler rules.
- Added fixed-point `@derive(Copy)` propagation (`propagate_record_copy` in [`mapper.blood`](pkg/codegen/mapper.blood)), omitting `Copy` on structs `> 64` bytes and any structs/typedefs referencing non-`Copy` types.
- Fixed [`blood_parse.blood`](pkg/codegen/blood_parse.blood) handling of multiline `"""..."""` strings, `r#"..."#` raw strings, struct field defaults, and `needs`/`fails`/`requires`/`ensures` clauses; updated [`audit.blood`](pkg/codegen/audit.blood) for `@ptr mut Option<[bool|Enum]>`, opaque handle `mut Option<H>` out-params, `@ptr [u8]` strings, `@repr(transparent)` typedef wrappers, erased `Ptr<()>` on external records, shadowed enum constants, anonymous `Anon_*` records, `--opaque-unsupported` C unions, and transitive sub-header dependency records (`TranslationUnit.decl_id`).

## [0.1.0] - 2026-12-28

### Added
- Four-layer workspace architecture (`pkg/ir`, `pkg/codegen`, `pkg/clang`, `app/blood-bindgen`) pinned to Blood `0.0.25`.
- Flat-arena C ABI IR (`bindgen.ir`) with `TypeId`, `DeclId`, and interned `FileId`, USR deduplication, prototype parameter/doc merging, and structural/cycle/layout invariant validation.
- `libclang-22` FFI frontend (`bindgen.clang`) with `linear` RAII wrappers (`Index`, `TranslationUnit`, `CursorList`), `CxTypeKey` memoization, `#define` literal constant extraction via `clang_tokenize`, `static`/`inline` function exclusion, `--allow-prefix` multi-header filtering, and `va_list` / unprototyped function handling.
- Deterministic Blood codegen (`bindgen.codegen`) with `@repr(C)` layout parity simulation, fixed-point skipped-record pruning, external non-top-level type degradation/guarding, C array parameter decay (`T[N]` / `const T[N]` to pointers), top-level collision avoidance, target-sized integer checks on callbacks and `@repr(C, union)` members, and `--opaque-unsupported` byte-padded storage.
- Dual C11 `_Static_assert` + Blood `size_of`/`align_of` verification harness (`--verify`, `--verify-c`, `--verify-blood`), `Ffi { symbols }` manifest generation (`--manifest`, `--symbol-glob`), and unified compiler flags (`--std`, `--isystem`, `--clang-arg`, `--target`, `$BLOOD_CC`).
- Self-contained C FFI example in [`examples/c_vec`](examples/c_vec/README.md).
