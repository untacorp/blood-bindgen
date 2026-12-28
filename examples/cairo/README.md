# `cairo` Example

Calls system `libcairo` from Blood `v0.0.25` **without `std.Unsafe`**, rendering onto an `ARGB32` image surface, exporting PNG output, and verifying surface reload status.

## Regenerate Bindings

Requires `libcairo2-dev` installed on Linux:

```sh
blood build bindgen.cli.main -o ./blood-bindgen
./blood-bindgen /usr/include/cairo/cairo.h \
  --pkg-config cairo \
  --allow-prefix /usr/include/cairo \
  --opaque-unsupported \
  --namespace cairo_demo \
  --service Cairo \
  --symbol-glob "cairo_*" \
  --verify-roundtrip \
  --verify-blood examples/cairo/src/layout_tests.blood \
  -o examples/cairo/src/bindings.blood
```

## Verify & Run

```sh
cd examples/cairo
blood check
blood lint
blood test
blood run
```
