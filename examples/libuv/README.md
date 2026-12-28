# `libuv` Example

Calls system `libuv` from Blood `v0.0.25`, allocating opaque `uv_loop_s` and timer handles sized cleanly against verified ABI bindings, running `uv_run(UV_RUN_DEFAULT)` with repeating Blood timer callbacks, and shutting down cleanly via `uv_close` + `uv_loop_close`.

## Regenerate Bindings

Requires `libuv1-dev` installed on Linux:

```sh
blood build bindgen.cli.main -o ./blood-bindgen
./blood-bindgen /usr/include/uv.h \
  --pkg-config libuv \
  --allow-prefix /usr/include/uv \
  --opaque-unsupported \
  --namespace libuv_demo \
  --service Libuv \
  --symbol-glob "uv_*" \
  --verify-roundtrip \
  --verify-blood examples/libuv/src/layout_tests.blood \
  -o examples/libuv/src/bindings.blood
```

## Verify & Run

```sh
cd examples/libuv
blood check
blood lint
blood test
blood run
```
