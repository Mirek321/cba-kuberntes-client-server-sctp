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

    /*
     * Local address.
     *
     * For now we use only one local address.
     * Later another address can be added to sctp_bindx().
     */
    sockaddr_in localAddress{};

    localAddress.sin_family = AF_INET;
    localAddress.sin_port = htons(0);

    // Use wildcard local address so the client binds on any available interface.
    // Binding a non-existent specific IP (e.g. 192.168.100.65) will cause sctp_bindx to fail.
    localAddress.sin_addr.s_addr = htonl(INADDR_ANY);

    /*
     * Bind local SCTP address.
     *
     * Currently only one address.
     */
    if (sctp_bindx(
            socket_,
            reinterpret_cast<sockaddr*>(&localAddress),
            1,
            SCTP_BINDX_ADD_ADDR) < 0)
    {
        perror("sctp_bindx");
        return;
    }


    /*
     * Server address.
     *
     * Currently only one remote address.
     */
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


    /*
     * Connect using SCTP.
     *
     * Currently only one server address.
     * Later this can contain multiple addresses.
     */
    sctp_assoc_t associationId{};

    if (sctp_connectx(
            socket_,
            reinterpret_cast<sockaddr*>(&serverAddress),
            1,
            &associationId) < 0)
    {
        perror("sctp_connectx");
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


        // Send message using sendmsg()
        struct iovec sendIov{};

        sendIov.iov_base = message.data();
        sendIov.iov_len = message.size();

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


        // Receive response using recvmsg()
        struct iovec recvIov{};

        recvIov.iov_base = buffer;
        recvIov.iov_len = sizeof(buffer);

        struct msghdr recvMsg{};

        recvMsg.msg_iov = &recvIov;
        recvMsg.msg_iovlen = 1;

        ssize_t received = recvmsg(
            socket_,
            &recvMsg,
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
