#include "server.hpp"
#include <string>

int main(int argc,char** argv)
{
    unsigned short port = 9999;
    if (argc >= 2) {
    	port = static_cast<unsigned short>(std::stoi(argv[1]));
    }
    Server server(port);
    server.run();

    return 0;
}
