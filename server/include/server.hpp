#pragma once

#include <cstdint>
#include <vector>

#include <netinet/in.h>

struct ServerConfig
{
    std::vector<sockaddr_in> bind_addresses;  // empty = all local addresses
    uint16_t port = 9999;
    uint16_t streams = 16;                    // max inbound / outbound streams
    bool events = false;                      // print SCTP notifications
};

class Server
{
public:
    explicit Server(ServerConfig config);
    ~Server();

    void run();

private:
    ServerConfig config_;
    int socket_;
};
