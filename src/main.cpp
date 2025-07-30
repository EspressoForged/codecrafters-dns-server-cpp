#include "DnsCodec.h"
#include "QueryHandler.h"

#include <iostream>
#include <cstring>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <memory>
#include <string>
#include <vector>

int main(int argc, char* argv[]) {
    // Flush after every std::cout / std::cerr
    std::cout << std::unitbuf;
    std::cerr << std::unitbuf;
    
    std::cout << "Logs from your program will appear here!" << std::endl;

    std::unique_ptr<IQueryHandler> handler;

    // Parse command-line arguments to select the handler
    if (argc > 2 && std::string(argv[1]) == "--resolver") {
        std::string resolver_arg = argv[2];
        size_t colon_pos = resolver_arg.find(':');
        std::string resolver_addr = resolver_arg.substr(0, colon_pos);
        std::string resolver_port = resolver_arg.substr(colon_pos + 1);
        handler = std::make_unique<ForwardingHandler>(resolver_addr, resolver_port);
        std::cout << "Mode: DNS Forwarder, Resolver: " << resolver_addr << ":" << resolver_port << std::endl;
    } else {
        handler = std::make_unique<StagedResponseHandler>();
        std::cout << "Mode: Staged Responder" << std::endl;
    }

    int udpSocket = socket(AF_INET, SOCK_DGRAM, 0);
    if (udpSocket == -1) {
        std::cerr << "Socket creation failed: " << strerror(errno) << std::endl;
        return 1;
    }

    int reuse = 1;
    if (setsockopt(udpSocket, SOL_SOCKET, SO_REUSEPORT, &reuse, sizeof(reuse)) < 0) {
        std::cerr << "SO_REUSEPORT failed: " << strerror(errno) << std::endl;
        return 1;
    }

    sockaddr_in serv_addr = {};
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(2053);
    serv_addr.sin_addr.s_addr = INADDR_ANY;

    if (bind(udpSocket, reinterpret_cast<struct sockaddr*>(&serv_addr), sizeof(serv_addr)) != 0) {
        std::cerr << "Bind failed: " << strerror(errno) << std::endl;
        return 1;
    }

    char buffer[512];
    sockaddr_in clientAddress;
    socklen_t clientAddrLen = sizeof(clientAddress);

    while (true) {
        int bytesRead = recvfrom(udpSocket, buffer, sizeof(buffer), 0, reinterpret_cast<struct sockaddr*>(&clientAddress), &clientAddrLen);
        if (bytesRead == -1) {
            std::cerr << "Error receiving data: " << strerror(errno) << std::endl;
            continue;
        }

        std::cout << "Received " << bytesRead << " bytes from client." << std::endl;
        
        auto decoded_message = DnsCodec::decode({reinterpret_cast<std::byte*>(buffer), (size_t)bytesRead});

        if (!decoded_message) {
            std::cerr << "Failed to decode message. Error: " << static_cast<int>(decoded_message.error()) << std::endl;
            continue; // Or send a format error response
        }
        
        DnsMessage response_message = handler->handle_query(*decoded_message);
        
        std::vector<std::byte> response_buffer = DnsCodec::encode(response_message);

        if (sendto(udpSocket, response_buffer.data(), response_buffer.size(), 0, reinterpret_cast<struct sockaddr*>(&clientAddress), clientAddrLen) == -1) {
            std::cerr << "Failed to send response: " << strerror(errno) << std::endl;
        } else {
            std::cout << "Sent " << response_buffer.size() << " bytes of response." << std::endl;
        }
    }

    close(udpSocket);
    return 0;
}