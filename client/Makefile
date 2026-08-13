CXX = g++
CXXFLAGS = -O2 -Wall
LDFLAGS = -lsctp

all: client

client: main.cpp
	$(CXX) $(CXXFLAGS) -o client main.cpp $(LDFLAGS)

clean:
	rm -f client
