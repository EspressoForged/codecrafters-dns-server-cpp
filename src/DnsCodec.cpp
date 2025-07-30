#include "DnsCodec.h"
#include "Utility.h"
#include <iostream>
#include <map>

// Helper to decode a domain name, handling labels and compression pointers.
std::expected<std::string, ParseError> decodeName(std::span<const std::byte> buffer, size_t& offset) {
    std::string name;
    size_t current_offset = offset;
    int jumps = 0;
    const int MAX_JUMPS = 10; // To prevent infinite loops in malformed packets

    while (true) {
        if (current_offset >= buffer.size()) return std::unexpected(ParseError::BufferTooShort);

        uint8_t length = static_cast<uint8_t>(buffer[current_offset]);
        if ((length & 0xC0) == 0xC0) { // Check for pointer
            if (jumps++ > MAX_JUMPS) return std::unexpected(ParseError::MaxPointerJumpsExceeded);

            auto pointer_offset_opt = Utility::read_u16(buffer, current_offset);
            if (!pointer_offset_opt) return std::unexpected(ParseError::BufferTooShort);
            
            size_t pointer_offset = (*pointer_offset_opt) & 0x3FFF;
            
            // For the first jump, we update the main offset. Subsequent jumps are self-contained.
            if (jumps == 1) {
                offset = current_offset; 
            }

            current_offset = pointer_offset;
            continue;
        }

        if (jumps == 0) { // Only advance main offset if not currently jumping
             current_offset++;
        } else {
             current_offset++;
        }

        if (length == 0x00) { // End of name
             if (jumps == 0) offset = current_offset;
            break;
        }
        
        if (current_offset + length > buffer.size()) return std::unexpected(ParseError::BufferTooShort);

        if (!name.empty()) name += ".";
        name.append(reinterpret_cast<const char*>(&buffer[current_offset]), length);

        current_offset += length;
        if (jumps == 0) offset = current_offset;
    }
    return name;
}

std::expected<DnsMessage, ParseError> DnsCodec::decode(std::span<const std::byte> buffer) {
    if (buffer.size() < 12) {
        return std::unexpected(ParseError::BufferTooShort);
    }
    size_t offset = 0;
    DnsMessage message;

    // Decode Header
    auto id = Utility::read_u16(buffer, offset).value();
    auto flags = Utility::read_u16(buffer, offset).value();
    message.header.id = id;
    message.header.qr = (flags >> 15) & 1;
    message.header.opcode = (flags >> 11) & 0xF;
    message.header.authoritative_answer = (flags >> 10) & 1;
    message.header.truncation = (flags >> 9) & 1;
    message.header.recursion_desired = (flags >> 8) & 1;
    message.header.recursion_available = (flags >> 7) & 1;
    message.header.rcode = flags & 0xF;
    
    message.header.question_count = Utility::read_u16(buffer, offset).value();
    message.header.answer_count = Utility::read_u16(buffer, offset).value();
    message.header.authority_count = Utility::read_u16(buffer, offset).value();
    message.header.additional_count = Utility::read_u16(buffer, offset).value();

    // Decode Questions
    for (int i = 0; i < message.header.question_count; ++i) {
        auto name_res = decodeName(buffer, offset);
        if (!name_res) return std::unexpected(name_res.error());
        
        auto type_opt = Utility::read_u16(buffer, offset);
        auto class_opt = Utility::read_u16(buffer, offset);
        if (!type_opt || !class_opt) return std::unexpected(ParseError::BufferTooShort);
        
        message.questions.push_back({*name_res, *type_opt, *class_opt});
    }

    // Decode Answers
    for (int i = 0; i < message.header.answer_count; ++i) {
        auto name_res = decodeName(buffer, offset);
        if (!name_res) return std::unexpected(name_res.error());

        auto type_opt = Utility::read_u16(buffer, offset);
        auto class_opt = Utility::read_u16(buffer, offset);
        auto ttl_opt = Utility::read_u32(buffer, offset);
        auto rd_length_opt = Utility::read_u16(buffer, offset);
        if(!type_opt || !class_opt || !ttl_opt || !rd_length_opt) return std::unexpected(ParseError::BufferTooShort);
        
        uint16_t rd_length = *rd_length_opt;
        if (offset + rd_length > buffer.size()) return std::unexpected(ParseError::BufferTooShort);

        std::vector<std::byte> rdata(rd_length);
        std::copy(buffer.begin() + offset, buffer.begin() + offset + rd_length, rdata.begin());
        offset += rd_length;

        message.answers.push_back({*name_res, *type_opt, *class_opt, *ttl_opt, std::move(rdata)});
    }

    return message;
}


// Helper to encode a domain name into label sequence format.
void encodeName(std::vector<std::byte>& buffer, const std::string& name) {
    size_t start = 0;
    for (size_t i = 0; i < name.length(); ++i) {
        if (name[i] == '.') {
            if (i > start) {
                buffer.push_back(static_cast<std::byte>(i - start));
                for (size_t j = start; j < i; ++j) {
                    buffer.push_back(static_cast<std::byte>(name[j]));
                }
            }
            start = i + 1;
        }
    }
    if (start < name.length()) {
        buffer.push_back(static_cast<std::byte>(name.length() - start));
        for (size_t j = start; j < name.length(); ++j) {
            buffer.push_back(static_cast<std::byte>(name[j]));
        }
    }
    buffer.push_back(std::byte{0}); // Null terminator for the name
}

std::vector<std::byte> DnsCodec::encode(const DnsMessage& message) {
    std::vector<std::byte> buffer;
    
    // Encode Header
    Utility::write_u16(buffer, message.header.id);
    
    uint16_t flags = 0;
    flags |= (message.header.qr << 15);
    flags |= (message.header.opcode << 11);
    flags |= (message.header.authoritative_answer << 10);
    flags |= (message.header.truncation << 9);
    flags |= (message.header.recursion_desired << 8);
    flags |= (message.header.recursion_available << 7);
    flags |= message.header.rcode;
    Utility::write_u16(buffer, flags);
    
    Utility::write_u16(buffer, message.questions.size());
    Utility::write_u16(buffer, message.answers.size());
    Utility::write_u16(buffer, message.authorities.size());
    Utility::write_u16(buffer, message.additionals.size());

    // Encode Questions
    for (const auto& question : message.questions) {
        encodeName(buffer, question.name);
        Utility::write_u16(buffer, question.q_type);
        Utility::write_u16(buffer, question.q_class);
    }
    
    // Encode Answers
    for (const auto& answer : message.answers) {
        encodeName(buffer, answer.name);
        Utility::write_u16(buffer, answer.type);
        Utility::write_u16(buffer, answer.r_class);
        Utility::write_u32(buffer, answer.ttl);
        Utility::write_u16(buffer, answer.rdata.size());
        buffer.insert(buffer.end(), answer.rdata.begin(), answer.rdata.end());
    }

    return buffer;
}