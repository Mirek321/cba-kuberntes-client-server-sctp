#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include <netinet/in.h>

struct ClientConfig
{
    std::vector<sockaddr_in> bind_addresses;     // empty = let the kernel choose
    std::vector<sockaddr_in> connect_addresses;  // all addresses of the server
    uint16_t port = 9999;
    uint16_t streams = 1;                        // outbound streams, used round-robin
    bool events = false;                         // print SCTP notifications
    bool demo = false;                           // send telemetry every second
};

class Client
{
public:
    explicit Client(ClientConfig config);
    ~Client();

    void run();

private:
    bool connect_to_server();
    bool send_and_receive(const std::string& message, uint16_t stream);

    ClientConfig config_;
    int socket_;
};
