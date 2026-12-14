#pragma once

#include <cstdint>
#include <string>

class Client
{
public:
    Client(bool demo_mode, std::string address, uint16_t port);
    ~Client();

    void run();

private:
    bool demo_mode_;
    std::string address_;
    uint16_t port_;
    int socket_;
};
