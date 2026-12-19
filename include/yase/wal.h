// wal.h -- Assignment 2: the write-ahead log.
//
// Problem: the memtable lives in RAM. If the process crashes, it is gone.
// Fix: before touching the memtable, append the write to a file. On restart,
// read the file and rebuild the memtable.
//
// File format (you may choose your own, but must be able to detect a torn
// write at the end of the file -- a crash can happen mid-append):
//
//   [checksum u32][key_len u32][value_len u32][type u8][key bytes][value bytes]
//
// Rules:
//  * Append must hand the record to the OS (a write() call) before returning.
//    We deliberately skip fsync: it makes every write ~1000x slower, and this
//    project is about storage-engine ideas. The log survives a process crash
//    but not a power cut.
//  * ReadAll must stop cleanly at an incomplete/corrupt LAST record and return
//    every record before it. Corruption in the middle is an error.

#pragma once

#include <memory>
#include <string>
#include <vector>

#include "yase/entry.h"
#include "yase/status.h"

namespace yase {

class WriteAheadLog {
 public:
  ~WriteAheadLog();
  WriteAheadLog(const WriteAheadLog&) = delete;
  WriteAheadLog& operator=(const WriteAheadLog&) = delete;

  // Opens `path` for appending, creating it if missing.
  static Status Open(const std::string& path, std::unique_ptr<WriteAheadLog>* out);

  // Reads every valid record from `path`. A missing file yields an empty list.
  static Status ReadAll(const std::string& path, std::vector<Entry>* out);

  // Writes the record straight to the OS (no user-space buffering).
  Status Append(const Entry& entry);

  // Empties the log (used after the memtable has been safely flushed to an SSTable).
  Status Reset();

 private:
  explicit WriteAheadLog(std::string path) : path_(std::move(path)) {}

  std::string path_;
  int fd_ = -1;  // POSIX file descriptor
};

}  // namespace yase
