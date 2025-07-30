#pragma once

#include <cstdint>
#include <span>
#include <optional>

namespace Utility {

// Reads a 16-bit big-endian integer from the buffer at the given offset.
inline std::optional<uint16_t> read_u16(std::span<const std::byte> buffer, size_t& offset) {
    if (offset + 2 > buffer.size()) {
        return std::nullopt;
    }
    uint16_t value = (static_cast<uint16_t>(buffer[offset]) << 8) | static_cast<uint16_t>(buffer[offset + 1]);
    offset += 2;
    return value;
}

// Reads a 32-bit big-endian integer from the buffer at the given offset.
inline std::optional<uint32_t> read_u32(std::span<const std::byte> buffer, size_t& offset) {
    if (offset + 4 > buffer.size()) {
        return std::nullopt;
    }
    uint32_t value = (static_cast<uint32_t>(buffer[offset]) << 24) |
                     (static_cast<uint32_t>(buffer[offset + 1]) << 16) |
                     (static_cast<uint32_t>(buffer[offset + 2]) << 8) |
                      static_cast<uint32_t>(buffer[offset + 3]);
    offset += 4;
    return value;
}

// Writes a 16-bit integer to the buffer in big-endian format.
inline void write_u16(std::vector<std::byte>& buffer, uint16_t value) {
    buffer.push_back(static_cast<std::byte>((value >> 8) & 0xFF));
    buffer.push_back(static_cast<std::byte>(value & 0xFF));
}

// Writes a 32-bit integer to the buffer in big-endian format.
inline void write_u32(std::vector<std::byte>& buffer, uint32_t value) {
    buffer.push_back(static_cast<std::byte>((value >> 24) & 0xFF));
    buffer.push_back(static_cast<std::byte>((value >> 16) & 0xFF));
    buffer.push_back(static_cast<std::byte>((value >> 8) & 0xFF));
    buffer.push_back(static_cast<std::byte>(value & 0xFF));
}

} // namespace Utility