#include "session.hpp"
#include "sctp_utils.hpp"

#include <iostream>
#include <string>

#include <netinet/sctp.h>
#include <sys/socket.h>
#include <unistd.h>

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
    const std::string prefix = "Session [" + std::to_string(socket_) + "] ";
    std::cout << prefix << "started\n";

    char buffer[65536];

    while (true)
    {
        sctp_sndrcvinfo info{};
        int flags = 0;

        const ssize_t received = sctp_recvmsg(
            socket_, buffer, sizeof(buffer), nullptr, nullptr, &info, &flags);

        if (received <= 0)
        {
            break;
        }

        if (flags & MSG_NOTIFICATION)
        {
            sctp_utils::print_notification(prefix.c_str(), buffer, static_cast<size_t>(received));
            continue;
        }

        std::cout << sctp_utils::timestamp() << prefix << "stream " << info.sinfo_stream << " received: "
                  << std::string(buffer, static_cast<size_t>(received)) << '\n';

        // Echo the message back on the same stream it arrived on.
        if (sctp_sendmsg(socket_, buffer, static_cast<size_t>(received),
                         nullptr, 0, 0, 0, info.sinfo_stream, 0, 0) < 0)
        {
            perror("sctp_sendmsg");
            break;
        }
    }

    std::cout << prefix << "ended\n";
}
