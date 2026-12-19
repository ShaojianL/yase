#include <gtest/gtest.h>

#include <fstream>

#include "test_util.h"
#include "yase/wal.h"

using namespace yase;
using yase::testing::TempDir;

namespace {
Entry Put(const std::string& k, const std::string& v) { return Entry{k, v, false}; }
Entry Del(const std::string& k) { return Entry{k, "", true}; }
}  // namespace

TEST(WalTest, ReadAllOfMissingFileIsEmpty) {
  TempDir dir;
  std::vector<Entry> entries;
  ASSERT_TRUE(WriteAheadLog::ReadAll(dir.File("none.log"), &entries).ok());
  EXPECT_TRUE(entries.empty());
}

TEST(WalTest, AppendedRecordsAreReadBackInOrder) {
  TempDir dir;
  {
    std::unique_ptr<WriteAheadLog> wal;
    ASSERT_TRUE(WriteAheadLog::Open(dir.File("wal.log"), &wal).ok());
    ASSERT_TRUE(wal->Append(Put("a", "1")).ok());
    ASSERT_TRUE(wal->Append(Del("b")).ok());
    ASSERT_TRUE(wal->Append(Put("a", "2")).ok());
  }
  std::vector<Entry> entries;
  ASSERT_TRUE(WriteAheadLog::ReadAll(dir.File("wal.log"), &entries).ok());
  ASSERT_EQ(entries.size(), 3u);
  EXPECT_EQ(entries[0].key, "a");
  EXPECT_EQ(entries[0].value, "1");
  EXPECT_TRUE(entries[1].is_tombstone);
  EXPECT_EQ(entries[2].value, "2");
}

TEST(WalTest, HandlesBinaryAndEmptyData) {
  TempDir dir;
  std::string binary("a\0b\nc", 5);
  {
    std::unique_ptr<WriteAheadLog> wal;
    ASSERT_TRUE(WriteAheadLog::Open(dir.File("wal.log"), &wal).ok());
    ASSERT_TRUE(wal->Append(Put(binary, "")).ok());
    ASSERT_TRUE(wal->Append(Put("k", binary)).ok());
  }
  std::vector<Entry> entries;
  ASSERT_TRUE(WriteAheadLog::ReadAll(dir.File("wal.log"), &entries).ok());
  ASSERT_EQ(entries.size(), 2u);
  EXPECT_EQ(entries[0].key, binary);
  EXPECT_EQ(entries[0].value, "");
  EXPECT_EQ(entries[1].value, binary);
}

TEST(WalTest, ReopeningAppendsInsteadOfOverwriting) {
  TempDir dir;
  for (const char* key : {"first", "second"}) {
    std::unique_ptr<WriteAheadLog> wal;
    ASSERT_TRUE(WriteAheadLog::Open(dir.File("wal.log"), &wal).ok());
    ASSERT_TRUE(wal->Append(Put(key, "v")).ok());
  }
  std::vector<Entry> entries;
  ASSERT_TRUE(WriteAheadLog::ReadAll(dir.File("wal.log"), &entries).ok());
  EXPECT_EQ(entries.size(), 2u);
}

TEST(WalTest, TornLastRecordIsIgnored) {
  TempDir dir;
  {
    std::unique_ptr<WriteAheadLog> wal;
    ASSERT_TRUE(WriteAheadLog::Open(dir.File("wal.log"), &wal).ok());
    ASSERT_TRUE(wal->Append(Put("good", "record")).ok());
    ASSERT_TRUE(wal->Append(Put("torn", std::string(100, 'x'))).ok());
  }
  // Simulate a crash mid-write: chop off the last 10 bytes.
  auto size = std::filesystem::file_size(dir.File("wal.log"));
  std::filesystem::resize_file(dir.File("wal.log"), size - 10);

  std::vector<Entry> entries;
  ASSERT_TRUE(WriteAheadLog::ReadAll(dir.File("wal.log"), &entries).ok());
  ASSERT_EQ(entries.size(), 1u);
  EXPECT_EQ(entries[0].key, "good");
}

TEST(WalTest, ResetEmptiesTheLogButKeepsItUsable) {
  TempDir dir;
  std::unique_ptr<WriteAheadLog> wal;
  ASSERT_TRUE(WriteAheadLog::Open(dir.File("wal.log"), &wal).ok());
  ASSERT_TRUE(wal->Append(Put("old", "x")).ok());
  ASSERT_TRUE(wal->Reset().ok());
  ASSERT_TRUE(wal->Append(Put("new", "y")).ok());

  std::vector<Entry> entries;
  ASSERT_TRUE(WriteAheadLog::ReadAll(dir.File("wal.log"), &entries).ok());
  ASSERT_EQ(entries.size(), 1u);
  EXPECT_EQ(entries[0].key, "new");
}
