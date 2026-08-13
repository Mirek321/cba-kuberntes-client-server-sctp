#pragma once

#include <cstdint>

class Client
{
public:
    Client(const char* address, uint16_t port);
    ~Client();

    void run();

private:
    const char* address_;
    uint16_t port_;
    int socket_;
};
