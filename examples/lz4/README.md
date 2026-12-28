# `lz4` Example

Calls system `liblz4` from Blood `v0.0.25` **without `std.Unsafe`**, combining `--pkg-config liblz4` with `@ptr` slice bindings and runtime constant verification.

## Regenerate Bindings

Requires `liblz4-dev` installed on Linux:

```sh
blood build bindgen.cli.main -o ./blood-bindgen
./blood-bindgen /usr/include/lz4.h \
  --pkg-config liblz4 \
  --namespace lz4_demo \
  --service Lz4 \
  --symbol-glob "LZ4_*" \
  --slice "LZ4_compress_default.src" \
  --slice "LZ4_compress_default.dst" \
  --slice "LZ4_decompress_safe.src" \
  --slice "LZ4_decompress_safe.dst" \
  --verify-roundtrip \
  --verify-blood examples/lz4/src/layout_tests.blood \
  -o examples/lz4/src/bindings.blood
```

## Verify & Run

```sh
cd examples/lz4
blood check
blood lint
blood test
blood run
```
