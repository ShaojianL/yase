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
2. `Append`: serialize one record and write it to the file.
3. `ReadAll`: parse records until EOF. Stop quietly at a truncated or bad-checksum **last** record.
4. `Reset`: truncate the file.

## Think about
* We skip `fsync()` on purpose. Real databases call it to survive a power cut, at a large speed cost. What failure does a plain `write()` still protect against? (Reading: why do databases make fsync configurable?)
* What if the crash tears a record in the middle of the file, not at the end?

## Done when
`./build/wal_test` is green, including the torn-record test.
