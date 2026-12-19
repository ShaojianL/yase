#include <gtest/gtest.h>

#include "test_util.h"
#include "yase/memtable.h"

using namespace yase;
using yase::testing::Key;

TEST(MemtableTest, GetOnEmptyReturnsNotFound) {
  Memtable table;
  std::string value;
  EXPECT_EQ(table.Get("missing", &value), LookupResult::kNotFound);
}

TEST(MemtableTest, PutThenGet) {
  Memtable table;
  table.Put("apple", "red");
  std::string value;
  ASSERT_EQ(table.Get("apple", &value), LookupResult::kFound);
  EXPECT_EQ(value, "red");
}

TEST(MemtableTest, PutOverwritesExistingKey) {
  Memtable table;
  table.Put("apple", "red");
  table.Put("apple", "green");
  std::string value;
  ASSERT_EQ(table.Get("apple", &value), LookupResult::kFound);
  EXPECT_EQ(value, "green");
  EXPECT_EQ(table.Count(), 1u);
}

TEST(MemtableTest, DeleteLeavesTombstone) {
  Memtable table;
  table.Put("apple", "red");
  table.Delete("apple");
  std::string value;
  EXPECT_EQ(table.Get("apple", &value), LookupResult::kDeleted);
  EXPECT_EQ(table.Count(), 1u);
}

TEST(MemtableTest, DeleteOfUnknownKeyStillRecordsTombstone) {
  // The key may live in an older SSTable, so we must remember the delete.
  Memtable table;
  table.Delete("ghost");
  std::string value;
  EXPECT_EQ(table.Get("ghost", &value), LookupResult::kDeleted);
}

TEST(MemtableTest, PutAfterDeleteResurrectsKey) {
  Memtable table;
  table.Delete("apple");
  table.Put("apple", "back");
  std::string value;
  ASSERT_EQ(table.Get("apple", &value), LookupResult::kFound);
  EXPECT_EQ(value, "back");
}

TEST(MemtableTest, SortedEntriesAreInKeyOrderRegardlessOfInsertOrder) {
  Memtable table;
  table.Put("cherry", "3");
  table.Put("apple", "1");
  table.Delete("banana");

  std::vector<Entry> entries = table.SortedEntries();
  ASSERT_EQ(entries.size(), 3u);
  EXPECT_EQ(entries[0].key, "apple");
  EXPECT_EQ(entries[1].key, "banana");
  EXPECT_TRUE(entries[1].is_tombstone);
  EXPECT_EQ(entries[2].key, "cherry");
}

TEST(MemtableTest, MemoryUsageGrowsWithData) {
  Memtable table;
  std::size_t before = table.ApproximateMemoryUsage();
  table.Put("key", std::string(1000, 'x'));
  EXPECT_GE(table.ApproximateMemoryUsage(), before + 1000);
}

TEST(MemtableTest, ManyKeysInRandomOrder) {
  Memtable table;
  const int n = 5000;
  for (int i = 0; i < n; ++i) {
    int shuffled = (i * 7919) % n;  // 7919 is prime, so this visits every key once
    table.Put(Key(shuffled), "v" + std::to_string(shuffled));
  }
  EXPECT_EQ(table.Count(), static_cast<std::size_t>(n));

  std::string value;
  for (int i = 0; i < n; ++i) {
    ASSERT_EQ(table.Get(Key(i), &value), LookupResult::kFound) << Key(i);
    EXPECT_EQ(value, "v" + std::to_string(i));
  }

  std::vector<Entry> entries = table.SortedEntries();
  ASSERT_EQ(entries.size(), static_cast<std::size_t>(n));
  for (int i = 0; i < n; ++i) EXPECT_EQ(entries[i].key, Key(i));
}
