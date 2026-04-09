# Patch Notes

This checkout carries the experimental `main`-derived backport as commit
`ea6767463`:

- `Pin table readers through table cache handles`

Intent:

- Backport a subset of RocksDB `main` changes around:
  - `TableCache`
  - pinned table readers
  - file lifetime / manifest interaction cleanup

Files touched by the backport:

- `db/version_edit.h`
- `db/version_edit.cc`
- `db/table_cache.h`
- `db/table_cache.cc`
- `db/table_cache_sync_and_async.h`
- `db/version_builder.cc`
- `db/version_set.cc`
- `db/db_impl/db_impl_files.cc`
- `db/db_impl/db_impl.cc`
- `db/compaction/compaction_picker_fifo.cc`
- `db/version_edit_handler.h`
- `db/db_impl/compacted_db_impl.cc`

What this branch adds on top:

- a repo-local repro bundle in `docs/rocksdb-macos-repro`
- a small `util/compression.cc` fix so `make static_lib` succeeds in release
  builds when Snappy is not enabled

Current interpretation:

- The pinned-reader backport is now applied in-tree for easier validation.
- The Armbar-facing repro flow can be driven entirely from this RocksDB repo.
