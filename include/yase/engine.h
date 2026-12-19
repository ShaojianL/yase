// engine.h -- Assignment 4: put it all together.
//
//   Put/Delete: append to WAL -> apply to memtable -> if memtable is big, flush.
//   Get:        memtable -> newest SSTable -> ... -> oldest SSTable.
//   Open:       load existing SSTables, replay the WAL into a fresh memtable.
//
// Directory layout (suggested):
//   <dir>/wal.log
//   <dir>/000001.sst, 000002.sst, ...   (higher number = newer)
//
// Flush order matters for crash safety:
//   1. write the new SSTable completely
//   2. only then Reset() the WAL
// If we crash between 1 and 2, replaying the WAL just re-creates data that is
// already on disk, which is harmless. The reverse order could lose data.

#pragma once

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

#include "yase/memtable.h"
#include "yase/sstable.h"
#include "yase/status.h"
#include "yase/wal.h"

namespace yase {

struct Options {
  // Flush the memtable to an SSTable once it holds this many bytes.
  std::size_t memtable_flush_bytes = 4 * 1024 * 1024;
};

class Engine {
 public:
  static Status Open(const std::string& dir, const Options& options, std::unique_ptr<Engine>* out);

  Status Put(const std::string& key, const std::string& value);
  Status Delete(const std::string& key);

  // Returns Status::NotFound() if the key is absent or deleted.
  Status Get(const std::string& key, std::string* value) const;

  // Forces the memtable to disk now (the benchmark and tests use this).
  Status Flush();

 private:
  Engine(std::string dir, Options options)
      : dir_(std::move(dir)), options_(options), memtable_(new Memtable()) {}

  Status FlushIfFull();
  std::string SSTablePath(int file_number) const;

  std::string dir_;
  Options options_;
  std::unique_ptr<Memtable> memtable_;  // a pointer so Flush() can swap in a fresh, empty one
  std::unique_ptr<WriteAheadLog> wal_;
  std::vector<std::unique_ptr<SSTableReader>> sstables_;  // oldest first; search from the back
  int next_file_number_ = 1;
};

}  // namespace yase
