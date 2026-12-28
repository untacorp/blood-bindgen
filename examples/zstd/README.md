# `zstd` Example

Calls system `libzstd` from Blood `v0.0.25` **without `std.Unsafe`**, combining `--pkg-config libzstd` with explicit `--slice` `@ptr` slice bindings.

## Regenerate Bindings

Requires `libzstd-dev` installed on Linux:

```sh
blood build bindgen.cli.main -o ./blood-bindgen
./blood-bindgen /usr/include/zstd.h \
  --pkg-config libzstd \
  --opaque-unsupported \
  --namespace zstd_demo \
  --service Zstd \
  --symbol-glob "ZSTD_*" \
  --slice "ZSTD_compress.dst" \
  --slice "ZSTD_compress.src" \
  --slice "ZSTD_decompress.dst" \
  --slice "ZSTD_decompress.src" \
  --slice "ZSTD_getFrameContentSize.src" \
  --verify-roundtrip \
  --verify-blood examples/zstd/src/layout_tests.blood \
  -o examples/zstd/src/bindings.blood
```

## Verify & Run

```sh
cd examples/zstd
blood check
blood lint
blood test
blood run
```
