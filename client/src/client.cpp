#include "client.hpp"
#include "sctp_utils.hpp"

#include <chrono>
#include <iostream>
#include <string>
#include <thread>

#include <netinet/sctp.h>
#include <sys/socket.h>
#include <unistd.h>

Client::Client(ClientConfig config)
    : config_(std::move(config)),
      socket_(-1)
{
}

Client::~Client()
{
    if (socket_ >= 0)
    {
        close(socket_);
    }
}

bool Client::connect_to_server()
{
    socket_ = socket(AF_INET, SOCK_STREAM, IPPROTO_SCTP);
    if (socket_ < 0)
    {
        perror("socket");
        return false;
    }

    if (!sctp_utils::set_streams(socket_, config_.streams) ||
        !sctp_utils::subscribe_events(socket_, config_.events))
    {
        return false;
    }

    // Binding several local addresses makes the client multihomed too.
    if (!config_.bind_addresses.empty() &&
        !sctp_utils::bind_all(socket_, config_.bind_addresses, 0))
    {
        return false;
    }

    // sctp_connectx gives the kernel every server address at once; the
    // association then uses one as primary path and the rest as backups.
    while (sctp_connectx(socket_,
                         reinterpret_cast<sockaddr*>(config_.connect_addresses.data()),
                         static_cast<int>(config_.connect_addresses.size()),
                         nullptr) < 0)
    {
        perror("sctp_connectx");
        std::cout << "Server not ready, retrying in 2 seconds...\n";
        std::this_thread::sleep_for(std::chrono::seconds(2));
    }

    std::cout << "Connected on port " << config_.port << '\n'
              << "  local addresses: " << sctp_utils::local_addresses(socket_) << '\n'
              << "  peer addresses:  " << sctp_utils::peer_addresses(socket_) << '\n';
    return true;
}

bool Client::send_and_receive(const std::string& message, uint16_t stream)
{
    if (sctp_sendmsg(socket_, message.data(), message.size(),
                     nullptr, 0, 0, 0, stream, 0, 0) < 0)
    {
        perror("sctp_sendmsg");
        return false;
    }

    char buffer[65536];

    // Notifications arrive on the same socket as data, so keep reading
    // until the echo itself comes back.
    while (true)
    {
        sctp_sndrcvinfo info{};
        int flags = 0;

        const ssize_t received = sctp_recvmsg(
            socket_, buffer, sizeof(buffer), nullptr, nullptr, &info, &flags);

        if (received <= 0)
        {
            std::cout << "Server disconnected\n";
            return false;
        }

        if (flags & MSG_NOTIFICATION)
        {
            sctp_utils::print_notification("", buffer, static_cast<size_t>(received));
            continue;
        }

        std::cout << sctp_utils::timestamp() << "Server (stream " << info.sinfo_stream << "): "
                  << std::string(buffer, static_cast<size_t>(received)) << '\n';
        return true;
    }
}

void Client::run()
{
    if (!connect_to_server())
    {
        return;
    }

    if (config_.demo)
    {
        for (unsigned counter = 1;; ++counter)
        {
            const auto stream = static_cast<uint16_t>(counter % config_.streams);
            if (!send_and_receive("Telemetry message #" + std::to_string(counter), stream))
            {
                return;
            }
            std::this_thread::sleep_for(std::chrono::seconds(1));
        }
    }

    std::string message;
    unsigned counter = 0;

    while (std::cout << "> " && std::getline(std::cin, message))
    {
        if (message == "exit")
        {
            return;
        }

        const auto stream = static_cast<uint16_t>(counter++ % config_.streams);
        if (!send_and_receive(message, stream))
        {
            return;
        }
    }
}
