// entry.h -- the basic unit of data that flows between all modules.
//
// (Provided for you. Nothing to implement here.)

#pragma once

#include <string>

namespace yase {

// One key/value record. A delete is recorded as a "tombstone": an entry whose
// is_tombstone flag is true (its value is ignored). We cannot simply erase a
// key, because older files on disk may still contain it. The tombstone hides it.
struct Entry {
  std::string key;
  std::string value;
  bool is_tombstone = false;
};

// What a single-layer lookup (memtable or one SSTable) can answer.
enum class LookupResult {
  kFound,     // key exists here; *value was filled in
  kDeleted,   // key has a tombstone here; STOP searching older layers
  kNotFound,  // this layer knows nothing about the key; keep searching
};

}  // namespace yase
