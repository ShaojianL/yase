// sstable.cc -- sorted string table implementation. See include/yase/sstable.h.

#include "yase/sstable.h"

#include <algorithm>
#include <filesystem>

#include "coding.h"

namespace yase {

namespace {

constexpr std::size_t kEntriesPerBlock = 16;
constexpr std::size_t kFooterSize = 8 + 8;
constexpr std::uint64_t kMagic = 0x5941534553535431ull;  // marks "this is one of our files"

}  // namespace

Status WriteSSTable(const std::string& path, const std::vector<Entry>& sorted_entries) {
  for (std::size_t i = 1; i < sorted_entries.size(); ++i) {
    if (!(sorted_entries[i - 1].key < sorted_entries[i].key)) {
      return Status::InvalidArgument("keys must be strictly ascending, violated at '" +
                                     sorted_entries[i].key + "'");
    }
  }

  // Build the whole file in memory first: data section, then index, then footer.
  std::string data;
  std::string index;
  for (std::size_t i = 0; i < sorted_entries.size(); ++i) {
    if (i % kEntriesPerBlock == 0) {
      PutU32(&index, static_cast<std::uint32_t>(sorted_entries[i].key.size()));
      index.append(sorted_entries[i].key);
      PutU64(&index, data.size());
    }
    EncodeEntry(&data, sorted_entries[i]);
  }

  std::string file_bytes = data;
  file_bytes.append(index);
  PutU64(&file_bytes, data.size());  // footer: where the index starts
  PutU64(&file_bytes, kMagic);

  // Write to a temporary name and rename, so a crash never leaves a half-written .sst behind.
  const std::string temp_path = path + ".tmp";
  {
    std::ofstream file(temp_path, std::ios::binary | std::ios::trunc);
    file.write(file_bytes.data(), static_cast<std::streamsize>(file_bytes.size()));
    file.flush();
    if (!file) return Status::IOError("cannot write " + temp_path);
  }
  std::error_code error;
  std::filesystem::rename(temp_path, path, error);
  if (error) return Status::IOError("cannot rename " + temp_path + ": " + error.message());
  return Status::Ok();
}

Status SSTableReader::ReadRange(std::uint64_t offset, std::uint64_t size, std::string* bytes) const {
  bytes->resize(size);
  file_.clear();  // forget any earlier end-of-file state
  file_.seekg(static_cast<std::streamoff>(offset));
  file_.read(bytes->data(), static_cast<std::streamsize>(size));
  if (!file_) return Status::IOError("cannot read " + path_);
  return Status::Ok();
}

Status SSTableReader::Open(const std::string& path, std::unique_ptr<SSTableReader>* out) {
  std::unique_ptr<SSTableReader> reader(new SSTableReader(path));
  reader->file_.open(path, std::ios::binary | std::ios::ate);  // ate: start at the end to learn the size
  if (!reader->file_) return Status::IOError("cannot open " + path);

  std::uint64_t file_size = static_cast<std::uint64_t>(reader->file_.tellg());
  if (file_size < kFooterSize) return Status::Corruption(path + " is too small");

  std::string footer;
  Status status = reader->ReadRange(file_size - kFooterSize, kFooterSize, &footer);
  if (!status.ok()) return status;
  std::uint64_t index_offset = GetU64(footer.data());
  if (GetU64(footer.data() + 8) != kMagic) return Status::Corruption(path + " has a bad magic number");
  if (index_offset > file_size - kFooterSize) return Status::Corruption(path + " has a bad index offset");
  reader->data_end_ = index_offset;

  std::string index_bytes;
  status = reader->ReadRange(index_offset, file_size - kFooterSize - index_offset, &index_bytes);
  if (!status.ok()) return status;

  std::size_t pos = 0;
  while (pos < index_bytes.size()) {
    if (index_bytes.size() - pos < 4) return Status::Corruption(path + " has a damaged index");
    std::uint32_t key_len = GetU32(index_bytes.data() + pos);
    pos += 4;
    if (index_bytes.size() - pos < static_cast<std::uint64_t>(key_len) + 8) {
      return Status::Corruption(path + " has a damaged index");
    }
    std::string key = index_bytes.substr(pos, key_len);
    pos += key_len;
    reader->index_.push_back({std::move(key), GetU64(index_bytes.data() + pos)});
    pos += 8;
  }

  *out = std::move(reader);
  return Status::Ok();
}

Status SSTableReader::Get(const std::string& key, std::string* value, LookupResult* result) const {
  *result = LookupResult::kNotFound;

  // Find the last block whose first key is <= the key we want.
  auto after_block = std::upper_bound(index_.begin(), index_.end(), key,
                                      [](const std::string& k, const IndexEntry& e) { return k < e.key; });
  if (after_block == index_.begin()) return Status::Ok();  // key is smaller than everything here
  std::size_t block = static_cast<std::size_t>(after_block - index_.begin()) - 1;

  std::uint64_t block_start = index_[block].offset;
  std::uint64_t block_end = (block + 1 < index_.size()) ? index_[block + 1].offset : data_end_;

  std::string bytes;
  Status status = ReadRange(block_start, block_end - block_start, &bytes);
  if (!status.ok()) return status;

  std::size_t pos = 0;
  Entry entry;
  while (DecodeEntry(bytes, &pos, &entry)) {
    if (entry.key == key) {
      if (entry.is_tombstone) {
        *result = LookupResult::kDeleted;
      } else {
        *value = std::move(entry.value);
        *result = LookupResult::kFound;
      }
      return Status::Ok();
    }
    if (entry.key > key) break;  // entries are sorted, so we have gone past it
  }
  return Status::Ok();
}

Status SSTableReader::ReadAll(std::vector<Entry>* out) const {
  out->clear();
  std::string bytes;
  Status status = ReadRange(0, data_end_, &bytes);
  if (!status.ok()) return status;

  std::size_t pos = 0;
  Entry entry;
  while (DecodeEntry(bytes, &pos, &entry)) out->push_back(entry);
  if (pos != bytes.size()) return Status::Corruption(path_ + " has a damaged data section");
  return Status::Ok();
}

}  // namespace yase
