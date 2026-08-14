#include "session.hpp"

#include <iostream>
#include <string>

#include <unistd.h>
#include <sys/socket.h>

Session::Session(int socket)
    : socket_(socket)
{
}

Session::~Session()
{
    close(socket_);
}

void Session::run()
{
    std::cout << "Session ["<< socket_  <<"] started\n";

    char buffer[1024];

    while (true)
    {
        ssize_t received = recv(
            socket_,
            buffer,
            sizeof(buffer),
            0
        );

        if (received <= 0)
        {
            break;
        }

        std::string message(buffer, received);

        std::cout << "Session ["<< socket_ <<"] "<< "Received: "
                  << message
                  << '\n';

        // Echo
        ssize_t sent = send(
            socket_,
            buffer,
            received,
            0
        );

        if (sent < 0)
        {
            perror("send");
            break;
        }
    }

    std::cout << "Session ended\n";
}
