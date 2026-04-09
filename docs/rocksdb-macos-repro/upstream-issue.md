# Draft Upstream Issue

Title:

`DB::Open(..., column_families)` crashes on macOS arm64 for existing multi-CF DB, while `OpenForReadOnly(..., column_families)` and `ldb` succeed

Environment:

- macOS on Apple Silicon (`arm64`)
- reproduced from a RocksDB `v11.0.4` branch
- branch also tested with an experimental backport of `main`'s pinned table
  reader / `TableCache` changes

Summary:

For an existing RocksDB database with multiple column families:

- `ldb list_column_families` works
- `ldb get` works
- native C++ `DB::OpenForReadOnly(..., cfs)` + `Get()` works
- native C++ `DB::Open(..., cfs)` previously crashed with exit `133`
- the writable crash could happen even in an open-only program before `Get()`

Observed crash:

- `lldb` stopped in `rocksdb::TableCache::FindTable(...)`
- stop reason:
  `EXC_BREAKPOINT (code=1, subcode=...)`

Important narrowing:

- This did not look like a data-corruption problem in the DB itself.
- The same on-disk DB was readable through `ldb` and through native C++
  `OpenForReadOnly`.
- The problem looked specific to the writable reopen/open path on macOS arm64.

Minimal repro shape:

1. Create a DB with CFs `default, objects, sessions, repos, opheads`
2. Write a key/value into `objects`
3. Exit process
4. In a new process:
   - `DB::OpenForReadOnly(..., cfs)` + `Get()` succeeds
   - `DB::Open(..., cfs)` used to fail in `TableCache::FindTable`

Repro files:

- `rocksdb_cpp_openonly.cc`
- `rocksdb_cpp_repro_nocreate.cc`
- `rocksdb_cpp_readonly_norexit.cc`
- `rocksdb_c_repro.c`

Result matrix to include when filing:

| Path | Result |
|---|---|
| `ldb list_column_families` | success |
| `ldb get` | success |
| C++ `OpenForReadOnly(..., cfs)` + `Get()` | success |
| C++ `Open(..., cfs)` open-only | reproduce current result |
| C++ `Open(..., cfs)` + `Get()` | reproduce current result |
| C API `rocksdb_open_column_families` + `rocksdb_get_cf` | reproduce current result |

Extra note:

This branch carries an experimental backport of pinned table reader /
`TableCache` changes from `main`, which is useful for narrowing. If the issue
still reproduces after that backport, the remaining bug likely lives elsewhere
in the writable open / recovery path.
