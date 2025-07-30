#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include <expected>
#include <variant>

// Enum for clear error handling during parsing.
enum class ParseError {
    BufferTooShort,
    InvalidLabel,
    MaxPointerJumpsExceeded,
    UnsupportedQueryType,
    InvalidHeaderFlags
};

// Represents the 12-byte DNS header.
struct DnsHeader {
    uint16_t id = 0;
    bool qr = false; // Query (0) or Response (1)
    uint8_t opcode = 0;
    bool authoritative_answer = false;
    bool truncation = false;
    bool recursion_desired = false;
    bool recursion_available = false;
    uint8_t rcode = 0; // Response Code
    uint16_t question_count = 0;
    uint16_t answer_count = 0;
    uint16_t authority_count = 0;
    uint16_t additional_count = 0;
};

// Represents a question in the Question Section.
struct DnsQuestion {
    std::string name;
    uint16_t q_type = 1;  // A Record
    uint16_t q_class = 1; // IN Class
};

// Represents a Resource Record in the Answer, Authority, or Additional sections.
struct ResourceRecord {
    std::string name;
    uint16_t type;
    uint16_t r_class;
    uint32_t ttl;
    std::vector<std::byte> rdata;
};

// Top-level structure for a complete DNS message.
struct DnsMessage {
    DnsHeader header;
    std::vector<DnsQuestion> questions;
    std::vector<ResourceRecord> answers;
    std::vector<ResourceRecord> authorities;
    std::vector<ResourceRecord> additionals;
};