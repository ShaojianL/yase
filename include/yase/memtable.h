// memtable.h -- Assignment 1: the in-memory write buffer.
//
// Every write lands here first. It keeps entries sorted by key so that, when
// it gets full, it can be dumped to disk as a sorted file (see sstable.h).
//
// Data structure: a SKIP LIST (see docs/assignments/1-memtable.md).
// A skip list is a sorted linked list with extra "express lane" pointers
// that make search O(log n) on average.
//
// Rules:
//  * Put on an existing key overwrites it.
//  * Delete stores a tombstone (it does NOT remove the node).
//  * SortedEntries() returns everything in ascending key order, tombstones too.

#pragma once

#include <cstddef>
#include <random>
#include <string>
#include <vector>

#include "yase/entry.h"

namespace yase {

class Memtable {
 public:
  Memtable();
  ~Memtable();

  // Not copyable: a skip list owns raw nodes. (Keep these two lines.)
  Memtable(const Memtable&) = delete;
  Memtable& operator=(const Memtable&) = delete;

  void Put(const std::string& key, const std::string& value);
  void Delete(const std::string& key);

  // kFound   -> *value is set.
  // kDeleted -> a tombstone exists for this key.
  // kNotFound-> the key was never written to this memtable.
  LookupResult Get(const std::string& key, std::string* value) const;

  // All entries, ascending by key, one entry per key.
  std::vector<Entry> SortedEntries() const;

  // Rough number of bytes held. The engine uses this to decide when to flush.
  // (Sum of key + value sizes is good enough.)
  std::size_t ApproximateMemoryUsage() const;

  // Number of distinct keys (tombstones count).
  std::size_t Count() const;

 private:
  struct Node;  // defined in memtable.cc

  static constexpr int kMaxHeight = 16;

  // Inserts a new entry or overwrites the existing one (used by Put and Delete).
  void Upsert(const std::string& key, const std::string& value, bool is_tombstone);

  // Returns the first node whose key is >= `key` (or nullptr). If `previous` is
  // given, fills previous[level] with the last node before that spot on every level.
  Node* FindFirstAtOrAfter(const std::string& key, Node** previous) const;

  // Coin flips: height 1 with p=1/2, 2 with p=1/4, ... capped at kMaxHeight.
  int RandomHeight();

  Node* head_;  // sentinel with kMaxHeight levels; holds no data
  int height_ = 1;  // highest level currently in use
  std::size_t memory_usage_ = 0;
  std::size_t count_ = 0;
  std::mt19937 random_{42};  // fixed seed: reproducible tests and benchmarks
};

}  // namespace yase
