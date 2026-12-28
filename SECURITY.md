# Security Policy

## Supported Versions

Security and ABI-safety fixes are provided for the latest `0.1.x` release on `main`:

| Version | Supported |
|---|---|
| `0.1.x` | Yes |

## Scope

Please report vulnerabilities involving:

- Memory corruption or crashes in the C `libclang` boundary ([`pkg/clang/shim.c`](pkg/clang/shim.c) / [`pkg/clang/sys.blood`](pkg/clang/sys.blood)) when parsing untrusted C headers.
- Command/argument handling bugs when invoking the host C compiler (`$BLOOD_CC` / `clang`) during `--verify`.
- Silent ABI mismatches where `blood-bindgen` emits Blood `@repr(C)` or `extern service` code that disagrees with the C ABI without failing closed or warning.

## Reporting a Vulnerability

**Do not open a public GitHub issue for security-sensitive bugs.**

Report vulnerabilities privately through GitHub's **Security -> Advisories -> Report a vulnerability** form on this repository. Include:

- Affected `blood-bindgen` version or commit SHA
- `blood --version`, LLVM/`libclang` version, and target OS/architecture
- Minimal `.h` reproducer and exact CLI arguments used

You will receive an acknowledgment once triaged, and fixes will be coordinated before public disclosure.
