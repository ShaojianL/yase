// engine.cc -- ties the memtable, WAL and SSTables together. See include/yase/engine.h.

#include "yase/engine.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>

namespace yase {

namespace fs = std::filesystem;

namespace {

const char* const kWalFileName = "wal.log";
const char* const kSSTableExtension = ".sst";

// "000042.sst" -> 42. Returns -1 for files that are not SSTables.
int ParseSSTableNumber(const fs::path& path) {
  if (path.extension() != kSSTableExtension) return -1;
  try {
    return std::stoi(path.stem().string());
  } catch (const std::exception&) {
    return -1;
  }
}

}  // namespace

std::string Engine::SSTablePath(int file_number) const {
  char name[32];
  std::snprintf(name, sizeof(name), "%06d%s", file_number, kSSTableExtension);
  return (fs::path(dir_) / name).string();
}

Status Engine::Open(const std::string& dir, const Options& options, std::unique_ptr<Engine>* out) {
  std::error_code error;
  fs::create_directories(dir, error);
  if (error) return Status::IOError("cannot create " + dir + ": " + error.message());

  std::unique_ptr<Engine> engine(new Engine(dir, options));

  // 1. Open every existing SSTable, oldest (lowest number) first.
  std::vector<int> file_numbers;
  for (const auto& item : fs::directory_iterator(dir)) {
    int number = ParseSSTableNumber(item.path());
    if (number >= 0) file_numbers.push_back(number);
  }
  std::sort(file_numbers.begin(), file_numbers.end());
  for (int number : file_numbers) {
    std::unique_ptr<SSTableReader> reader;
    Status status = SSTableReader::Open(engine->SSTablePath(number), &reader);
    if (!status.ok()) return status;
    engine->sstables_.push_back(std::move(reader));
    engine->next_file_number_ = number + 1;
  }

  // 2. Rebuild the memtable from the log: these writes never reached an SSTable.
  const std::string wal_path = (fs::path(dir) / kWalFileName).string();
  std::vector<Entry> recovered;
  Status status = WriteAheadLog::ReadAll(wal_path, &recovered);
  if (!status.ok()) return status;
  for (const Entry& entry : recovered) {
    if (entry.is_tombstone) {
      engine->memtable_->Delete(entry.key);
    } else {
      engine->memtable_->Put(entry.key, entry.value);
    }
  }

  // 3. Keep appending to the same log.
  status = WriteAheadLog::Open(wal_path, &engine->wal_);
  if (!status.ok()) return status;

  *out = std::move(engine);
  return Status::Ok();
}

Status Engine::Put(const std::string& key, const std::string& value) {
  // Log first: if we crash after this line, recovery will replay the write.
  Status status = wal_->Append(Entry{key, value, /*is_tombstone=*/false});
  if (!status.ok()) return status;
  memtable_->Put(key, value);
  return FlushIfFull();
}

Status Engine::Delete(const std::string& key) {
  Status status = wal_->Append(Entry{key, "", /*is_tombstone=*/true});
  if (!status.ok()) return status;
  memtable_->Delete(key);
  return FlushIfFull();
}

Status Engine::Get(const std::string& key, std::string* value) const {
  LookupResult result = memtable_->Get(key, value);
  if (result == LookupResult::kFound) return Status::Ok();
  if (result == LookupResult::kDeleted) return Status::NotFound();

  // Newest SSTable first, so newer values and tombstones win.
  for (auto table = sstables_.rbegin(); table != sstables_.rend(); ++table) {
    Status status = (*table)->Get(key, value, &result);
    if (!status.ok()) return status;
    if (result == LookupResult::kFound) return Status::Ok();
    if (result == LookupResult::kDeleted) return Status::NotFound();
  }
  return Status::NotFound();
}

Status Engine::FlushIfFull() {
  if (memtable_->ApproximateMemoryUsage() < options_.memtable_flush_bytes) return Status::Ok();
  return Flush();
}

Status Engine::Flush() {
  if (memtable_->Count() == 0) return Status::Ok();

  // Order matters: the SSTable must be complete on disk BEFORE we empty the log.
  const std::string path = SSTablePath(next_file_number_);
  Status status = WriteSSTable(path, memtable_->SortedEntries());
  if (!status.ok()) return status;

  std::unique_ptr<SSTableReader> reader;
  status = SSTableReader::Open(path, &reader);
  if (!status.ok()) return status;
  sstables_.push_back(std::move(reader));
  ++next_file_number_;

  memtable_ = std::make_unique<Memtable>();
  return wal_->Reset();
}

}  // namespace yase
