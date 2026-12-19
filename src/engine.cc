// engine.cc -- Assignment 4. See include/yase/engine.h and
// docs/assignments/4-engine.md.

#include "yase/engine.h"

namespace yase {

Status Engine::Open(const std::string& dir, const Options& options, std::unique_ptr<Engine>* out) {
  // TODO(student): 1. create `dir` if needed (std::filesystem)
  //                2. open every *.sst file, in number order
  //                3. replay wal.log into the memtable, then open the WAL for appending
  (void)dir;
  (void)options;
  (void)out;
  return Status::NotImplemented("Engine::Open");
}

Status Engine::Put(const std::string& key, const std::string& value) {
  // TODO(student)
  (void)key;
  (void)value;
  return Status::NotImplemented("Engine::Put");
}

Status Engine::Delete(const std::string& key) {
  // TODO(student)
  (void)key;
  return Status::NotImplemented("Engine::Delete");
}

Status Engine::Get(const std::string& key, std::string* value) const {
  // TODO(student)
  (void)key;
  (void)value;
  return Status::NotImplemented("Engine::Get");
}

Status Engine::Flush() {
  // TODO(student)
  return Status::NotImplemented("Engine::Flush");
}

}  // namespace yase
