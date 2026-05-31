#ifndef NETWORKBASE_H
#define NETWORKBASE_H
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
#include "Encoding.h"

/* Class definition here */

struct PacketState {
    bool reading_length = true;
    uint32_t expected_size = 0;
    size_t received_so_far = 0;

    char length_buffer[4] = {0}; // our expected (total) length
    std::vector<char> payload;
};

class NetworkBase {
    protected:
    std::deque<Message> packet_queue;
    bool send_packet(int sock, const std::vector<char>& payload);
    bool receive_packet(int sock, PacketState& st, int connection_id);
    void queue_packet(const std::vector<char>& payload, int connection_id = -1);
    
    public:

    bool get_next_packet(Message& out);
};


#endif