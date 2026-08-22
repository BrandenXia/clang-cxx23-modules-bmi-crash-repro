module;

#include <expected>
#include <string>

export module repro.result;

export namespace repro {

struct Error {
  std::string message;
};

template <typename T> using Result = std::expected<T, Error>;

} // namespace repro
