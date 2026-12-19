// sstable.cc -- Assignment 3. See include/yase/sstable.h and
// docs/assignments/3-sstable.md.

#include "yase/sstable.h"

namespace yase {

Status WriteSSTable(const std::string& path, const std::vector<Entry>& sorted_entries) {
  // TODO(student)
  (void)path;
  (void)sorted_entries;
  return Status::NotImplemented("WriteSSTable");
}

Status SSTableReader::Open(const std::string& path, std::unique_ptr<SSTableReader>* out) {
  // TODO(student)
  (void)path;
  (void)out;
  return Status::NotImplemented("SSTableReader::Open");
}

Status SSTableReader::Get(const std::string& key, std::string* value, LookupResult* result) const {
  // TODO(student)
  (void)key;
  (void)value;
  (void)result;
  return Status::NotImplemented("SSTableReader::Get");
}

Status SSTableReader::ReadAll(std::vector<Entry>* out) const {
  // TODO(student)
  (void)out;
  return Status::NotImplemented("SSTableReader::ReadAll");
}

}  // namespace yase
