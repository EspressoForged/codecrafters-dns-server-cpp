#pragma once

#include <cstdint>
#include <span>
#include <optional>
#include <vector>
#include <bit> // For std::endian
#include <algorithm> // For std::copy with C++23 std::byteswap

namespace Utility {

// Reads a 16-bit big-endian integer from the buffer at the given offset.
inline std::optional<uint16_t> read_u16(std::span<const std::byte> buffer, size_t& offset) {
    if (offset + 2 > buffer.size()) {
        return std::nullopt;
    }
    uint16_t value;
    std::copy_n(buffer.begin() + offset, 2, reinterpret_cast<std::byte*>(&value));
    offset += 2;

    if (std::endian::native == std::endian::little) {
        return std::byteswap(value);
    }
    return value;
}

// Reads a 32-bit big-endian integer from the buffer at the given offset.
inline std::optional<uint32_t> read_u32(std::span<const std::byte> buffer, size_t& offset) {
    if (offset + 4 > buffer.size()) {
        return std::nullopt;
    }
    uint32_t value;
    std::copy_n(buffer.begin() + offset, 4, reinterpret_cast<std::byte*>(&value));
    offset += 4;

    if (std::endian::native == std::endian::little) {
        return std::byteswap(value);
    }
    return value;
}

// Writes a 16-bit integer to the buffer in big-endian (network) format.
inline void write_u16(std::vector<std::byte>& buffer, uint16_t value) {
    uint16_t network_value = (std::endian::native == std::endian::little) ? std::byteswap(value) : value;
    const std::byte* bytes = reinterpret_cast<const std::byte*>(&network_value);
    buffer.insert(buffer.end(), bytes, bytes + sizeof(uint16_t));
}

// Writes a 32-bit integer to the buffer in big-endian (network) format.
inline void write_u32(std::vector<std::byte>& buffer, uint32_t value) {
    uint32_t network_value = (std::endian::native == std::endian::little) ? std::byteswap(value) : value;
    const std::byte* bytes = reinterpret_cast<const std::byte*>(&network_value);
    buffer.insert(buffer.end(), bytes, bytes + sizeof(uint32_t));
}

} // namespace Utility