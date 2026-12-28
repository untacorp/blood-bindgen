# `png` Example

Calls system `libpng` (`1.6`) from Blood `v0.0.25`, encoding an RGBA pixel buffer into a valid PNG byte stream in memory (`png_image_write_to_memory`) and decoding it back (`png_image_begin_read_from_memory` + `png_image_finish_read`) via `--slice` `@ptr` buffers.

## Regenerate Bindings

Requires `libpng-dev` installed on Linux:

```sh
blood build bindgen.cli.main -o ./blood-bindgen
./blood-bindgen /usr/include/png.h \
  --pkg-config libpng \
  --opaque-unsupported \
  --namespace png_demo \
  --service Png \
  --symbol-glob "png_*" \
  --slice "png_sig_cmp.sig" \
  --slice "png_image_begin_read_from_memory.memory" \
  --slice "png_image_finish_read.buffer" \
  --slice "png_image_write_to_memory.memory" \
  --slice "png_image_write_to_memory.memory_bytes" \
  --slice "png_image_write_to_memory.buffer" \
  --verify-roundtrip \
  --verify-blood examples/png/src/layout_tests.blood \
  -o examples/png/src/bindings.blood
```

## Verify & Run

```sh
cd examples/png
blood check
blood lint
blood test
blood run
```
