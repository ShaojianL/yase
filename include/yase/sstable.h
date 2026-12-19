// sstable.h -- Assignment 3: Sorted String Tables (immutable files on disk).
//
// When the memtable fills up, its sorted contents are written to a new file
// that is never modified again. To find a key later we search the file.
//
// File layout (this implementation):
//
//   [data section : entries in key order]
//   [index        : one line per block of 16 entries: key + offset of the block]
//   [footer       : index offset u64, magic number u64]
//
// Reading: Open() loads the (small) index into memory; Get() binary-searches
// the index, then scans only one block of the data section.

#pragma once

#include <cstdint>
#include <fstream>
#include <memory>
#include <string>
#include <vector>

#include "yase/entry.h"
#include "yase/status.h"

namespace yase {

// Writes `sorted_entries` (ascending, unique keys) to a new file at `path`.
// Returns InvalidArgument if the keys are not strictly ascending.
Status WriteSSTable(const std::string& path, const std::vector<Entry>& sorted_entries);

class SSTableReader {
 public:
  static Status Open(const std::string& path, std::unique_ptr<SSTableReader>* out);

  // Sets *result to kFound / kDeleted / kNotFound. Status reports I/O problems only.
  // Not thread-safe: all reads share one file handle.
  Status Get(const std::string& key, std::string* value, LookupResult* result) const;

  // Every entry in key order (used by tests).
  Status ReadAll(std::vector<Entry>* out) const;

 private:
  // One index line: the first key of a block of entries and where that block starts.
  struct IndexEntry {
    std::string key;
    std::uint64_t offset;
  };

  explicit SSTableReader(std::string path) : path_(std::move(path)) {}

  Status ReadRange(std::uint64_t offset, std::uint64_t size, std::string* bytes) const;

  std::string path_;
  mutable std::ifstream file_;       // kept open so Get() doesn't reopen the file every time
  std::vector<IndexEntry> index_;    // sparse: one line per block of entries
  std::uint64_t data_end_ = 0;       // where the data section stops (= where the index starts)
};

}  // namespace yase
