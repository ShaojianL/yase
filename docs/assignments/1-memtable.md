# Assignment 1: Memtable (skip list)

**Files:** `include/yase/memtable.h`, `src/memtable.cc` · **Tests:** `memtable_test`

## Goal
Build the in-memory sorted buffer where all writes land first.

## Why a skip list?
We need fast inserts, fast lookups and sorted iteration (so a flush writes a sorted file).

| Structure | Insert | Lookup | Sorted iteration | Notes |
|---|---|---|---|---|
| Hash map | O(1) | O(1) | no | can't produce sorted output |
| Sorted vector | O(n) | O(log n) | yes | inserts shift elements |
| Balanced tree (`std::map`) | O(log n) | O(log n) | yes | rebalancing is fiddly to write |
| **Skip list** | O(log n) avg | O(log n) avg | yes | simple; used by LevelDB and RocksDB |

## How a skip list works
Level 0 is a plain sorted linked list. Each node is also promoted to higher levels by coin flips (50% chance each), so the upper levels skip over many nodes.

```
level 2:  head ───────────────► 30 ──────────────────► nil
level 1:  head ──────► 10 ────► 30 ──────► 50 ───────► nil
level 0:  head ─► 5 ─► 10 ─► 20 ─► 30 ─► 40 ─► 50 ─► nil
```
Search: start at the top level, move right while the next key is smaller, otherwise drop down a level.

## Tasks
1. Implement `Node` and the constructor/destructor (no leaks!).
2. A private helper that finds a key and remembers the "update" pointer at each level.
3. `Put` (insert, or overwrite if the key exists) and `Delete` (a tombstone).
4. `Get`, `SortedEntries`, `Count`, `ApproximateMemoryUsage`.

## Think about
* A tombstone is just an entry with `is_tombstone = true`. Why can't Delete remove the node?
* What max height should you pick? (Hint: log2 of the entries you expect.)

## Done when
`./build/memtable_test` is all green. Run with `-fsanitize=address` once to prove you have no leaks.
