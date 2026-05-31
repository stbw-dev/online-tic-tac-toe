#include "NetworkManager.h"

/* Implement class members here */

Network::Network() { 
    this->current_connections = 0;
    this->client_sock = -1;
    this->listen_sock = -1;

    this->max_connections = 0;
    this->isServer = false;

    this->cpoll = nullptr;
    this->states = nullptr;

    lpoll = {};
    c_poll = {};
}

Network::~Network() { 
    if (isServer) {
        // close socket
        // else it's a client
        // close socket
        // delete / delete[] any dynamic memory
        for (int i = 0; i < current_connections; i++) {
            close(cpoll[i].fd);
        }

        if (cpoll != nullptr) {
            std::cout << "DELETING CPOLL!\n"; // remove
            delete[] cpoll;
        }

        if (states != nullptr) {
            delete[] states;
        }

        close(lpoll.fd);
    } else {
        close(client_sock);
    }
}

// ***                        Maximum Length: 80                        *** //

// ------ init_client() 
// ------

bool Network::init_client(const char* addr, const char* port) {
    isServer = false;
    // *** Setting up Sockets *** //
    struct addrinfo temp = {0}, *t;
    temp.ai_family = AF_INET;
    temp.ai_socktype = SOCK_STREAM; // TCP

    getaddrinfo(addr, port, &temp, &t);

    struct sockaddr_in* sendSockAddr;
    bzero((char*)&sendSockAddr, sizeof(sendSockAddr));
    sendSockAddr = (struct sockaddr_in*) t->ai_addr;

    // client socket!
    client_sock = socket(AF_INET, SOCK_STREAM, 0); /* SOCK_STREAM - TCP! */
    // ************************* //

    if (client_sock < 0) {
        std::cout << "Socket init failed!\n"; // remove
        return false;
    }

    fcntl(client_sock, F_SETFL, O_NONBLOCK); // set to non-blocking

    int p = connect(client_sock, (sockaddr*)sendSockAddr, sizeof(struct sockaddr_in));

    if (p == 0) {
        // connected immediately
    } else if (p < 0 && errno == EINPROGRESS) {
        // must wait for socket to be writable (connection complete)
        // Use poll() or select() here
        struct pollfd pf;
        pf.fd = client_sock;
        pf.events = POLLOUT;

        int ret = poll(&pf, 1, 500); // wait 0.5 sec

        if (ret <= 0) {
            return false; // timeout or poll failure
        }

        // must check for socket errors
        int err = 0;
        socklen_t len = sizeof(err);
        getsockopt(client_sock, SOL_SOCKET, SO_ERROR, &err, &len);

        if (err != 0) {
            // connection actually failed
            return false;
        }

        // CONNECTED SUCCESSFULLY
    } else {
        // real error
        return false;
    }

    c_poll.fd = client_sock;
    c_poll.events = POLLIN; 
    c_poll.revents = 0;

    return true;
}

// ------ init_server()
// ------ port : port number
// ------ num_con : number of connections

bool Network::init_server(const int port, int num_con) {
    isServer = true;

    if (num_con <= 0) { // must be greater than 0
        return false;
    } else if (num_con % 2 != 0) { // must be divisible by 2!
        // connected_socks = new int [num_con + 1];
        max_connections = num_con + 1;
        cpoll = new pollfd[num_con + 1];
        states = new PacketState[num_con + 1];
    } else {
        // connected_socks = new int[num_con];
        max_connections = num_con;
        cpoll = new pollfd[num_con];
        states = new PacketState[num_con];
    }

    const int server_port = 2091; // remove

    // ** Socket set-up **//
    sockaddr_in acceptSockAddr;
    bzero((char*)&acceptSockAddr, sizeof(acceptSockAddr));
    acceptSockAddr.sin_family = AF_INET;
    acceptSockAddr.sin_addr.s_addr = htonl(INADDR_ANY);
    acceptSockAddr.sin_port = htons(port); // fix this, port will be passed into function

    // server side connection
    listen_sock = socket(AF_INET, SOCK_STREAM, 0);

    if (listen_sock < 0) {
        std::cout << "Socket failed!\n"; // delete
        return false;
    }

    const int on = 1;
    setsockopt( listen_sock, SOL_SOCKET, SO_REUSEADDR, (char *)&on, sizeof( int ) );

    ::bind(listen_sock, (sockaddr*)&acceptSockAddr, sizeof(acceptSockAddr));
    //*******************//

    listen(listen_sock, 5); // non-blocking

    // set our socket so that it doesn't block when calling accept()
    int flags = fcntl(listen_sock, F_GETFL, 0);
    fcntl(listen_sock, F_SETFL, flags | O_NONBLOCK);

    lpoll.fd = listen_sock;
    lpoll.events = POLLIN;
    
    std::cout << "INIT SUCCESSFUL!\n"; // delete
    return true;
}

void Network::server_polling() {
    // accept incoming connections

    // lpoll.revents = 0; // clear before calling poll() to ensure old data is not processed

    poll(&lpoll, 1, 50);

    // std::cout << "CHECKING CONNECTIONS!\n"; // delete
    if (lpoll.revents & POLLIN) {
        std::cout << "CHECK 2!\n"; // delete
        if (current_connections < max_connections) {
            sockaddr_in newSockAddr;
            socklen_t newSockAddrSize = sizeof(newSockAddr);
            
            int newSock = accept(listen_sock, (sockaddr*)&newSockAddr, &newSockAddrSize);
            
            std::cout << "CHECK 3!\n"; // delete
            if (newSock >= 0) {
                // set the socket for each incoming connection, so that it doesn't block when
                // we need to receive
                fcntl(newSock, F_SETFL, O_NONBLOCK);
                // connected_socks[current_connections] = newSock;
                cpoll[current_connections].fd = newSock;
                cpoll[current_connections].events = POLLIN;
                current_connections++;
                
                // debugging only, remove!
                std::cout << "CLIENT CONNECTED SUCCESSFULLY!\n";
            }
            std::cout << "CHECK 4!\n"; // delete
        }
    }

    // receiving incoming packets
    poll(cpoll, current_connections, 200);

    for (int i = 0; i < current_connections; i++) {
        if (cpoll[i].revents & POLLIN) {
            std::cout << "CHECKING FOR DATA!\n"; // delete
            // receive
            while (1) { 
                bool condition = receive_from_client(i);

                if (!condition) {
                    // client disconnected or error occured
                    // handle disconnect here
                    close(cpoll[i].fd);

                    // move the last client into this slot
                    cpoll[i] = cpoll[current_connections - 1];
                    states[i] = states[current_connections - 1];

                    current_connections--;
                    i--;  // to re-check the moved entry
                    break;
                } else if (states[i].reading_length && states[i].received_so_far == 0) {
                    // if completed and no more bytes, break
                    break;
                }
            }
        }
    }
}

void Network::client_polling() {
    poll(&c_poll, 1, 0);

    if (c_poll.revents & POLLIN) {
        //std::vector<char> packet;
        // receive_from_server();
        // if (receive_from_server(packet)) {
        //     packet_queue.push_back({0, packet});
        // }
        while (1) { 
            bool condition = receive_from_server();

            if (!condition) {
                // handle disconnect
                break;
            } else if (c_state.reading_length && c_state.received_so_far == 0) {
                break;
            }
        }
    }
}


bool Network::send_packet(int sock, const std::vector<char>& p) {
    // if (client_sock < 0 ) return false;

    int total_sent = 0;
    uint32_t length = p.size();
    uint32_t net_length = htonl(p.size());
    int total_size = 4 + length;

    std::vector<char> packet;
    packet.reserve(4 + length);

    // Add prefix
    packet.insert(packet.end(), (char*)&net_length, (char*)&net_length + 4);

    // Add payload
    packet.insert(packet.end(), p.begin(), p.end());

    // // send payload length first
    // int n = send(client_sock, &net_length, sizeof(net_length), 0);

    // if (n < 0) return false;

    while (total_sent < total_size) {
        int n = send(sock, packet.data() + total_sent, total_size - total_sent, 0);
        // int n = send(client_sock, payload.data() + total_sent, + length - total_sent, 0);

        if (n > 0) {
            total_sent += n;
        } else if (n < 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                // couldn't send, re-try
                break;
            } else {
                return false;
            }
        }
    }

    return true;
}

bool Network::send_to_server(const std::vector<char>& p) {
    return send_packet(client_sock, p);
}

bool Network::send_to_client(int index, const std::vector<char>& p) {
    return send_packet(cpoll[index].fd, p);
}

bool Network::receive_from_client(int index) {
    PacketState& temp = states[index];
    pollfd& tpoll = cpoll[index];

    // get size of data being sent from client
    if (temp.reading_length) {
        int n = recv(tpoll.fd, temp.length_buffer + temp.received_so_far, 4 - temp.received_so_far, 0);

        if (n > 0) {
            temp.received_so_far += n;

            if (temp.received_so_far == 4) {
                temp.reading_length = false;
                temp.received_so_far = 0;

                uint32_t net_len;
                memcpy(&net_len, temp.length_buffer, 4);
                uint32_t host_len = ntohl(net_len);

                temp.expected_size = host_len;
                temp.payload.resize(host_len);
            }

            return true;
        } 
        
        if (n == 0) {
            // disconnect
            return false;
        } 
        
        if (n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) {
            return true;
        } 
        
        return false;
    } 

    if (!temp.reading_length){
        // handle receiving payload
        int n = recv(tpoll.fd, temp.payload.data() + temp.received_so_far, temp.expected_size - temp.received_so_far, 0);

        if (n > 0) {
            temp.received_so_far += n;

            if (temp.received_so_far == temp.expected_size) {
                // all data received
                // implement process data function
                // temporary test here:
                // for (char c : temp.payload) {
                //     std::cout << c;
                // }

                // std::cout << "\nReceived from client: "
                //  << std::string(temp.payload.begin(),
                //     temp.payload.end()) << "\n";

                Message pkt;
                pkt.cmd = (NetCommand)temp.payload[0];
                pkt.body.assign(temp.payload.begin() + 1, temp.payload.end());
                pkt.connection_id = index;

                packet_queue.push_back(std::move(pkt));

                // reset packet state
                temp.reading_length = true;
                temp.expected_size = 0;
                temp.received_so_far = 0;
                temp.payload.clear();
            }

            return true;
        } 
        
        if (n == 0) {
            // disconnect
            return false;
        } 
        
        if (n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) {
            return true;
        } 

        return false;

    }

    return true;
}

bool Network::receive_from_server() {
    // PacketState& temp = states[index];
    // pollfd& tpoll = cpoll[index];

    // get size of data being sent from server
    if (c_state.reading_length) {
        int n = recv(c_poll.fd, c_state.length_buffer + c_state.received_so_far, 4 - c_state.received_so_far, 0);

        if (n > 0) {
            c_state.received_so_far += n;

            if (c_state.received_so_far == 4) {
                c_state.reading_length = false;
                c_state.received_so_far = 0;

                uint32_t net_len;
                memcpy(&net_len, c_state.length_buffer, 4);
                uint32_t host_len = ntohl(net_len);

                c_state.expected_size = host_len;
                c_state.payload.resize(host_len);
            } 

            return true;
        } 
        
        if (n == 0) {
            // disconnect
            return false;
        } 
        
        if (n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK))
            return true;
            
        return false;

    } 

    if (!c_state.reading_length) {
        // handle receiving payload
        int n = recv(c_poll.fd, c_state.payload.data() + c_state.received_so_far, c_state.expected_size - c_state.received_so_far, 0);

        if (n > 0) {
            c_state.received_so_far += n;

            if (c_state.received_so_far == c_state.expected_size) {
                // all data received

                 std::cout << "\nReceived from server: "
                 << std::string(c_state.payload.begin(),
                    c_state.payload.end()) << "\n";

                Message pkt;
                pkt.cmd = (NetCommand)c_state.payload[0];
                pkt.body.assign(c_state.payload.begin() + 1, c_state.payload.end());

                packet_queue.push_back(std::move(pkt));

                // reset packet state
                c_state.reading_length = true;
                c_state.expected_size = 0;
                c_state.received_so_far = 0;
                c_state.payload.clear();
            }

            return true;
        } 
        
        if (n == 0) {
            // disconnect
            return false;
        } 
        
        if (n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK))
            return true;

        return false;
    }

    return true;
}

bool Network::get_next_packet(Message& out) {
        if (packet_queue.empty()) {
            return false;
        }

        out = std::move(packet_queue.front());
        packet_queue.pop_front();

        return true;
}