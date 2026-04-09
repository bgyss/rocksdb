# RocksDB macOS Repro Bundle

This directory moves the macOS writable-reopen repro workflow into the
RocksDB checkout so the patched library can be built and validated directly
against Armbar from here.

This branch already includes the experimental pinned table reader backport in
commit `ea6767463` (`Pin table readers through table cache handles`), so there
is no extra patch to apply in this repo before building.

## Build This RocksDB Checkout

Use the local `make` flow first. On this macOS setup, explicitly use Apple
Clang so RocksDB, the repro binaries, and downstream consumers all agree on
the toolchain.

```bash
cd /Users/briangyss/src/rocksdb
CORES=$(sysctl -n hw.ncpu)
make clean
CC=/usr/bin/clang CXX=/usr/bin/clang++ make static_lib -j"$CORES"
CC=/usr/bin/clang CXX=/usr/bin/clang++ make shared_lib -j"$CORES"
```

`make static_lib` is the important check for this branch because it exercises
the release configuration that previously failed in `util/compression.cc` when
Snappy support was disabled and warnings were treated as errors. Using bare
`make` in this shell picked `g++`, which led to separate macOS linker issues.

## Build The Standalone Repro Binaries

The standalone repro programs link most easily against `librocksdb.dylib`, so
the commands below assume `make shared_lib` succeeded.

```bash
cd /Users/briangyss/src/rocksdb
OUT=/tmp/rocksdb-macos-repro
mkdir -p "$OUT"

/usr/bin/clang++ docs/rocksdb-macos-repro/rocksdb_cpp_openonly.cc \
  -std=c++20 \
  -I"$PWD/include" \
  -L"$PWD" \
  -Wl,-rpath,"$PWD" \
  -lrocksdb \
  -o "$OUT/rocksdb_cpp_openonly"

/usr/bin/clang++ docs/rocksdb-macos-repro/rocksdb_cpp_repro_nocreate.cc \
  -std=c++20 \
  -I"$PWD/include" \
  -L"$PWD" \
  -Wl,-rpath,"$PWD" \
  -lrocksdb \
  -o "$OUT/rocksdb_cpp_repro_nocreate"

/usr/bin/clang++ docs/rocksdb-macos-repro/rocksdb_cpp_readonly_norexit.cc \
  -std=c++20 \
  -I"$PWD/include" \
  -L"$PWD" \
  -Wl,-rpath,"$PWD" \
  -lrocksdb \
  -o "$OUT/rocksdb_cpp_readonly_norexit"

/usr/bin/clang docs/rocksdb-macos-repro/rocksdb_c_repro.c \
  -std=c11 \
  -I"$PWD/include" \
  -L"$PWD" \
  -Wl,-rpath,"$PWD" \
  -lrocksdb \
  -o "$OUT/rocksdb_c_repro"
```

## Create A Fresh Armbar DB

Use Armbar's helper to create a multi-column-family DB that contains a
persisted object in the `objects` column family. If the plain shell cannot
find `protoc`, build the helper through Armbar's managed shell with
`direnv exec .`.

```bash
ARMBAR_DIR=/Users/briangyss/.codex/worktrees/3ddf/armbar
cd "$ARMBAR_DIR"
direnv exec . cargo build -p armbar-server --bin store_persistence_helper

ROOT=$(mktemp -d)
DBPATH="$ROOT/db"
ID=$(ARMBAR_STORE_PERSIST_MODE=write \
  ARMBAR_STORE_PERSIST_PATH="$DBPATH" \
  ARMBAR_STORE_PERSIST_VALUE=$(printf 'persistent data' | xxd -p -c 256) \
  target/debug/store_persistence_helper)

echo "$DBPATH"
echo "$ID"
```

## Validate The Writable Reopen Behavior

```bash
OUT=/tmp/rocksdb-macos-repro

"$OUT/rocksdb_cpp_openonly" "$DBPATH"
"$OUT/rocksdb_cpp_repro_nocreate" "$DBPATH" "0x$ID"
"$OUT/rocksdb_cpp_readonly_norexit" "$DBPATH" "0x$ID"
"$OUT/rocksdb_c_repro" "$DBPATH" "0x$ID"
```

Expected results with the current experimental backport:

- `rocksdb_cpp_openonly` should print `opened`
- `rocksdb_cpp_repro_nocreate` should print `persistent data`
- `rocksdb_cpp_readonly_norexit` should print `persistent data`
- `rocksdb_c_repro` should print `persistent data`

If you want to compare against stock `v11.0.4`, check out the tag directly or
create a separate branch from it, rebuild, and rerun the same matrix.
