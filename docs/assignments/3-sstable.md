# Assignment 3: SSTable

**Files:** `include/yase/sstable.h`, `src/sstable.cc` · **Tests:** `sstable_test`

## Goal
Persist a sorted batch of entries into an immutable file and look keys up in it efficiently.

## Steps (do them in this order)
1. **Version 1: correct.** Write entries one after another. `Get` scans the whole file. Pass all tests.
2. **Benchmark it.** Run `engine_bench` after Assignment 4 and note `BM_EngineReadRandom`. This is your baseline.
3. **Version 2: fast.** Add a sparse index (every Nth key and its file offset), kept in memory by `Open`. `Get` binary-searches the index and scans one small block.
4. **Benchmark again.** Record the speed-up in a short write-up.

## Tasks
* `WriteSSTable`: validate key order, write data, index and footer.
* `SSTableReader::Open`: read the footer, load the index.
* `Get`, `ReadAll`.

## Think about
* Why is a sparse index (one entry per N keys) better than indexing every key?
* What goes wrong if the file is half-written when we crash? (Hint: write to a temp name, then rename.)
* **Stretch:** add a Bloom filter so `BM_EngineReadMissing` skips the disk.

## Done when
`./build/sstable_test` is green.
