#include "server.hpp"
#include "session.hpp"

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

    	sockaddr_in addresses[2]{};

	addresses[0].sin_family = AF_INET;
	addresses[0].sin_port = htons(port_);
	inet_pton(AF_INET, "192.168.100.101", &addresses[0].sin_addr);

	addresses[1].sin_family = AF_INET;
        addresses[1].sin_port = htons(port_);
        inet_pton(AF_INET, "192.168.200.101", &addresses[1].sin_addr);

	if (sctp_bindx(
	        socket_,
	        reinterpret_cast<sockaddr*>(addresses),
	        2,
	        SCTP_BINDX_ADD_ADDR) < 0)
	{
	    perror("sctp_bindx");
	    return;
		}

	std::cout << "sctp_bindx successful\n" << std::endl;
    if (listen(socket_, 10) < 0)
    {
        perror("listen");
        return;
    }
std::cout << "listen successful\n";
    std::cout << "SCTP server listening on "
              << port_
              << '\n' <<  std::endl;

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

        std::cout << "New client connected\n" << std::endl;

        std::thread(
            [clientSocket]()
            {
                Session session(clientSocket);
                session.run();
            }
        ).detach();
    }
}
