# YASE: Yet Another Storage Engine

A small LSM-tree key-value store, built as a course project. You implement four
modules from the bottom up. Each module has a header (the contract), a stub
(your work), a handout, and tests.

```
Put/Delete ──► WAL (disk) ──► Memtable (RAM, skip list) ──full──► SSTable (disk, immutable)
Get ◄── Memtable ◄── newest SSTable ◄── ... ◄── oldest SSTable
```

## Layout

| Path | Purpose |
|---|---|
| `include/yase/` | Public headers: **read these first**, they are the contract |
| `src/` | Implementations. Every `TODO(student)` is yours |
| `tests/` | One GoogleTest file per module |
| `benchmarks/` | Google Benchmark performance tests |
| `docs/assignments/` | One handout per assignment |
| `docs/benchmarking.md` | How we measure performance |

## Assignments (do them in order)

| # | Module | Handout | Test target |
|---|---|---|---|
| 1 | Memtable (skip list) | [1-memtable.md](docs/assignments/1-memtable.md) | `memtable_test` |
| 2 | Write-ahead log | [2-wal.md](docs/assignments/2-wal.md) | `wal_test` |
| 3 | SSTable | [3-sstable.md](docs/assignments/3-sstable.md) | `sstable_test` |
| 4 | Engine | [4-engine.md](docs/assignments/4-engine.md) | `engine_test` |

`status.h` and `entry.h` are provided. You don't edit them.

## Build and run

```sh
cmake -S . -B build          # first run downloads GoogleTest and Google Benchmark
cmake --build build -j
./build/memtable_test        # run one module's tests
ctest --test-dir build       # run everything
./build/engine_bench         # benchmarks
```

In CLion, open the folder and pick a `*_test` target from the run configurations.

## Rules of the house

* Write for the reader. Clear names beat clever tricks. Comment *why*, not *what*.
* Modules only talk through their headers, so you can finish them in any order a test allows.
* Tests start out failing. Your job is to turn them green, then run the benchmarks.
