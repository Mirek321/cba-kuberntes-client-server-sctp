#include <iostream>
#include <cstdlib>
#include <cstring>
#include <unistd.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <netinet/sctp.h>

constexpr int DEFAULT_PORT = 5000;
constexpr int BUF_SIZE = 4096;

int main(int argc, char** argv) {
    const char* host = (argc > 1) ? argv[1] : "127.0.0.1";
    int port = (argc > 2) ? std::atoi(argv[2]) : DEFAULT_PORT;
    const char* msg = (argc > 3) ? argv[3] : "Hello SCTP from client";

    int sock = ::socket(AF_INET, SOCK_STREAM, IPPROTO_SCTP);
    if (sock < 0) { perror("socket"); return 1; }

    sockaddr_in serv{};
    serv.sin_family = AF_INET;
    serv.sin_port = htons(port);
    if (inet_pton(AF_INET, host, &serv.sin_addr) != 1) {
        std::cerr << "Invalid address: " << host << "\n";
        close(sock);
        return 1;
    }

    if (connect(sock, (sockaddr*)&serv, sizeof(serv)) < 0) { perror("connect"); close(sock); return 1; }

    ssize_t sent = ::send(sock, msg, std::strlen(msg), 0);
    if (sent < 0) { perror("send"); close(sock); return 1; }

    char buf[BUF_SIZE + 1];
    ssize_t n = ::recv(sock, buf, BUF_SIZE, 0);
    if (n < 0) { perror("recv"); close(sock); return 1; }
    buf[n] = '\0';

    std::cout << "Received echo: " << buf << "\n";

    close(sock);
    return 0;
}
