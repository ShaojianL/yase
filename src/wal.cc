// wal.cc -- Assignment 2. See include/yase/wal.h and docs/assignments/2-wal.md.

#include "yase/wal.h"

namespace yase {

Status WriteAheadLog::Open(const std::string& path, std::unique_ptr<WriteAheadLog>* out) {
  // TODO(student)
  (void)path;
  (void)out;
  return Status::NotImplemented("WriteAheadLog::Open");
}

Status WriteAheadLog::ReadAll(const std::string& path, std::vector<Entry>* out) {
  // TODO(student)
  (void)path;
  (void)out;
  return Status::NotImplemented("WriteAheadLog::ReadAll");
}

Status WriteAheadLog::Append(const Entry& entry) {
  // TODO(student)
  (void)entry;
  return Status::NotImplemented("WriteAheadLog::Append");
}

Status WriteAheadLog::Reset() {
  // TODO(student)
  return Status::NotImplemented("WriteAheadLog::Reset");
}

}  // namespace yase
