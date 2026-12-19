#include <gtest/gtest.h>

#include "test_util.h"
#include "yase/sstable.h"

using namespace yase;
using yase::testing::Key;
using yase::testing::TempDir;

namespace {

std::unique_ptr<SSTableReader> WriteAndOpen(const std::string& path, const std::vector<Entry>& entries) {
  EXPECT_TRUE(WriteSSTable(path, entries).ok());
  std::unique_ptr<SSTableReader> reader;
  EXPECT_TRUE(SSTableReader::Open(path, &reader).ok());
  return reader;
}

}  // namespace

TEST(SSTableTest, FoundMissingAndDeleted) {
  TempDir dir;
  auto reader = WriteAndOpen(dir.File("1.sst"), {{"apple", "red", false},
                                                 {"banana", "", true},
                                                 {"cherry", "dark", false}});
  ASSERT_NE(reader, nullptr);

  std::string value;
  LookupResult result;
  ASSERT_TRUE(reader->Get("apple", &value, &result).ok());
  EXPECT_EQ(result, LookupResult::kFound);
  EXPECT_EQ(value, "red");

  ASSERT_TRUE(reader->Get("banana", &value, &result).ok());
  EXPECT_EQ(result, LookupResult::kDeleted);

  ASSERT_TRUE(reader->Get("zebra", &value, &result).ok());
  EXPECT_EQ(result, LookupResult::kNotFound);

  ASSERT_TRUE(reader->Get("aardvark", &value, &result).ok());  // before first key
  EXPECT_EQ(result, LookupResult::kNotFound);
}

TEST(SSTableTest, EmptyTableIsValid) {
  TempDir dir;
  auto reader = WriteAndOpen(dir.File("1.sst"), {});
  ASSERT_NE(reader, nullptr);
  std::string value;
  LookupResult result;
  ASSERT_TRUE(reader->Get("x", &value, &result).ok());
  EXPECT_EQ(result, LookupResult::kNotFound);
}

TEST(SSTableTest, RejectsUnsortedOrDuplicateKeys) {
  TempDir dir;
  EXPECT_FALSE(WriteSSTable(dir.File("a.sst"), {{"b", "1", false}, {"a", "2", false}}).ok());
  EXPECT_FALSE(WriteSSTable(dir.File("b.sst"), {{"a", "1", false}, {"a", "2", false}}).ok());
}

TEST(SSTableTest, ReadAllReturnsEverythingInOrder) {
  TempDir dir;
  std::vector<Entry> input;
  for (int i = 0; i < 100; ++i) input.push_back({Key(i), "v" + std::to_string(i), i % 10 == 0});
  auto reader = WriteAndOpen(dir.File("1.sst"), input);
  ASSERT_NE(reader, nullptr);

  std::vector<Entry> output;
  ASSERT_TRUE(reader->ReadAll(&output).ok());
  ASSERT_EQ(output.size(), input.size());
  for (std::size_t i = 0; i < input.size(); ++i) {
    EXPECT_EQ(output[i].key, input[i].key);
    EXPECT_EQ(output[i].is_tombstone, input[i].is_tombstone);
    if (!input[i].is_tombstone) EXPECT_EQ(output[i].value, input[i].value);
  }
}

TEST(SSTableTest, LargeTableEveryKeyFindable) {
  TempDir dir;
  const int n = 10000;
  std::vector<Entry> input;
  for (int i = 0; i < n; i += 2) input.push_back({Key(i), "v" + std::to_string(i), false});  // even keys only
  auto reader = WriteAndOpen(dir.File("1.sst"), input);
  ASSERT_NE(reader, nullptr);

  std::string value;
  LookupResult result;
  for (int i = 0; i < n; ++i) {
    ASSERT_TRUE(reader->Get(Key(i), &value, &result).ok());
    if (i % 2 == 0) {
      ASSERT_EQ(result, LookupResult::kFound) << Key(i);
      EXPECT_EQ(value, "v" + std::to_string(i));
    } else {
      EXPECT_EQ(result, LookupResult::kNotFound) << Key(i);
    }
  }
}

TEST(SSTableTest, OpeningMissingFileFails) {
  TempDir dir;
  std::unique_ptr<SSTableReader> reader;
  EXPECT_FALSE(SSTableReader::Open(dir.File("nope.sst"), &reader).ok());
}
