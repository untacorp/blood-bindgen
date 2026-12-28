# `cpp_extern_c` Example

Demonstrates parsing a **C++17 header** (`native/ring.hpp`) with both a hidden C++ `namespace ring_internal { class SecretAccum ... }` block and a public `extern "C" { ... }` ABI surface, verified with `--verify-roundtrip` and audited with `blood-bindgen check`.

## Regenerate Bindings

```sh
blood build bindgen.cli.main -o ./blood-bindgen
./blood-bindgen examples/cpp_extern_c/native/ring.hpp \
  --namespace cpp_extern_c_demo \
  --service RingApi \
  --slice "ring_compute.values" \
  --slice "ring_compute.out" \
  --verify-roundtrip \
  --verify-blood examples/cpp_extern_c/src/layout_tests.blood \
  -o examples/cpp_extern_c/src/bindings.blood

./blood-bindgen check examples/cpp_extern_c/native/ring.hpp \
  examples/cpp_extern_c/src/bindings.blood --strict
```

## Verify & Run

```sh
cd examples/cpp_extern_c
blood check
blood lint
blood test
blood run
```
