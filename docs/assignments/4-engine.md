# Assignment 4: Engine

**Files:** `include/yase/engine.h`, `src/engine.cc` · **Tests:** `engine_test`

## Goal
Combine the memtable, WAL and SSTables into a working key-value store.

## Algorithms

**Put/Delete:** append to WAL → apply to memtable → if `ApproximateMemoryUsage() >= memtable_flush_bytes`, `Flush()`.

**Flush:** write the memtable's `SortedEntries()` to `<next number>.sst` → open a reader for it and add it to `sstables_` → clear the memtable (make a fresh one) → `wal_->Reset()`.

**Get:** ask the memtable; then each SSTable newest to oldest. The first layer that answers `kFound` or `kDeleted` decides the result. `kDeleted` means NotFound. Never look at older layers.

**Open:** create the directory; open `*.sst` files in number order; replay `wal.log` into the memtable; open the WAL for appending. Set `next_file_number_` past the highest existing file.

## Think about
* Why must the SSTable be fully written before the WAL is reset?
* Why does Get search newest first?
* What breaks if two files get the same number after a restart?

## Stretch goals (pick one)
* Compaction: merge all SSTables into one, dropping shadowed values and tombstones.
* An iterator/range scan `Scan(start, end)` merging the memtable and SSTables.
* Bloom filters.

## Done when
`ctest --test-dir build` is all green and `engine_bench` runs without errors.
