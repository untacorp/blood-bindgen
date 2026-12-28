# `blood-bindgen` Architecture & Invariants

`blood-bindgen` generates idiomatic, ABI-verified Blood `v0.0.25` FFI bindings from C headers using `libclang`.

## Design Principles

1. **Real C Semantics via `libclang` (No Regex / No Unstable Debug JSON):**
   Preprocessor macros, `#ifdef` target conditionals, `#pragma pack`, `typedef` resolution, signedness, and exact target ABI layout (`sizeof`, `alignof`, `offsetof`) come from `libclang` (`clang-c/Index.h`), never ad-hoc text parsing.
2. **Pure Core, Effects at the Edges:**
   - `pkg/ir` (`caps: []`): Typed C ABI intermediate representation stored in flat arenas with typed ordinal IDs (`TypeId`, `DeclId`, `FileId`), source file paths (`intern_file` / `file_path_view`), function linkage (`FnLinkage.Extern` vs `FnLinkage.StaticInline`), and `extern` globals (`DeclKind.GlobalVar`). `TranslationUnit.validate()` enforces arena bounds, `FileId` bounds, `UsrMapMismatch`, power-of-two `InvalidLayoutAlign` on types and declarations, `FieldOffsetOutOfBounds`, `CyclicType`, and `CyclicRecord`. No I/O, no FFI.
   - `pkg/codegen` (`caps: []`): Deterministic IR-to-Blood translation structured cleanly across `naming.blood` + `names.blood` (keyword sanitization and shared `used_top_names` collision resolution), `layout.blood` (`@repr(C)` offset/alignment parity simulation, enum representation, and `contains_target_sized_int`), `type_map.blood` (`MapCacheKey` type memoization, external type degradation, C array decay, `@ptr` slice opt-in, and callback/pointer mapping), `mapper.blood` (fixed-point `skipped_records` pruning and multi-phase `plan_unit` orchestration), `emit_wrap.blood` (C11 declarator formatter and `wrappers.c` shim emission for `static inline`, global accessors, and `--variadic` specializations), and `emit_blood.blood` / `emit_verify.blood` (`std.text.Builder` rendering, `manifest_symbol_globs` + `common: Link`, and C11/Blood layout verification code generation). No I/O, no FFI.
   - `pkg/clang`: Isolated `libclang` FFI boundary with `linear` RAII resource wrappers (`Index`, `TranslationUnit`, `CursorList`, `CXString`), `CxTypeKey` AST-type memoization, `file_allowed_cache` (`allow_file_prefixes` / `include_system_headers`), `FnLinkage` detection for `static inline` vs `extern`, `CXCursor_VarDecl` external global capture, fail-closed `CX_TYPE_FUNCTION_NO_PROTO` rejection, `va_list` / `__va_list_tag` filtering, `#define` literal extraction via `clang_tokenize`, and in-memory `CXUnsavedFile` expression macro probing (`clang_Cursor_Evaluate` with sentinel/bisection isolation).
   - `app/blood-bindgen`: CLI frontend (`std.cli`), `$PKG_CONFIG` / `pkg-config` parser (`pkg_config.blood`), and C/Blood layout, constant, wrapper syntax, and runtime ABI roundtrip verification runner (`$BLOOD_CC` / `clang` + `$AR` / `ar`) sharing the canonical `build_clang_args` flag list (`--std`, `--target`, `-I`, `--isystem`, `-D`, `--clang-arg`) between `libclang`, `--verify`, and `--verify-roundtrip`.
3. **Fail Closed on Unsupported C Constructs:**
   Never silently emit broken ABI bindings. Unsupported constructs (for example: complex bitfields, `long double`, flexible array members, packed/aligned structs whose Blood `@repr(C)` representation cannot match C layout, `@repr(C, union)` members containing target-sized C integers, unprototyped functions, external records passed/stored by value, or callbacks taking target-sized integer types) are recorded explicitly as structured diagnostics in the IR/codegen report and rejected or replaced only via explicit policy (for example, opaque byte-padded layout-pinned structs via `--opaque-unsupported`).
4. **Make Illegal States Unrepresentable:**
   - Use `Option<T>` instead of sentinel values (`""`, `0`, `-1`, `MAX`).
   - Use `@derive(Copy)` closed enums instead of boolean flag soup.
   - Keep AST/IR graphs in flat `Vec` arenas indexed by strongly typed `u32` ordinal handles.
5. **Proof Over Trust (ABI Layout & Runtime Cross-Verification):**
   Every generated struct/union/enum/constant can emit C11 `_Static_assert` checks (`sizeof`, `_Alignof`, `offsetof`, integer/enum values) and Blood layout checks, plus optional paired C <-> Blood runtime ABI roundtrips (`--verify-roundtrip`) verifying float/string/integer/enum constants, opaque handle null niches, callbacks, and `@repr(C)` struct/union crossing across live FFI.

## Empirical Blood v0.0.25 C-ABI Rules (Verified via `libclang` Probe)

- In Blood memory, `Option<H>`, `Option<Ptr<T>>`, and `std.ffi.CStr` are **16 bytes** (tagged wrappers), while `H` (`@repr(transparent) struct { priv raw: u64 }`), `std.ffi.Ptr<T>`, and `std.ffi.MutPtr<T>` are **8 bytes**.
- Therefore, `@repr(C)` struct fields representing C pointers **must** use `std.ffi.Ptr<T>`, `std.ffi.MutPtr<T>`, `u64`, or `@repr(transparent)` handles — never `Option<...>` or `std.ffi.CStr`.
- `Option<H>`, `Option<Ptr<T>>`, and `Option<std.ffi.CStr>` are marshalled by Blood's `extern service` crossing layer as nullable C pointers (`void *` / `const char *`), including `mut Option<H>` out-parameters.
- `@repr(C)` structs up to 32 bytes (`CXString`, `CXType`, `CXCursor`) pass and return cleanly by value (`move s: S` -> `S`), including inside `extern service` function-pointer callbacks (`fn(move CXCursor, move CXCursor, mut State) -> i32`).
- Function pointers (`fn(...) -> R`) cannot capture state or declare `needs { ... }`, so dynamic AST child collection in `pkg/clang` uses a small C11 visitor collector helper (`shim.c`) rather than fixed-size Blood buffers or unsafe callback hacks.
