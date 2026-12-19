// sstable.h -- Assignment 3: Sorted String Tables (immutable files on disk).
//
// When the memtable fills up, its sorted contents are written to a new file
// that is never modified again. To find a key later we search the file.
//
// Suggested layout (you may improve on it):
//
//   [data section : entries in key order]
//   [index        : every Nth key -> offset in the data section]
//   [footer       : where the index starts, entry count]
//
// Reading: Open() loads the (small) index into memory; Get() binary-searches
// the index, then scans only a small slice of the data section.
// Starting simple is fine: first make Get() scan the whole file, get the tests
// green, THEN add the index and measure the speed-up with the benchmark.

#pragma once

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
  Status Get(const std::string& key, std::string* value, LookupResult* result) const;

  // Every entry in key order (used by tests and, later, by compaction).
  Status ReadAll(std::vector<Entry>* out) const;

 private:
  explicit SSTableReader(std::string path) : path_(std::move(path)) {}

  std::string path_;
  // TODO(student): add the in-memory index here.
};

}  // namespace yase
