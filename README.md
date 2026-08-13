Simple SCTP echo server and client in C

Prerequisites (Debian/Ubuntu):

  sudo apt-get update
  sudo apt-get install -y gcc make libsctp-dev lksctp-tools

Build:

  make

Run server (default port 5000):

  ./server [port]

Run client:

  ./client [host] [port] [message]

Example:

  ./server 5000
  ./client 127.0.0.1 5000 "hello sctp"

The client sends the message and the server echoes it back.
