module;

#include <memory>

export module repro.local;

import repro.service;

export namespace repro {

class Local final {
public:
  Local();
  ~Local();

private:
  std::unique_ptr<Storage> storage_;
};

} // namespace repro

namespace repro {

Local::Local() : storage_(std::make_unique<Storage>()) {}
Local::~Local() = default;

} // namespace repro
