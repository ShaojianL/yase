# Assignment 2: Write-ahead log (WAL)

**Files:** `include/yase/wal.h`, `src/wal.cc` · **Tests:** `wal_test`

## Goal
Make writes survive a crash. Every write is appended to a file *before* it is applied to the memtable. After a crash we replay the file.

## Record format
Design your own, but it needs:
* the key length, the value length, and a tombstone flag, so records can be parsed;
* a **checksum**, so a half-written record is detected.

Suggested: `[crc32][key_len][value_len][type][key][value]`

## Tasks
1. `Open`: open the file in append mode.
2. `Append`: serialize one record, write it, flush.
3. `ReadAll`: parse records until EOF. Stop quietly at a truncated or bad-checksum **last** record.
4. `Reset`: truncate the file.

## Think about
* `flush()` pushes data to the OS. `fsync()` pushes it to the disk. What does each protect against? (Reading: why do databases make this a configurable option?)
* What if the crash tears a record in the middle of the file, not at the end?

## Done when
`./build/wal_test` is green, including the torn-record test.
