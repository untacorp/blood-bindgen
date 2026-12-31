# `blood-bindgen`

[![BloodPkg](https://bloodpkg.org/badge/untacorp/blood-bindgen.svg)](https://bloodpkg.org/pkg/untacorp/blood-bindgen/)

**Pure Blood (`v0.0.25`)** ABI-verified C header to Blood FFI binding generator backed by `libclang` — built natively in Blood with pure (`caps: []`) IR and codegen libraries and zero Python/scripting runtime dependencies.

## Prerequisites

- **Blood toolchain:** `0.0.25` (pinned in [`workspace.blood`](workspace.blood))
- **Platform & C toolchain:** Currently targets Linux (`x86_64`) with **LLVM / `libclang` 22** (`clang`, `libclang-22-dev`).

> [!NOTE]
> [`pkg/clang/package.blood`](pkg/clang/package.blood) configures `linux: Link` with `-I/usr/lib/llvm-22/include` and `libs: ["clang-22"]` (Blood enforces strict allowed system include/library prefixes in `package.blood`). Update [`pkg/clang/package.blood`](pkg/clang/package.blood) if targeting another LLVM version or platform prefix (e.g., `/usr/local/include` + `/opt/homebrew/lib`).

## Workspace Architecture

- [`pkg/ir`](pkg/ir/package.blood) (`bindgen.ir`, `caps: []`): Pure flat-arena C ABI intermediate representation with typed ordinal IDs (`TypeId`, `DeclId`, `FileId`), source path interning, USR deduplication, explicit `UnsupportedReason` diagnostics, and structural/cycle/layout invariant validation.
- [`pkg/codegen`](pkg/codegen/package.blood) (`bindgen.codegen`, `caps: []`): Pure deterministic IR-to-Blood translator and multi-file FFI auditor split across naming (`naming.blood`, `names.blood`), ABI layout checks (`layout.blood`), type conversion (`type_map.blood`), planning (`mapper.blood`), emitters (`emit_blood.blood`, `emit_verify.blood`, `emit_wrap.blood`), Blood FFI parser (`blood_parse.blood`), and ABI auditor (`audit.blood`).
- [`pkg/clang`](pkg/clang/package.blood) (`bindgen.clang`): Isolated `libclang` FFI boundary (`shim.c` dynamic cursor collector, `extern "C"` linkage block detection, `CXString`/token cleanup, `CXUnsavedFile` `#define` expression probe via `clang_Cursor_Evaluate`, `linear` RAII wrappers, `CxTypeKey` memoization, and `static`/`inline` linkage detection) producing validated `bindgen.ir.TranslationUnit` values.
- [`app/blood-bindgen`](app/blood-bindgen/package.blood) (`blood-bindgen`, entry `bindgen.cli.main`): CLI tool (`std.cli`) with default/`generate` and `check` subcommands, `$PKG_CONFIG` resolver, and dual C/Blood verifier (`--verify` C11 `_Static_assert`s via `$BLOOD_CC` / `clang` plus `--verify-roundtrip` runtime C <-> Blood ABI probes, sharing `--std`, `--target`, `-I`, `--isystem`, `-D`, and `--clang-arg` with `libclang`).

See [`docs/architecture.md`](docs/architecture.md) for invariants and verified Blood C-ABI rules.

## Build, Verify & Library Usage

```sh
blood check
blood lint
blood test
blood build bindgen.cli.main -o ./blood-bindgen
```

To use the pure IR or codegen packages directly as dependencies in another Blood package:

```sh
blood pkg add github:untacorp/blood-bindgen@v0.1.1 --path pkg/codegen --name bindgen.codegen
```

## Quick Start

Eleven complete, verified examples are included under `examples/`:

| Example | Library / Feature Demonstrated | `std.Unsafe` |
|---|---|---|
| [`examples/c_vec`](examples/c_vec/README.md) | Self-contained C library with Blood callbacks and `@repr(C)` structs | — |
| [`examples/zstd`](examples/zstd/README.md) | System `libzstd` compression roundtrip via `--pkg-config` and `--slice` | None |
| [`examples/lz4`](examples/lz4/README.md) | System `liblz4` fast block compression roundtrip via `--slice` | None |
| [`examples/zlib`](examples/zlib/README.md) | System `zlib` `compress2`/`uncompress`/`crc32` with mutable `@ptr` out-params | None |
| [`examples/sqlite`](examples/sqlite/README.md) | System `libsqlite3` in-memory SQL, prepared statements, and `sqlite3_exec` callbacks | Uses `std.Unsafe` |
| [`examples/expat`](examples/expat/README.md) | System `libexpat` streaming XML parser with callbacks and value-returned `@repr(C)` version struct | None |
| [`examples/png`](examples/png/README.md) | System `libpng` RGBA image encode/decode in memory via `--slice` buffers | Uses `std.Unsafe` |
| [`examples/cairo`](examples/cairo/README.md) | System `libcairo` `ARGB32` vector rendering and PNG reload verification | None |
| [`examples/libuv`](examples/libuv/README.md) | System `libuv` event loop + repeating timer callbacks + clean shutdown | Uses `std.Unsafe` |
| [`examples/curl`](examples/curl/README.md) | System `libcurl` `--wrap-c` + `--variadic` specializations and URL parser API | Uses `std.Unsafe` |
| [`examples/cpp_extern_c`](examples/cpp_extern_c/README.md) | C++17 header with private `namespace` + `extern "C"` ABI verified via `--verify-roundtrip` | None |

```sh
./blood-bindgen examples/c_vec/native/c_vec.h \
  -o examples/c_vec/src/bindings.blood \
  --verify \
  --verify-blood examples/c_vec/src/layout_tests.blood \
  --namespace c_vec \
  --service CVecApi \
  --strip-prefix cvec_ \
  --symbol-glob "cvec_*"

(cd examples/c_vec && blood check && blood lint && blood test && blood run)
(cd examples/zstd && blood check && blood lint && blood test && blood run)
```

## Usage & Options

```sh
blood-bindgen path/to/header.h \
  -o bindings.blood \
  --namespace mylib \
  --service MyLib \
  --strip-prefix mylib_ \
  --symbol-glob "mylib_*" \
  --verify \
  --verify-c verify_layout.c \
  --verify-blood verify_layout_tests.blood \
  --manifest ffi_symbols.txt
```

### Key Options

- `--std <STD>`: C language standard passed identically to `libclang` and `--verify` layout checks (default: `gnu11`).
- `--pkg-config <PKG>`: Query compiler (`-I`, `-isystem`, `-D`, `-pthread`) and linker (`-l`, `-L`) flags via `$PKG_CONFIG` / `pkg-config` for both parsing/verification and the generated `ffi` manifest (repeatable).
- `-l <LIB>` / `-L <DIR>`: Add native libraries (`libs`) and library search directories (`ld_flags: ["-L..."]`) directly to the generated manifest `common: Link` block.
- `-I <DIR>` / `--isystem <DIR>` / `-D <MACRO>` / `--clang-arg <ARG>`: Preprocessor and compiler arguments forwarded consistently to AST parsing and `--verify`.
- `--target <TRIPLE>`: Forward target triple to Clang AST parsing and `--verify` layout checks (`$BLOOD_CC` overrides the C compiler binary, defaulting to `clang`).
- `--allow-prefix <PATH>`: Include declarations from headers under `PATH` even when resolved inside system include directories (repeatable).
- `--symbol-glob <GLOB>`: Emit `ffi: Ffi { symbols: [...] }` wildcard pattern(s) instead of listing every symbol individually.
- `--slice <FN.PARAM>`: Explicitly map pointer/array buffer parameters (matching `<function_glob>.<param_glob>`) to Blood `@ptr Option<[T]>` (`const`) or `@ptr mut [T]` (`mut`) slices so callers can pass `str`, `[T]`, or `Vec<T>` without `std.Unsafe`. Fails closed if invalid, unmatched, or targeting non-buffer/opaque parameters.
- `--wrap-c <FILE>` / `--wrap-prefix <PREFIX>`: Emit C wrapper shims into `<FILE>` (default symbol prefix `blood_wrap_`) for `static inline` C helpers, `extern` global variables (getters, array decay getters, and mutable setters), and `--variadic` specializations; automatically adds `c_sources`/`c_flags` and wrapper globs to `--manifest` and syntax-checks the generated C during `--verify`.
- `--variadic <FN=TYPES>`: Specialize variadic C functions (with `--wrap-c`) into fixed-arity C wrappers + Blood methods (e.g. `--variadic "curl_easy_setopt=long" --variadic "curl_easy_setopt=cstr"`; supported tokens: `i32`, `u32`, `i64`, `u64`, `long`, `ulong`, `size`, `ssize`, `f64`, `cstr`, `ptr`, `mut_ptr`, `void`).
- `--verify` / `--verify-roundtrip`: `--verify` compiles generated C11 `_Static_assert`s checking struct/enum `sizeof`/`_Alignof`/`offsetof`, enum values, integer `#define` constants, and `--wrap-c` syntax via `$BLOOD_CC` / `clang`; `--verify-roundtrip` also compiles and runs a temporary Blood + C static-library test package asserting runtime constant parity (`f64`, `str`, integers, enums), opaque handle null niches, callbacks, and `@repr(C)` struct/union ABI roundtrips.
- `--no-macros` / `--no-macro-probe`: Skip all `#define` constants (`--no-macros`) or skip probing multi-token `#define` expression macros (`--no-macro-probe`).
- `--opaque-unsupported`: Emit layout-pinned opaque byte-array structs (`priv raw_bytes: [u8; N]`) instead of skipping records with bitfields, Blood-incompatible `@repr(C)` alignment/packing, or union members with target-sized integers.
- `--include-system` / `--strict` / `-q`: Include all system headers, exit with status `2` on any unsupported declaration diagnostic, or suppress diagnostic summaries on stderr.

### Auditing Existing Bindings (`blood-bindgen check`)

Audit hand-written or generated `.blood` FFI files (including multi-file modules and `extern "C"` blocks inside `.hpp`/`.cpp` headers) against a header without regenerating code:

```sh
blood-bindgen check /usr/include/zstd.h examples/zstd/src/bindings.blood \
  --pkg-config libzstd \
  --strict

blood-bindgen check path/to/header.h types.blood api.blood --format json
```

- Verifies `@repr(C)` / `@repr(C, union)` field offsets, total `sizeof`, alignment (`@align`), transparent enum widths/signedness, opaque handle usage, forbidden 16-byte struct fields (`Option<...>`, `CStr`), union target-int restrictions, `extern service` parameter passing (`@ptr` slices vs bare slices, `move`, `mut`, callbacks, `static inline`/variadic/global rejections), and `pub const` parity.
- Supports `--format text|json`, `--pkg-config`, `-I`, `--isystem`, `-D`, `--std`, `--clang-arg`, `--target`, `--allow-prefix`, `--no-macros`, `--no-macro-probe`, `--include-system`, `--allow-missing-symbols`, `--strict` (exit `2` on warnings; `1` on errors), and `-q`.
- Headers ending in `.hpp`, `.hh`, `.hxx`, `.cpp`, `.cc`, or `.cxx` automatically default to C++ parsing (`-x c++ -std=c++17`) and extract/audit `extern "C"` declarations while skipping C++-linkage items. (`generate <HEADER> [OPTIONS]` is also accepted as an explicit alias for the default generation mode.)

## Tested System Headers (`0.1.1`)

Verified on Linux `x86_64` against `--verify-roundtrip`, `blood check`, `blood lint`, `blood test`, `blood run`, and `blood-bindgen check --strict`:

| Header | Flags Used | Generated Functions / Constants |
|---|---|---|
| `/usr/include/lz4.h` | `--pkg-config liblz4 --slice ...` | 44 fns, 16 consts |
| `/usr/include/zstd.h` | `--pkg-config libzstd --opaque-unsupported --slice ...` | 68 fns, 112 consts |
| `/usr/include/zlib.h` | `--pkg-config zlib --opaque-unsupported --slice ...` | 86 fns, 39 consts |
| `/usr/include/sqlite3.h` | `--pkg-config sqlite3 --opaque-unsupported` | 287 fns, 509 consts |
| `/usr/include/expat.h` | `--pkg-config expat --opaque-unsupported --slice ...` | 68 fns, 89 consts |
| `/usr/include/png.h` | `--pkg-config libpng --opaque-unsupported --slice ...` | 251 fns, 258 consts |
| `/usr/include/x86_64-linux-gnu/curl/curl.h` | `--pkg-config libcurl --allow-prefix ... --opaque-unsupported --wrap-c ... --variadic ...` | 83 fns (incl. 2 wrappers), 1196 consts |
| `/usr/include/uv.h` | `--pkg-config libuv --allow-prefix /usr/include/uv --opaque-unsupported` | 313 fns, 288 consts |
| `/usr/include/cairo/cairo.h` | `--pkg-config cairo --allow-prefix /usr/include/cairo --opaque-unsupported` | 339 fns, 235 consts |

(Earlier `0.1.0` smoke verification also covered `/usr/include/archive.h` (`282 fns, 75 consts`) and `/usr/include/SDL3/SDL.h` (`1209 fns, 2076 consts`) via `--verify` + `blood check`.)

## Known Limitations

- Targets C ABI declarations in `.h`/`.c` headers and `extern "C"` blocks inside C++ headers (`.hpp`/`.hh`/`.hxx`/`.cpp`); C++-linkage namespaces, classes, and templates outside `extern "C"` are excluded.
- Unspecialized variadic C functions (`...` without matching `--variadic` + `--wrap-c`), `va_list`, `long double`, `_Complex`, SIMD vectors, and callbacks taking target-sized integers (`CSize`, `CLong`, `CULong`) fail closed with structured warnings.
- `#define` expression probing evaluates compile-time constant integers, floats, strings, enum aliases, and bitmask/arithmetic expressions; function-like macros, non-constant runtime expressions, and macro-generated API declarations (e.g. `fftw3.h`, `pcre2.h`) are not expanded into functions.
- Generated bindings are raw `extern service` interfaces (`Option<Ptr<T>>`, `Option<MutPtr<T>>`, handles); safe RAII/`linear` wrappers are left to consumer crates.

## Related Projects & Community

- [`DiegoCraft26/blood-bindgen`](https://github.com/DiegoCraft26/blood-bindgen) — A companion Python-based Blood FFI generator, runtime verifier, and binding auditor (`check` command, `--wrap`, `--pkg-config`, and `@ptr` slice ergonomics) that inspired workflow features such as `--pkg-config`, `--slice`, and `--wrap-c`/`--variadic` as we build a 100% Blood-native implementation and reusable Blood packages.

## License

[`LICENSE`](LICENSE) — MIT License, matching the Blood project ecosystem.

Generated `.blood` binding files emitted by `blood-bindgen` carry no license restrictions from `blood-bindgen` itself; they remain subject only to your own project and upstream C header terms.
