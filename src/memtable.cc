// memtable.cc -- skip list implementation. See include/yase/memtable.h.

#include "yase/memtable.h"

namespace yase {

struct Memtable::Node {
  Node(Entry e, int height) : entry(std::move(e)), next(height, nullptr) {}

  Entry entry;
  std::vector<Node*> next;  // next[level] = following node on that level
};

Memtable::Memtable() : head_(new Node(Entry{}, kMaxHeight)) {}

Memtable::~Memtable() {
  // Every node is reachable on level 0, so walk it and delete as we go.
  Node* node = head_;
  while (node != nullptr) {
    Node* following = node->next[0];
    delete node;
    node = following;
  }
}

int Memtable::RandomHeight() {
  int height = 1;
  while (height < kMaxHeight && (random_() & 1) == 0) ++height;
  return height;
}

Memtable::Node* Memtable::FindFirstAtOrAfter(const std::string& key, Node** previous) const {
  Node* current = head_;
  for (int level = height_ - 1; level >= 0; --level) {
    // Move right while the next key is still smaller than ours...
    while (current->next[level] != nullptr && current->next[level]->entry.key < key) {
      current = current->next[level];
    }
    // ...then remember where we stopped and drop down a level.
    if (previous != nullptr) previous[level] = current;
  }
  return current->next[0];
}

void Memtable::Upsert(const std::string& key, const std::string& value, bool is_tombstone) {
  Node* previous[kMaxHeight];
  // Levels above height_ are not searched, so they start at the head.
  for (int level = 0; level < kMaxHeight; ++level) previous[level] = head_;

  Node* node = FindFirstAtOrAfter(key, previous);

  if (node != nullptr && node->entry.key == key) {
    memory_usage_ = memory_usage_ - node->entry.value.size() + value.size();
    node->entry.value = value;
    node->entry.is_tombstone = is_tombstone;
    return;
  }

  int new_height = RandomHeight();
  if (new_height > height_) height_ = new_height;

  Node* fresh = new Node(Entry{key, value, is_tombstone}, new_height);
  for (int level = 0; level < new_height; ++level) {
    fresh->next[level] = previous[level]->next[level];
    previous[level]->next[level] = fresh;
  }
  memory_usage_ += key.size() + value.size();
  ++count_;
}

void Memtable::Put(const std::string& key, const std::string& value) {
  Upsert(key, value, /*is_tombstone=*/false);
}

void Memtable::Delete(const std::string& key) {
  Upsert(key, "", /*is_tombstone=*/true);
}

LookupResult Memtable::Get(const std::string& key, std::string* value) const {
  Node* node = FindFirstAtOrAfter(key, nullptr);
  if (node == nullptr || node->entry.key != key) return LookupResult::kNotFound;
  if (node->entry.is_tombstone) return LookupResult::kDeleted;
  *value = node->entry.value;
  return LookupResult::kFound;
}

std::vector<Entry> Memtable::SortedEntries() const {
  std::vector<Entry> entries;
  entries.reserve(count_);
  for (Node* node = head_->next[0]; node != nullptr; node = node->next[0]) {
    entries.push_back(node->entry);
  }
  return entries;
}

std::size_t Memtable::ApproximateMemoryUsage() const { return memory_usage_; }

std::size_t Memtable::Count() const { return count_; }

}  // namespace yase
