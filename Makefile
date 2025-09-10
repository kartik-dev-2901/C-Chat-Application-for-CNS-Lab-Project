CXX = g++
CXXFLAGS = -std=c++11 -pthread

all: server client contacts

server: server.cpp
	$(CXX) $(CXXFLAGS) server.cpp -o server

client: client.cpp
	$(CXX) $(CXXFLAGS) client.cpp -o client

contacts: contacts.cpp
	$(CXX) $(CXXFLAGS) contacts.cpp -o contacts

clean:
	rm -f server client contacts
