module;

#include <memory>

export module repro.service;

import repro.reader;

export namespace repro {

class Storage final {
public:
  Storage();
  ~Storage();

private:
  std::unique_ptr<Reader> reader_;
};

} // namespace repro

namespace repro {

Storage::Storage() : reader_(std::make_unique<Reader>()) {}
Storage::~Storage() = default;

} // namespace repro
