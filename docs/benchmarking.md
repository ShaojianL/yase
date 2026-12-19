# Benchmarking

Tests tell us the engine is **correct**. Benchmarks tell us it is **fast**. A
number is only useful when it is repeatable, so follow the rules below.

## Tools used and available

| Tool | What it is | Use it for |
|---|---|---|
| **Google Benchmark** (used here) | C++ micro-benchmark library. Runs a loop until timing is stable, reports ns/op | Comparing two versions of one function (e.g. SSTable scan vs index) |
| **db_bench** (LevelDB/RocksDB) | The standard storage-engine benchmark: fillseq, fillrandom, readrandom, ... | Our workloads are modelled on it. Run it on LevelDB to get a reference point |
| **YCSB** | Industry workload generator (A: 50/50 read-update, C: read-only, ...) | Comparing against real databases. It would need a small adapter, which is a good stretch project |
| `perf` (Linux), Instruments (macOS) | Profilers that show *where* time goes | Finding why a benchmark is slow |
| `fio` | Raw disk throughput tester | Knowing the hardware's ceiling |

## What we measure

| Benchmark | Question it answers |
|---|---|
| `BM_MemtableInsertRandom` | How fast is the skip list alone, with no I/O? |
| `BM_EngineWriteSequential` | Write throughput, including the WAL and flushes (no fsync, see Assignment 2) |
| `BM_EngineReadRandom` | Read latency when keys are in SSTables (index quality) |
| `BM_EngineReadMissing` | Cost of looking up a key that does not exist (what Bloom filters fix) |

Key metrics: **throughput** (ops/sec), **latency** (ns per op; tail latency such as p99 matters in real systems), and later **write amplification** (bytes written to disk ÷ bytes the user wrote).

## Running

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release   # never benchmark a Debug build
cmake --build build -j
./build/engine_bench
./build/engine_bench --benchmark_filter=ReadRandom --benchmark_repetitions=5
./build/engine_bench --benchmark_out=results/before.json --benchmark_out_format=json
```

## Good habits
1. **Release build only.**
2. **Change one thing at a time**, and re-run the same benchmark before and after.
3. Use `--benchmark_repetitions` and look at the median, not a single run.
4. Keep the same machine, power mode and background load.
5. Write down the result and what you changed (a table in your report).
6. The OS page cache makes disk reads look fast. Be honest about which case you measured.
