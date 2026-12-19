#include <gtest/gtest.h>

#include "test_util.h"
#include "yase/engine.h"

using namespace yase;
using yase::testing::Key;
using yase::testing::TempDir;

namespace {

std::unique_ptr<Engine> OpenEngine(const std::string& dir, std::size_t flush_bytes = 4 * 1024 * 1024) {
  Options options;
  options.memtable_flush_bytes = flush_bytes;
  std::unique_ptr<Engine> engine;
  EXPECT_TRUE(Engine::Open(dir, options, &engine).ok());
  return engine;
}

}  // namespace

TEST(EngineTest, PutGetDelete) {
  TempDir dir;
  auto engine = OpenEngine(dir.path());
  ASSERT_NE(engine, nullptr);

  ASSERT_TRUE(engine->Put("k", "v1").ok());
  std::string value;
  ASSERT_TRUE(engine->Get("k", &value).ok());
  EXPECT_EQ(value, "v1");

  ASSERT_TRUE(engine->Put("k", "v2").ok());
  ASSERT_TRUE(engine->Get("k", &value).ok());
  EXPECT_EQ(value, "v2");

  ASSERT_TRUE(engine->Delete("k").ok());
  EXPECT_TRUE(engine->Get("k", &value).IsNotFound());
  EXPECT_TRUE(engine->Get("never-existed", &value).IsNotFound());
}

TEST(EngineTest, DataSurvivesExplicitFlush) {
  TempDir dir;
  auto engine = OpenEngine(dir.path());
  ASSERT_NE(engine, nullptr);
  ASSERT_TRUE(engine->Put("a", "1").ok());
  ASSERT_TRUE(engine->Flush().ok());

  std::string value;
  ASSERT_TRUE(engine->Get("a", &value).ok());
  EXPECT_EQ(value, "1");
}

TEST(EngineTest, NewerValueShadowsOlderSSTable) {
  TempDir dir;
  auto engine = OpenEngine(dir.path());
  ASSERT_NE(engine, nullptr);
  ASSERT_TRUE(engine->Put("k", "old").ok());
  ASSERT_TRUE(engine->Flush().ok());
  ASSERT_TRUE(engine->Put("k", "new").ok());

  std::string value;
  ASSERT_TRUE(engine->Get("k", &value).ok());
  EXPECT_EQ(value, "new");
  ASSERT_TRUE(engine->Flush().ok());
  ASSERT_TRUE(engine->Get("k", &value).ok());
  EXPECT_EQ(value, "new");
}

TEST(EngineTest, TombstoneHidesValueInOlderSSTable) {
  TempDir dir;
  auto engine = OpenEngine(dir.path());
  ASSERT_NE(engine, nullptr);
  ASSERT_TRUE(engine->Put("k", "v").ok());
  ASSERT_TRUE(engine->Flush().ok());
  ASSERT_TRUE(engine->Delete("k").ok());

  std::string value;
  EXPECT_TRUE(engine->Get("k", &value).IsNotFound());
  ASSERT_TRUE(engine->Flush().ok());
  EXPECT_TRUE(engine->Get("k", &value).IsNotFound());
}

TEST(EngineTest, AutomaticFlushWhenMemtableIsFull) {
  TempDir dir;
  auto engine = OpenEngine(dir.path(), /*flush_bytes=*/1024);
  ASSERT_NE(engine, nullptr);
  for (int i = 0; i < 500; ++i) ASSERT_TRUE(engine->Put(Key(i), std::string(50, 'x')).ok());

  int sstables = 0;
  for (const auto& file : std::filesystem::directory_iterator(dir.path()))
    if (file.path().extension() == ".sst") ++sstables;
  EXPECT_GT(sstables, 1);

  std::string value;
  for (int i = 0; i < 500; ++i) ASSERT_TRUE(engine->Get(Key(i), &value).ok()) << Key(i);
}

TEST(EngineTest, RecoversUnflushedWritesFromWalAfterRestart) {
  TempDir dir;
  {
    auto engine = OpenEngine(dir.path());
    ASSERT_NE(engine, nullptr);
    ASSERT_TRUE(engine->Put("a", "1").ok());
    ASSERT_TRUE(engine->Put("b", "2").ok());
    ASSERT_TRUE(engine->Delete("a").ok());
    // Destroyed without Flush(): simulates a crash.
  }
  auto engine = OpenEngine(dir.path());
  ASSERT_NE(engine, nullptr);
  std::string value;
  EXPECT_TRUE(engine->Get("a", &value).IsNotFound());
  ASSERT_TRUE(engine->Get("b", &value).ok());
  EXPECT_EQ(value, "2");
}

TEST(EngineTest, ReopenSeesFlushedAndUnflushedData) {
  TempDir dir;
  {
    auto engine = OpenEngine(dir.path());
    ASSERT_NE(engine, nullptr);
    ASSERT_TRUE(engine->Put("on-disk", "1").ok());
    ASSERT_TRUE(engine->Flush().ok());
    ASSERT_TRUE(engine->Put("in-wal", "2").ok());
  }
  auto engine = OpenEngine(dir.path());
  ASSERT_NE(engine, nullptr);
  std::string value;
  ASSERT_TRUE(engine->Get("on-disk", &value).ok());
  EXPECT_EQ(value, "1");
  ASSERT_TRUE(engine->Get("in-wal", &value).ok());
  EXPECT_EQ(value, "2");

  // New flushes must not overwrite old files.
  ASSERT_TRUE(engine->Put("another", "3").ok());
  ASSERT_TRUE(engine->Flush().ok());
  ASSERT_TRUE(engine->Get("on-disk", &value).ok());
}
