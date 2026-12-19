// status.h -- how every YASE function reports success or failure.
//
// (Provided for you. Nothing to implement here.)
//
// We do not use exceptions. A function that can fail returns a Status:
//
//     Status s = engine->Put("key", "value");
//     if (!s.ok()) { std::cerr << s.ToString(); }

#pragma once

#include <string>
#include <utility>

namespace yase {

class Status {
 public:
  static Status Ok() { return Status(Code::kOk, ""); }
  static Status NotFound(std::string msg = "") { return Status(Code::kNotFound, std::move(msg)); }
  static Status IOError(std::string msg) { return Status(Code::kIOError, std::move(msg)); }
  static Status Corruption(std::string msg) { return Status(Code::kCorruption, std::move(msg)); }
  static Status InvalidArgument(std::string msg) { return Status(Code::kInvalidArgument, std::move(msg)); }
  // Returned by the starter code. Replace it once you implement the function.
  static Status NotImplemented(std::string msg = "") { return Status(Code::kNotImplemented, std::move(msg)); }

  bool ok() const { return code_ == Code::kOk; }
  bool IsNotFound() const { return code_ == Code::kNotFound; }
  bool IsNotImplemented() const { return code_ == Code::kNotImplemented; }

  std::string ToString() const {
    static const char* const kNames[] = {"OK", "NotFound", "IOError", "Corruption",
                                         "InvalidArgument", "NotImplemented"};
    std::string text = kNames[static_cast<int>(code_)];
    if (!message_.empty()) text += ": " + message_;
    return text;
  }

 private:
  enum class Code { kOk, kNotFound, kIOError, kCorruption, kInvalidArgument, kNotImplemented };

  Status(Code code, std::string message) : code_(code), message_(std::move(message)) {}

  Code code_;
  std::string message_;
};

}  // namespace yase
