#pragma once

#include <cstdint>

class Server
{
public:
    explicit Server(uint16_t port);
    ~Server();

    void run();

private:
    uint16_t port_;
    int socket_;
};
