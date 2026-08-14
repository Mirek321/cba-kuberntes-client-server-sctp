#include "client.hpp"

#include <iostream>
#include <string>

#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netinet/sctp.h>

Client::Client(const char* address, uint16_t port)
    : address_(address),
      port_(port),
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

void Client::run()
{
    // Create SCTP socket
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

    sockaddr_in serverAddress{};

    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(port_);

    if (inet_pton(
            AF_INET,
            address_,
            &serverAddress.sin_addr) <= 0)
    {
        std::cerr << "Invalid server address\n";
        return;
    }

    // Connect to server
    if (connect(
            socket_,
            reinterpret_cast<sockaddr*>(&serverAddress),
            sizeof(serverAddress)) < 0)
    {
        perror("connect");
        return;
    }

    std::cout << "Connected to server "
              << address_
              << ":"
              << port_
              << '\n';

    char buffer[1024];
    std::string message;

    while (true)
    {
        std::cout << "> ";

        if (!std::getline(std::cin, message))
        {
            break;
        }

        if (message == "exit")
        {
            break;
        }

        // Send message
        ssize_t sent = send(
            socket_,
            message.data(),
            message.size(),
            0
        );

        if (sent < 0)
        {
            perror("send");
            break;
        }

        // Receive response
        ssize_t received = recv(
            socket_,
            buffer,
            sizeof(buffer),
            0
        );

        if (received <= 0)
        {
            std::cout << "Server disconnected\n";
            break;
        }

        std::cout << "Server: "
                  << std::string(buffer, received)
                  << '\n';
    }
}
