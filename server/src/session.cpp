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
    std::cout << "Session [" << socket_ << "] started\n" << std::endl;

    char buffer[1024];

    while (true)
    {
        struct iovec iov{};
        iov.iov_base = buffer;
        iov.iov_len = sizeof(buffer);

        struct msghdr msg{};
        msg.msg_iov = &iov;
        msg.msg_iovlen = 1;

        ssize_t received = recvmsg(
            socket_,
            &msg,
            0
        );

        if (received <= 0)
        {
            break;
        }

        std::string message(buffer, received);

        std::cout << "Session [" << socket_ << "] "
                  << "Received: "
                  << message
                  << '\n' << std::endl;

        // Echo using sendmsg()
        struct iovec sendIov{};
        sendIov.iov_base = buffer;
        sendIov.iov_len = received;

        struct msghdr sendMsg{};
        sendMsg.msg_iov = &sendIov;
        sendMsg.msg_iovlen = 1;

        ssize_t sent = sendmsg(
            socket_,
            &sendMsg,
            0
        );

        if (sent < 0)
        {
            perror("sendmsg");
            break;
        }
    }

    std::cout << "Session ended\n" << std::endl;
}
