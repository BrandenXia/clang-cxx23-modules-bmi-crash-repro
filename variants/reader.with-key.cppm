module;

#include <cstdint>
#include <memory>

export module repro.reader;

import repro.bytes;
import repro.result;

export namespace repro {

class Reader final {
public:
  Reader();
  ~Reader();

  Result<ByteBuffer> key(std::uint64_t ordinal) const;

private:
  struct Impl;
  std::unique_ptr<Impl> impl_;
};

} // namespace repro

namespace repro {

struct Reader::Impl {};

Reader::Reader() : impl_(std::make_unique<Impl>()) {}
Reader::~Reader() = default;

Result<ByteBuffer> Reader::key(std::uint64_t ordinal) const {
  return ByteBuffer(static_cast<std::size_t>(ordinal));
}

} // namespace repro
