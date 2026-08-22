module;

#include <cstddef>
#include <vector>

export module repro.bytes;

export namespace repro {

using ByteBuffer = std::vector<std::byte>;

} // namespace repro
