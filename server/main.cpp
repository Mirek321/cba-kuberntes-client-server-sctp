#include "server.hpp"
#include "sctp_utils.hpp"

#include <csignal>
#include <iostream>
#include <string>

namespace {

void usage()
{
    std::cerr <<
        "Usage: server [--bind IP[,IP...]] [--port N] [--streams N] [--events]\n"
        "\n"
        "  --bind     local addresses to listen on (default: all)   env SCTP_BIND\n"
        "  --port     SCTP port (default: 9999)                      env SCTP_PORT\n"
        "  --streams  max inbound/outbound streams (default: 16)     env SCTP_STREAMS\n"
        "  --events   print SCTP notifications                       env SCTP_EVENTS=1\n";
}

}  // namespace

int main(int argc, char** argv)
{
    // Unbuffered output, so `kubectl logs` shows lines immediately.
    std::cout << std::unitbuf;

    // A peer that disappears while we write must not kill the server.
    std::signal(SIGPIPE, SIG_IGN);

    std::string bind = sctp_utils::env_or("SCTP_BIND", "");
    std::string port_text = sctp_utils::env_or("SCTP_PORT", "9999");
    std::string streams_text = sctp_utils::env_or("SCTP_STREAMS", "16");
    bool events = sctp_utils::env_or("SCTP_EVENTS", "0") == "1";

    for (int i = 1; i < argc; ++i)
    {
        const std::string arg = argv[i];
        const bool has_value = i + 1 < argc;

        if (arg == "--bind" && has_value) bind = argv[++i];
        else if (arg == "--port" && has_value) port_text = argv[++i];
        else if (arg == "--streams" && has_value) streams_text = argv[++i];
        else if (arg == "--events") events = true;
        else
        {
            usage();
            return arg == "--help" || arg == "-h" ? 0 : 2;
        }
    }

    const auto port = sctp_utils::parse_u16(port_text, "port");
    const auto streams = sctp_utils::parse_u16(streams_text, "streams");
    if (!port || !streams)
    {
        return 2;
    }

    auto addresses = sctp_utils::parse_addresses(bind, *port);
    if (!addresses)
    {
        return 2;
    }

    Server server(ServerConfig{*addresses, *port, *streams, events});
    server.run();
    return 1;
}
