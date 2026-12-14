#include "client.hpp"

#include <chrono>
#include <iostream>
#include <string>
#include <thread>

#include <arpa/inet.h>
#include <netinet/in.h>
#include <netinet/sctp.h>
#include <sys/socket.h>
#include <unistd.h>

Client::Client(bool demo_mode, std::string address, uint16_t port)
    : demo_mode_(demo_mode),
      address_(std::move(address)),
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
    // -------------------------------------------------
    // Create SCTP socket
    // -------------------------------------------------

    socket_ = socket(AF_INET, SOCK_STREAM, IPPROTO_SCTP);

    if (socket_ < 0)
    {
        perror("socket");
        return;
    }

    // -------------------------------------------------
    // Local IP addresses - SCTP MULTIHOMING
    // -------------------------------------------------

    sockaddr_in local_addresses[2]{};

    // Client IP 1
    local_addresses[0].sin_family = AF_INET;
    local_addresses[0].sin_port = htons(0);

    if (inet_pton(
            AF_INET,
            "192.168.100.102",
            &local_addresses[0].sin_addr) != 1)
    {
        std::cerr << "Invalid local IP: 192.168.100.102\n";
        return;
    }

    // Client IP 2
    local_addresses[1].sin_family = AF_INET;
    local_addresses[1].sin_port = htons(0);

    if (inet_pton(
            AF_INET,
            "192.168.200.102",
            &local_addresses[1].sin_addr) != 1)
    {
        std::cerr << "Invalid local IP: 192.168.200.102\n";
        return;
    }

    // Bind both client addresses
    if (sctp_bindx(
            socket_,
            reinterpret_cast<sockaddr*>(local_addresses),
            2,
            SCTP_BINDX_ADD_ADDR) < 0)
    {
        perror("sctp_bindx");
        return;
    }

    std::cout << "SCTP socket bound to:\n";
    std::cout << "  192.168.100.102\n";
    std::cout << "  192.168.200.102\n\n";

    // -------------------------------------------------
    // Server IP addresses - SCTP MULTIHOMING
    // -------------------------------------------------

    sockaddr_in server_addresses[2]{};

    // Server IP 1
    server_addresses[0].sin_family = AF_INET;
    server_addresses[0].sin_port = htons(port_);

    if (inet_pton(
            AF_INET,
            "192.168.100.101",
            &server_addresses[0].sin_addr) != 1)
    {
        std::cerr << "Invalid server IP: 192.168.100.101\n";
        return;
    }

    // Server IP 2
    server_addresses[1].sin_family = AF_INET;
    server_addresses[1].sin_port = htons(port_);

    if (inet_pton(
            AF_INET,
            "192.168.200.101",
            &server_addresses[1].sin_addr) != 1)
    {
        std::cerr << "Invalid server IP: 192.168.200.101\n";
        return;
    }

    // -------------------------------------------------
    // Connect to server using both IP addresses
    // -------------------------------------------------

    sctp_assoc_t association_id{};

    while (sctp_connectx(
               socket_,
               reinterpret_cast<sockaddr*>(server_addresses),
               2,
               &association_id) < 0)
    {
        perror("sctp_connectx");

        std::cout
            << "Server not ready. Retrying in 2 seconds...\n";

        std::this_thread::sleep_for(
            std::chrono::seconds(2));
    }

    std::cout << "Connected to server using SCTP multihoming\n";
    std::cout << "Server IP 1: 192.168.100.101\n";
    std::cout << "Server IP 2: 192.168.200.101\n";
    std::cout << "Port: " << port_ << "\n\n";

    // -------------------------------------------------
    // Send and receive
    // -------------------------------------------------

    auto send_and_receive =
        [this](const std::string& message)
    {
        iovec send_iov{};

        send_iov.iov_base =
            const_cast<char*>(message.data());

        send_iov.iov_len =
            message.size();

        msghdr send_message{};

        send_message.msg_iov =
            &send_iov;

        send_message.msg_iovlen =
            1;

        if (sendmsg(
                socket_,
                &send_message,
                MSG_NOSIGNAL) < 0)
        {
            perror("sendmsg");
            return false;
        }

        char buffer[1024];

        iovec receive_iov{};

        receive_iov.iov_base = buffer;
        receive_iov.iov_len = sizeof(buffer);

        msghdr receive_message{};

        receive_message.msg_iov =
            &receive_iov;

        receive_message.msg_iovlen =
            1;

        const ssize_t received =
            recvmsg(
                socket_,
                &receive_message,
                0);

        if (received <= 0)
        {
            std::cout << "Server disconnected\n";
            return false;
        }

        std::cout
            << "Server: "
            << std::string(
                   buffer,
                   static_cast<size_t>(received))
            << "\n";

        return true;
    };

    // -------------------------------------------------
    // Demo mode
    // -------------------------------------------------

    if (demo_mode_)
    {
        for (int counter = 1; ; ++counter)
        {
            if (!send_and_receive(
                    "Telemetry message #" +
                    std::to_string(counter)))
            {
                break;
            }

            std::this_thread::sleep_for(
                std::chrono::seconds(1));
        }

        return;
    }

    // -------------------------------------------------
    // Interactive mode
    // -------------------------------------------------

    std::string message;

    while (std::cout << "> "
           && std::getline(std::cin, message))
    {
        if (message == "exit")
        {
            break;
        }

        if (!send_and_receive(message))
        {
            break;
        }
    }
}
