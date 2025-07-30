#include "QueryHandler.h"
#include "DnsCodec.h"

#include <iostream>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <vector>

// Constructor for the Forwarding Handler
ForwardingHandler::ForwardingHandler(const std::string& address, const std::string& port) {
    _resolver_address = {
        .sin_family = AF_INET,
        .sin_port = htons(static_cast<uint16_t>(std::stoi(port)))
    };
    inet_pton(AF_INET, address.c_str(), &_resolver_address.sin_addr);
}

// Handles a query by forwarding it to the configured resolver.
// Also manages splitting multi-question queries.
DnsMessage ForwardingHandler::handle_query(const DnsMessage& query) {
    if (query.header.opcode != 0) {
        DnsMessage response;
        response.header = query.header; // Copy ID, OPCODE, RD flag
        response.header.qr = true;      // This is a response
        response.header.rcode = 4;      // 4: Not Implemented
        return response;
    }

    if (query.questions.empty()) {
        DnsMessage response;
        response.header = query.header;
        response.header.qr = true;
        response.header.rcode = 0; // No Error for an empty standard query
        return response;
    }

    int client_socket = socket(AF_INET, SOCK_DGRAM, 0);
    if (client_socket == -1) {
        std::cerr << "Failed to create resolver socket." << std::endl;
        DnsMessage response;
        response.header = query.header;
        response.header.qr = true;
        response.header.rcode = 2; // Server Failure
        return response;
    }

    DnsMessage final_response;
    final_response.header = query.header; // Copy original header (ID, flags, etc.)
    final_response.header.qr = true;      // Mark as a response
    final_response.header.recursion_available = true; // We offer recursion via the forwarder
    final_response.questions = query.questions; // Echo all original questions

    // Handle multiple questions by sending separate queries and aggregating results
    for (const auto& question : query.questions) {
        DnsMessage single_query_msg;
        // Use a new ID for each sub-query to avoid confusion at the resolver
        single_query_msg.header.id = query.header.id;
        single_query_msg.header.recursion_desired = true;
        single_query_msg.questions.push_back(question);

        auto encoded_query = DnsCodec::encode(single_query_msg);

        sendto(client_socket, encoded_query.data(), encoded_query.size(), 0,
               reinterpret_cast<const struct sockaddr*>(&_resolver_address), sizeof(_resolver_address));

        char response_buffer[512];
        int bytes_read = recvfrom(client_socket, response_buffer, sizeof(response_buffer), 0, nullptr, nullptr);
        
        if (bytes_read > 0) {
            auto decoded_resp = DnsCodec::decode({reinterpret_cast<std::byte*>(response_buffer), (size_t)bytes_read});
            if (decoded_resp) {
                // Add the answers from this sub-query to our final response
                final_response.answers.insert(final_response.answers.end(), 
                                              decoded_resp->answers.begin(), 
                                              decoded_resp->answers.end());
            } else {
                std::cerr << "Failed to decode resolver response" << std::endl;
            }
        }
    }
    
    close(client_socket);
    return final_response;
}


// Implementation for the simple, staged handler.
DnsMessage StagedResponseHandler::handle_query(const DnsMessage& query) {
    DnsMessage response;
    response.header = query.header; // Copy ID, opcode, RD flag etc.
    response.header.qr = true;      // This is a response
    response.header.recursion_available = false; // No recursion for this handler

    // Logic for RCODE based on OPCODE
    if (query.header.opcode != 0) {
        response.header.rcode = 4; // Not Implemented
        return response;
    }
    response.header.rcode = 0; // No Error

    if (!query.questions.empty()) {
        response.questions = query.questions;
        
        // For each question, provide a dummy A record
        for(const auto& q : query.questions) {
            ResourceRecord answer;
            answer.name = q.name;
            answer.type = 1; // A record
            answer.r_class = 1; // IN class
            answer.ttl = 60;
            // RDATA for 8.8.8.8
            answer.rdata = {std::byte{8}, std::byte{8}, std::byte{8}, std::byte{8}};
            response.answers.push_back(answer);
        }
    }
    
    return response;
}