#include "client.hpp"
#include "sctp_utils.hpp"

#include <csignal>
#include <iostream>
#include <string>

namespace {

void usage()
{
    std::cerr <<
        "Usage: client [--demo] [--connect IP[,IP...]] [--bind IP[,IP...]]\n"
        "              [--port N] [--streams N] [--events]\n"
        "\n"
        "  --demo     send a telemetry message every second (else interactive)\n"
        "  --connect  server addresses (default: 127.0.0.1)          env SCTP_CONNECT\n"
        "  --bind     local addresses (default: chosen by kernel)    env SCTP_BIND\n"
        "  --port     server port (default: 9999)                    env SCTP_PORT\n"
        "  --streams  outbound streams, used round-robin (default 1) env SCTP_STREAMS\n"
        "  --events   print SCTP notifications                       env SCTP_EVENTS=1\n";
}

}  // namespace

int main(int argc, char** argv)
{
    std::cout << std::unitbuf;
    std::signal(SIGPIPE, SIG_IGN);

    std::string connect = sctp_utils::env_or("SCTP_CONNECT", "127.0.0.1");
    std::string bind = sctp_utils::env_or("SCTP_BIND", "");
    std::string port_text = sctp_utils::env_or("SCTP_PORT", "9999");
    std::string streams_text = sctp_utils::env_or("SCTP_STREAMS", "1");
    bool events = sctp_utils::env_or("SCTP_EVENTS", "0") == "1";
    bool demo = sctp_utils::env_or("SCTP_DEMO", "0") == "1";

    for (int i = 1; i < argc; ++i)
    {
        const std::string arg = argv[i];
        const bool has_value = i + 1 < argc;

        if (arg == "--demo") demo = true;
        else if (arg == "--events") events = true;
        else if (arg == "--connect" && has_value) connect = argv[++i];
        else if (arg == "--bind" && has_value) bind = argv[++i];
        else if (arg == "--port" && has_value) port_text = argv[++i];
        else if (arg == "--streams" && has_value) streams_text = argv[++i];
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

    const auto bind_addresses = sctp_utils::parse_addresses(bind, 0);
    const auto connect_addresses = sctp_utils::parse_addresses(connect, *port);
    if (!bind_addresses || !connect_addresses || connect_addresses->empty())
    {
        usage();
        return 2;
    }

    Client client(ClientConfig{*bind_addresses, *connect_addresses, *port, *streams, events, demo});
    client.run();
    return 0;
}
