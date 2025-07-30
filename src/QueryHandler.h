#pragma once

#include "DnsProtocol.h"
#include <memory>
#include <string>
#include <netinet/in.h>

// Abstract base class for defining a query resolution strategy.
class IQueryHandler {
public:
    virtual ~IQueryHandler() = default;
    
    // Main method to process a parsed DNS query and formulate a response.
    virtual DnsMessage handle_query(const DnsMessage& query) = 0;
};

// A handler that performs forwarding to an upstream resolver.
// This is the implementation for the final test case.
class ForwardingHandler : public IQueryHandler {
public:
    ForwardingHandler(const std::string& address, const std::string& port);
    DnsMessage handle_query(const DnsMessage& query) override;

private:
    sockaddr_in _resolver_address;
};


// A handler that provides the static or mimicked responses required
// to pass the first 6 test stages.
class StagedResponseHandler : public IQueryHandler {
public:
    DnsMessage handle_query(const DnsMessage& query) override;
};