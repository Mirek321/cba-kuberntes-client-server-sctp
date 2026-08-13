#include "Server.hpp"
#include "Session.hpp"

#include <iostream>
#include <thread>

#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netinet/sctp.h>

Server::Server(uint16_t port)
    : port_(port),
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
    socket_ = socket(
        AF_INET,
        SOCK_STREAM,
        IPPROTO_SCTP
    );

    if (socket_ < 0)
    {
        perror("socket");
        return;
    }

    sockaddr_in address{};

    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_ANY);
    address.sin_port = htons(port_);

    if (bind(
            socket_,
            reinterpret_cast<sockaddr*>(&address),
            sizeof(address)) < 0)
    {
        perror("bind");
        return;
    }

    if (listen(socket_, 10) < 0)
    {
        perror("listen");
        return;
    }

    std::cout << "SCTP server listening on "
              << port_
              << '\n';

    while (true)
    {
        int clientSocket = accept(
            socket_,
            nullptr,
            nullptr
        );

        if (clientSocket < 0)
        {
            perror("accept");
            continue;
        }

        std::cout << "New client connected\n";

        std::thread(
            [clientSocket]()
            {
                Session session(clientSocket);
                session.run();
            }
        ).detach();
    }
}
