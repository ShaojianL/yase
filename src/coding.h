// coding.h -- tiny helpers to turn integers into bytes and back, plus a checksum.
//
// Internal to src/ (not part of the public API). Integers are stored in
// little-endian order so files are identical on every machine.

#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

#include "yase/entry.h"

namespace yase {

inline void PutU32(std::string* out, std::uint32_t value) {
  for (int shift = 0; shift < 32; shift += 8) out->push_back(static_cast<char>((value >> shift) & 0xFF));
}

inline void PutU64(std::string* out, std::uint64_t value) {
  for (int shift = 0; shift < 64; shift += 8) out->push_back(static_cast<char>((value >> shift) & 0xFF));
}

// The caller must make sure 4 (or 8) bytes are available at `data`.
inline std::uint32_t GetU32(const char* data) {
  std::uint32_t value = 0;
  for (int i = 3; i >= 0; --i) value = (value << 8) | static_cast<unsigned char>(data[i]);
  return value;
}

inline std::uint64_t GetU64(const char* data) {
  std::uint64_t value = 0;
  for (int i = 7; i >= 0; --i) value = (value << 8) | static_cast<unsigned char>(data[i]);
  return value;
}

// CRC-32 (the same polynomial as zip/gzip). Bit-by-bit: slow but short and clear.
inline std::uint32_t Crc32(const char* data, std::size_t size) {
  std::uint32_t crc = 0xFFFFFFFFu;
  for (std::size_t i = 0; i < size; ++i) {
    crc ^= static_cast<unsigned char>(data[i]);
    for (int bit = 0; bit < 8; ++bit) crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
  }
  return ~crc;
}

// One entry serialized as: [key_len u32][value_len u32][type u8][key][value]
// Shared by the WAL (wrapped in a checksum) and the SSTable data section.
inline void EncodeEntry(std::string* out, const Entry& entry) {
  PutU32(out, static_cast<std::uint32_t>(entry.key.size()));
  PutU32(out, static_cast<std::uint32_t>(entry.value.size()));
  out->push_back(entry.is_tombstone ? 1 : 0);
  out->append(entry.key);
  out->append(entry.value);
}

constexpr std::size_t kEntryHeaderSize = 4 + 4 + 1;

// Parses one entry starting at buffer[*pos]. Returns false if the bytes run
// out before the entry is complete; *pos is only advanced on success.
inline bool DecodeEntry(const std::string& buffer, std::size_t* pos, Entry* entry) {
  if (buffer.size() - *pos < kEntryHeaderSize) return false;
  const char* header = buffer.data() + *pos;
  std::uint64_t key_len = GetU32(header);
  std::uint64_t value_len = GetU32(header + 4);
  bool is_tombstone = header[8] != 0;
  if (buffer.size() - *pos - kEntryHeaderSize < key_len + value_len) return false;

  const char* body = header + kEntryHeaderSize;
  entry->key.assign(body, key_len);
  entry->value.assign(body + key_len, value_len);
  entry->is_tombstone = is_tombstone;
  *pos += kEntryHeaderSize + key_len + value_len;
  return true;
}

}  // namespace yase
