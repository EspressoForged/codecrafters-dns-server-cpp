#pragma once

#include "DnsProtocol.h"
#include <span>
#include <expected>
#include <vector>

// DnsCodec handles the translation between raw network bytes and our C++ data structures.
class DnsCodec {
public:
    // Decodes a raw byte buffer into a structured DnsMessage.
    // This function handles the full DNS wire format, including label compression.
    static std::expected<DnsMessage, ParseError> decode(std::span<const std::byte> buffer);

    // Encodes a structured DnsMessage into a raw byte vector ready for network transmission.
    // This function generates uncompressed domain names as required.
    static std::vector<std::byte> encode(const DnsMessage& message);
};