#include "server.hpp"
#include "session.hpp"
#include "sctp_utils.hpp"

#include <iostream>
#include <thread>

#include <netinet/sctp.h>
#include <sys/socket.h>
#include <unistd.h>

Server::Server(ServerConfig config)
    : config_(std::move(config)),
      socket_(-1)
{
}

Server::~Server()
{
    if (socket_ >= 0)
    {
        close(socket_);
    }
}

void Server::run()
{
    // One-to-one style SCTP socket: behaves like a TCP socket
    // (listen / accept), but each accepted socket is an SCTP association.
    socket_ = socket(AF_INET, SOCK_STREAM, IPPROTO_SCTP);
    if (socket_ < 0)
    {
        perror("socket");
        return;
    }

    const int reuse = 1;
    setsockopt(socket_, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));

    // Options set on the listening socket are inherited by accepted sockets.
    if (!sctp_utils::set_streams(socket_, config_.streams) ||
        !sctp_utils::subscribe_events(socket_, config_.events) ||
        !sctp_utils::bind_all(socket_, config_.bind_addresses, config_.port))
    {
        return;
    }

    if (listen(socket_, 10) < 0)
    {
        perror("listen");
        return;
    }

    std::cout << "SCTP server listening on port " << config_.port << '\n'
              << "  local addresses: " << sctp_utils::local_addresses(socket_) << '\n';

    while (true)
    {
        const int client_socket = accept(socket_, nullptr, nullptr);
        if (client_socket < 0)
        {
            perror("accept");
            continue;
        }

        std::cout << "New association, peer addresses: "
                  << sctp_utils::peer_addresses(client_socket) << '\n';

        std::thread([client_socket]()
        {
            Session session(client_socket);
            session.run();
        }).detach();
    }
}
