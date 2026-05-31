#ifndef NETWORKMANAGER_H
#define NETWORKMANAGER_H
#include <sys/types.h>    // socket, bind
#include <sys/socket.h>   // socket, bind, listen, inet_ntoa
#include <netinet/in.h>   // htonl, htons, inet_ntoa
#include <arpa/inet.h>    // inet_ntoa
#include <netdb.h>        // gethostbyname
#include <unistd.h>       // read, write, close
#include <strings.h>      // bzero
#include <netinet/tcp.h>  // SO_REUSEADDR
#include <sys/uio.h>      // writev
#include <fcntl.h>        // for file descriptor manipulation (need for non-blocking sockets)
#include <poll.h>
#include <cstdint>
#include <vector>       // ?
#include <iostream>
#include <deque>
#include "Protocol.h"

/* Class definition here */

struct PacketState {
    bool reading_length = true;
    uint32_t expected_size = 0;
    size_t received_so_far = 0;

    char length_buffer[4] = {0}; // our expected (total) length
    std::vector<char> payload;
};

class NetworkBase {
    private:
    std::deque<Message> packet_queue;
    bool send_packet(int sock, const std::vector<char>& payload);
    void queue_packet(const std::vector<char>& payload, int connection_id = -1);
    
    public:

    bool get_next_packet(Message& out);

};

// (optional): to possibly be implented
class NetworkClient : public NetworkBase {
    private:
    int sock; // socket used by client

    PacketState c_state;
    pollfd c_poll;

    public:

    void polling();

    // NETWORK PROTOCOLS PER SPEC:
    bool register_user(const std::string& name);
    bool unregister_user();
    bool list_games();
    bool create_game();
    bool join_game(int lobby_id);
    bool exit_game(int lobby_id);
    bool send_input(int row, int col);
};

// (optional): to possibly be implemented
class NetworkServer {
    private:
    int listen_sock; // socket used by server for listening (name either: listen_sock, or server_sock)

    // std::deque<Message> packet_queue;

    int current_connections; // number of currently connected clients
    int max_connections;

    pollfd lpoll;  // listening poll
    pollfd* cpoll; // holds/manages sockets of currently connected clients (SERVER ONLY)
    PacketState* states;  // the packet "state" of each connection

    public:

    void polling();

    bool send_to_server(const std::vector<char>& payload);
    bool receive_from_server();

    bool send_to_client(int index, const std::vector<char>& payload);
    bool receive_from_client(int index);
};

// currently what i'm using
class Network {
    private:
    int client_sock; // socket used by client
    int listen_sock; // socket used by server for listening (name either: listen_sock, or server_sock)

    std::deque<Message> packet_queue;

    // server
    int current_connections; // number of currently connected clients
    int max_connections;
    bool isServer; 

    pollfd lpoll;
    pollfd* cpoll; // holds/manages sockets of currently connected clients (SERVER ONLY)
    PacketState* states;

    // client
    PacketState c_state;
    pollfd c_poll;
    bool send_packet(int sock, const std::vector<char>& payload);

    public:
    Network(); // ?
    ~Network(); // destructor, close sockets, clean-up, etc.

    bool init_client(const char* addr, const char* port);   // instantiate client socket
    bool init_server(const int port, int num_con);        // instantiate server socket

    void server_polling();
    void client_polling();

    // send_message
    // bool send_message(char* packet, size_t size);
    // bool send_packet(int sock, const std::vector<char> payload);
    bool send_to_server(const std::vector<char>& payload);
    bool send_to_client(int index, const std::vector<char>& payload);
    bool receive_from_client(int index);
    bool receive_from_server();

    bool get_next_packet(Message& out);
};

#endif