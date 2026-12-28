# `zlib` Example

Calls system `zlib` from Blood `v0.0.25` **without `std.Unsafe`**, mapping input/output byte buffers and mutable `uLongf *destLen` out-parameters cleanly via `@ptr` slices.

## Regenerate Bindings

Requires `zlib1g-dev` installed on Linux:

```sh
blood build bindgen.cli.main -o ./blood-bindgen
./blood-bindgen /usr/include/zlib.h \
  --pkg-config zlib \
  --opaque-unsupported \
  --namespace zlib_demo \
  --service Zlib \
  --symbol-glob "zlib*" \
  --symbol-glob "adler*" \
  --symbol-glob "compress*" \
  --symbol-glob "crc*" \
  --symbol-glob "deflate*" \
  --symbol-glob "get_crc_table" \
  --symbol-glob "gz*" \
  --symbol-glob "inflate*" \
  --symbol-glob "uncompress*" \
  --symbol-glob "z*" \
  --slice "compress2.dest" \
  --slice "compress2.destLen" \
  --slice "compress2.source" \
  --slice "uncompress.dest" \
  --slice "uncompress.destLen" \
  --slice "uncompress.source" \
  --slice "crc32.buf" \
  --verify-roundtrip \
  --verify-blood examples/zlib/src/layout_tests.blood \
  -o examples/zlib/src/bindings.blood
```

## Verify & Run

```sh
cd examples/zlib
blood check
blood lint
blood test
blood run
```
