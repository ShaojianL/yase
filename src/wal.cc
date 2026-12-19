// wal.cc -- write-ahead log implementation. See include/yase/wal.h.
//
// On-disk record:  [crc u32][key_len u32][value_len u32][type u8][key][value]
// The crc covers everything after the crc field itself.

#include "yase/wal.h"

#include <fcntl.h>
#include <unistd.h>

#include <cerrno>
#include <cstring>
#include <fstream>
#include <iterator>

#include "coding.h"

namespace yase {

namespace {

constexpr std::size_t kCrcSize = 4;

Status ErrnoError(const std::string& what, const std::string& path) {
  return Status::IOError(what + " " + path + ": " + std::strerror(errno));
}

// write() may accept fewer bytes than asked; keep going until all are written.
bool WriteFully(int fd, const char* data, std::size_t size) {
  while (size > 0) {
    ssize_t written = ::write(fd, data, size);
    if (written < 0) {
      if (errno == EINTR) continue;
      return false;
    }
    data += written;
    size -= static_cast<std::size_t>(written);
  }
  return true;
}

}  // namespace

WriteAheadLog::~WriteAheadLog() {
  if (fd_ >= 0) ::close(fd_);
}

Status WriteAheadLog::Open(const std::string& path, std::unique_ptr<WriteAheadLog>* out) {
  int fd = ::open(path.c_str(), O_WRONLY | O_CREAT | O_APPEND, 0644);
  if (fd < 0) return ErrnoError("cannot open", path);

  out->reset(new WriteAheadLog(path));
  (*out)->fd_ = fd;
  return Status::Ok();
}

Status WriteAheadLog::Append(const Entry& entry) {
  std::string body;
  EncodeEntry(&body, entry);

  std::string record;
  PutU32(&record, Crc32(body.data(), body.size()));
  record.append(body);

  if (!WriteFully(fd_, record.data(), record.size())) return ErrnoError("write failed", path_);
  return Status::Ok();
}

Status WriteAheadLog::Reset() {
  if (::ftruncate(fd_, 0) != 0) return ErrnoError("truncate failed", path_);
  return Status::Ok();
}

Status WriteAheadLog::ReadAll(const std::string& path, std::vector<Entry>* out) {
  out->clear();

  std::ifstream file(path, std::ios::binary);
  if (!file) return Status::Ok();  // no log yet: nothing to replay
  std::string bytes((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());

  std::size_t pos = 0;
  while (pos < bytes.size()) {
    if (bytes.size() - pos < kCrcSize) break;  // torn tail: not even a full checksum
    std::uint32_t stored_crc = GetU32(bytes.data() + pos);

    std::size_t body_start = pos + kCrcSize;
    std::size_t next = body_start;
    Entry entry;
    if (!DecodeEntry(bytes, &next, &entry)) break;  // torn tail: record cut short

    if (Crc32(bytes.data() + body_start, next - body_start) != stored_crc) {
      // A bad checksum on the very last record is a half-finished write; anywhere else it is real damage.
      if (next == bytes.size()) break;
      return Status::Corruption("bad checksum at byte " + std::to_string(pos) + " of " + path);
    }

    out->push_back(std::move(entry));
    pos = next;
  }
  return Status::Ok();
}

}  // namespace yase
