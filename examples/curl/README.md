# `curl` Example

Calls system `libcurl` from Blood `v0.0.25`, combining `--pkg-config libcurl`, `--wrap-c` + `--variadic` specializations for variadic `curl_easy_setopt`, and offline URL parsing / escaping checks.

## Regenerate Bindings

Requires `libcurl4-openssl-dev` installed on Linux:

```sh
blood build bindgen.cli.main -o ./blood-bindgen
CURL_INC="$(pkg-config --variable=includedir libcurl)/curl"
./blood-bindgen "$CURL_INC/curl.h" \
  --pkg-config libcurl \
  --allow-prefix "$CURL_INC" \
  --opaque-unsupported \
  --namespace curl_demo \
  --service Curl \
  --symbol-glob "curl_*" \
  --wrap-c examples/curl/native/wrappers.c \
  --variadic "curl_easy_setopt=long" \
  --variadic "curl_easy_setopt=cstr" \
  --verify-roundtrip \
  --verify-blood examples/curl/src/layout_tests.blood \
  -o examples/curl/src/bindings.blood
```

Note: for cross-distro portability in version control, [`native/wrappers.c`](native/wrappers.c) includes `<curl/curl.h>` rather than a multiarch-specific header path.

## Verify & Run

```sh
cd examples/curl
blood check
blood lint
blood test
blood run
```
