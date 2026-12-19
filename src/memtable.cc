// memtable.cc -- Assignment 1. See include/yase/memtable.h and
// docs/assignments/1-memtable.md.

#include "yase/memtable.h"

namespace yase {

Memtable::Memtable() {
  // TODO(student): create the skip list's head node.
}

Memtable::~Memtable() {
  // TODO(student): free every node.
}

void Memtable::Put(const std::string& key, const std::string& value) {
  // TODO(student)
  (void)key;
  (void)value;
}

void Memtable::Delete(const std::string& key) {
  // TODO(student)
  (void)key;
}

LookupResult Memtable::Get(const std::string& key, std::string* value) const {
  // TODO(student)
  (void)key;
  (void)value;
  return LookupResult::kNotFound;
}

std::vector<Entry> Memtable::SortedEntries() const {
  // TODO(student): walk the bottom level of the skip list.
  return {};
}

std::size_t Memtable::ApproximateMemoryUsage() const {
  // TODO(student)
  return 0;
}

std::size_t Memtable::Count() const {
  // TODO(student)
  return 0;
}

}  // namespace yase
