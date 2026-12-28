# `c_vec` Example

Self-contained C library ([`native/c_vec.h`](native/c_vec.h) + [`native/c_vec.c`](native/c_vec.c)) wrapped with [`blood-bindgen`](../../README.md).

## Regenerate Bindings

From the repository root:

```sh
blood build bindgen.cli.main -o ./blood-bindgen
./blood-bindgen examples/c_vec/native/c_vec.h \
  -o examples/c_vec/src/bindings.blood \
  --verify \
  --verify-blood examples/c_vec/src/layout_tests.blood \
  --namespace c_vec \
  --service CVecApi \
  --strip-prefix cvec_ \
  --symbol-glob "cvec_*"
```

## Verify & Run

```sh
cd examples/c_vec
blood check
blood lint
blood test
blood run
```
