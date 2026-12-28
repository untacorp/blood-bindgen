# Contributing to `blood-bindgen`

Thank you for your interest in improving `blood-bindgen`!

## Development Workflow

1. Ensure Blood `0.0.25` and LLVM/Clang 22 (`libclang-22-dev`) are installed on Linux.
2. Run the full verification suite after making changes:
   ```sh
   blood check
   blood lint
   blood test
   blood build bindgen.cli.main -o ./blood-bindgen
   ```
3. Also verify the included examples still check, lint, test, and execute cleanly (install system dev headers as listed in each example's README and `.github/workflows/ci.yml`):
   ```sh
   for ex in c_vec zstd lz4 zlib sqlite expat png cairo libuv curl cpp_extern_c; do
     (cd "examples/$ex" && blood check && blood lint && blood test && blood run)
   done
   ```

## Engineering Guidelines

- **Pure core, effects at edges:** Keep `pkg/ir` and `pkg/codegen` pure (`caps: []`); isolate `libclang` FFI in `pkg/clang` and filesystem/process orchestration in `app/blood-bindgen`.
- **Fail closed on unsafe ABI constructs:** Never emit Blood types whose memory layout silently diverges from the host C ABI. Prefer explicit `UnsupportedReason` diagnostics paired with regression tests in `*_tests.blood`.
- **Zero lint warnings:** All contributions must pass `blood check`, `blood lint` (`0 lint findings`), and `blood test`.
