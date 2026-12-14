#include "client.hpp"

#include <charconv>
#include <iostream>
#include <string>

int main(int argc, char** argv)
{
    bool demo_mode = false;
    int argument_index = 1;

    if (argc > 1 && std::string(argv[1]) == "--demo")
    {
        demo_mode = true;
        argument_index++;
    }

    const std::string host =
        argc > argument_index ? argv[argument_index] : "127.0.0.1";
    const std::string port_text =
        argc > argument_index + 1 ? argv[argument_index + 1] : "9999";

    uint16_t port{};
    const auto [end, error] = std::from_chars(
        port_text.data(),
        port_text.data() + port_text.size(),
        port
    );

    if (error != std::errc{} || end != port_text.data() + port_text.size() ||
        port == 0)
    {
        std::cerr << "Invalid port: " << port_text << '\n' << std::endl;
        return 2;
    }

    Client client(demo_mode, host, port);
    client.run();

    return 0;
}
