## Summary

Describe the change and why it is needed.

## Verification

- [ ] `blood check` passes with zero errors
- [ ] `blood lint` passes with `0 lint findings`
- [ ] `blood test` passes (and includes a regression test in `*_tests.blood` where applicable)
- [ ] `(cd examples/c_vec && blood check && blood lint && blood test && blood run)` passes
- [ ] `(cd examples/zstd && blood check && blood lint && blood test && blood run)` passes (when `libzstd-dev` is installed)
