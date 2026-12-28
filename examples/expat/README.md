# `expat` Example

Calls system `libexpat` from Blood `v0.0.25`, wiring C element/character-data callbacks into Blood functions, passing `@ptr` slices to `XML_Parse`, and inspecting returned `@repr(C)` `XML_Expat_Version` structs by value.

## Regenerate Bindings

Requires `libexpat1-dev` installed on Linux:

```sh
blood build bindgen.cli.main -o ./blood-bindgen
./blood-bindgen /usr/include/expat.h \
  --pkg-config expat \
  --opaque-unsupported \
  --namespace expat_demo \
  --service Expat \
  --symbol-glob "XML_*" \
  --slice "XML_Parse.s" \
  --verify-roundtrip \
  --verify-blood examples/expat/src/layout_tests.blood \
  -o examples/expat/src/bindings.blood
```

## Verify & Run

```sh
cd examples/expat
blood check
blood lint
blood test
blood run
```
