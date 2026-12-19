// engine_bench.cc -- performance measurements, built on Google Benchmark.
//
// Run:   ./build/engine_bench
// Notes: build in Release mode (the default in our CMakeLists), close other
//        heavy programs, and compare runs only on the same machine.
// Details: docs/benchmarking.md
//
// Each benchmark reports time per operation and operations/second.
// Add your own once the basics work!

#include <benchmark/benchmark.h>

#include <random>

#include "../tests/test_util.h"
#include "yase/engine.h"
#include "yase/memtable.h"

using namespace yase;
using yase::testing::Key;
using yase::testing::TempDir;

namespace {

constexpr int kValueSize = 100;
constexpr int kPreloadKeys = 100000;

std::unique_ptr<Engine> OpenEngine(const TempDir& dir) {
  std::unique_ptr<Engine> engine;
  Status s = Engine::Open(dir.path(), Options{}, &engine);
  if (!s.ok()) return nullptr;
  return engine;
}

}  // namespace

// ---- Memtable alone: isolates the skip list from any disk I/O ----

static void BM_MemtableInsertRandom(benchmark::State& state) {
  std::mt19937 rng(42);
  const std::string value(kValueSize, 'v');
  for (auto _ : state) {
    Memtable table;
    for (int i = 0; i < 10000; ++i) table.Put(Key(rng() % 1000000), value);
    benchmark::DoNotOptimize(table.Count());
  }
  state.SetItemsProcessed(state.iterations() * 10000);
}
BENCHMARK(BM_MemtableInsertRandom);

// ---- Whole engine ----

static void BM_EngineWriteSequential(benchmark::State& state) {
  TempDir dir;
  auto engine = OpenEngine(dir);
  if (!engine) return state.SkipWithError("Engine::Open failed (not implemented yet?)");
  const std::string value(kValueSize, 'v');
  int i = 0;
  for (auto _ : state) {
    if (!engine->Put(Key(i++), value).ok()) return state.SkipWithError("Put failed");
  }
  state.SetItemsProcessed(state.iterations());
}
BENCHMARK(BM_EngineWriteSequential);

static void BM_EngineReadRandom(benchmark::State& state) {
  TempDir dir;
  auto engine = OpenEngine(dir);
  if (!engine) return state.SkipWithError("Engine::Open failed (not implemented yet?)");
  const std::string value(kValueSize, 'v');
  for (int i = 0; i < kPreloadKeys; ++i) engine->Put(Key(i), value);
  engine->Flush();  // measure reads from SSTables, not just the memtable

  std::mt19937 rng(42);
  std::string out;
  for (auto _ : state) {
    Status s = engine->Get(Key(rng() % kPreloadKeys), &out);
    if (!s.ok()) return state.SkipWithError("Get failed");
    benchmark::DoNotOptimize(out);
  }
  state.SetItemsProcessed(state.iterations());
}
BENCHMARK(BM_EngineReadRandom);

static void BM_EngineReadMissing(benchmark::State& state) {
  TempDir dir;
  auto engine = OpenEngine(dir);
  if (!engine) return state.SkipWithError("Engine::Open failed (not implemented yet?)");
  const std::string value(kValueSize, 'v');
  for (int i = 0; i < kPreloadKeys; ++i) engine->Put(Key(i), value);
  engine->Flush();

  std::mt19937 rng(42);
  std::string out;
  for (auto _ : state) {
    // Keys beyond kPreloadKeys never exist: the worst case for a reader.
    benchmark::DoNotOptimize(engine->Get(Key(kPreloadKeys + rng() % kPreloadKeys), &out));
  }
  state.SetItemsProcessed(state.iterations());
}
BENCHMARK(BM_EngineReadMissing);
