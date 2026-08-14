#include "client.hpp"
#include <iostream>
#include <cstdlib>

int main(int argc, char** argv) {
    const char* host = (argc > 1) ? argv[1] : "127.0.0.1";
    int port = (argc > 2) ? std::atoi(argv[2]) : 5000;

    Client client(host, static_cast<uint16_t>(port));
    client.run();

    return 0;
}
