CXX = g++
CXXFLAGS = -O2 -Wall
LDFLAGS = -lsctp

all: server

server: main.cpp
	$(CXX) $(CXXFLAGS) -o server main.cpp $(LDFLAGS)

clean:
	rm -f server
