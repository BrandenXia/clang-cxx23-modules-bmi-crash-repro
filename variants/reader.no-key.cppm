module;

#include <memory>

export module repro.reader;

export namespace repro {

class Reader final {
public:
  Reader();
  ~Reader();

private:
  struct Impl;
  std::unique_ptr<Impl> impl_;
};

} // namespace repro

namespace repro {

struct Reader::Impl {};

Reader::Reader() : impl_(std::make_unique<Impl>()) {}
Reader::~Reader() = default;

} // namespace repro
