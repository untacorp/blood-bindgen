# `sqlite` Example

Calls system `libsqlite3` from Blood `v0.0.25`, creating an in-memory database, creating tables, executing parameterized `INSERT` / `SELECT` statements, and running `sqlite3_exec` row callbacks from C back into Blood.

## Regenerate Bindings

Requires `libsqlite3-dev` installed on Linux:

```sh
blood build bindgen.cli.main -o ./blood-bindgen
./blood-bindgen /usr/include/sqlite3.h \
  --pkg-config sqlite3 \
  --opaque-unsupported \
  --namespace sqlite_demo \
  --service Sqlite \
  --symbol-glob "sqlite3_*" \
  --verify-roundtrip \
  --verify-blood examples/sqlite/src/layout_tests.blood \
  -o examples/sqlite/src/bindings.blood
```

## Verify & Run

```sh
cd examples/sqlite
blood check
blood lint
blood test
blood run
```
