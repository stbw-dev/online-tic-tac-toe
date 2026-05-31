#include "NetworkServer.h"

NetworkServer::NetworkServer() {
    // initialize
    lpoll = {};
    cpoll = nullptr;
    states = nullptr;

    current_connections = 0;
    max_connections = 0;

    listen_sock = -1;
}

NetworkServer::~NetworkServer() {

    if (cpoll) {
        for (int i = 0; i < current_connections; i++) {
            close(cpoll[i].fd);
        }

        std::cout << "DELETING CPOLL!\n"; // remove
        delete[] cpoll;
    }

    if (states != nullptr) {
        delete[] states;
    }

    close(lpoll.fd);
}

bool NetworkServer::init_server(const int& port, const int& num_con) {
    
    if (num_con <= 0) { // must be greater than 0
        return false;
    }

    max_connections = num_con;
    cpoll = new pollfd[num_con];
    states = new PacketState[num_con];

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

void NetworkServer::polling() {
    // accept incoming connections

    // lpoll.revents = 0; // clear before calling poll() to ensure old data is not processed

    poll(&lpoll, 1, 50);

    // std::cout << "CHECKING CONNECTIONS!\n"; // debugging, remove
    if (lpoll.revents & POLLIN) {
        std::cout << "CHECK 2!\n"; // debugging, remove
        if (current_connections < max_connections) {
            sockaddr_in newSockAddr;
            socklen_t newSockAddrSize = sizeof(newSockAddr);
            
            int newSock = accept(listen_sock, (sockaddr*)&newSockAddr, &newSockAddrSize);
            
            std::cout << "CHECK 3!\n"; // debugging, remove
            if (newSock >= 0) {
                // set the socket for each incoming connection, so that it doesn't block when
                // we need to receive
                fcntl(newSock, F_SETFL, O_NONBLOCK);
                // connected_socks[current_connections] = newSock;
                cpoll[current_connections].revents = 0;
                cpoll[current_connections].fd = newSock;
                cpoll[current_connections].events = POLLIN;
                current_connections++;
                
                // debugging only, remove!
                std::cout << "CLIENT CONNECTED SUCCESSFULLY!\n";
            }
            std::cout << "CHECK 4!\n"; // debugging, remove
        }
    }

    // receiving incoming packets
    poll(cpoll, current_connections, 200);

    for (int i = 0; i < current_connections; i++) {
        if (cpoll[i].revents & POLLIN) {
            std::cout << "CHECKING FOR DATA!\n"; // debugging, remove
            // receive
            while (1) { 
                bool condition = receive(i);

                if (!condition) {
                    // client disconnected or error occured
                    // handle disconnect here
                    close(cpoll[i].fd);

                    // move the last client into this slot
                    cpoll[i] = cpoll[current_connections - 1];
                    states[i] = states[current_connections - 1];

                    current_connections--;

                    if (i > 0)
                        i--;  // to re-check the moved entry
                    // break;
                    continue;
                } else if (states[i].reading_length && states[i].received_so_far == 0) {
                    // if completed and no more bytes, break
                    break;
                }
            }
        }
    }
}

bool NetworkServer::send(int index, const std::vector<char>& payload) {
    return send_packet(cpoll[index].fd, payload);
}

bool NetworkServer::receive(int index) {
    return receive_packet(cpoll[index].fd, states[index], index);
}

bool NetworkServer::send_register(const std::string& name) {
    // temporary placeholder
    return true;
}

bool NetworkServer::send_unregister() {
    // temporary placeholder
    return true;
}

bool NetworkServer::send_lobby_list(const int& index, const std::vector<Lobby>& lobbies) {
    Message m;
    m.cmd = NetCommand::GAME_LIST;
    m.body = encode_lobby_list(lobbies);

    return send(index, process_pkt(m));
}

bool NetworkServer::send_create_game(const int& index, const int& lobby_id, const PlayerSymbol& ps) {
    Message m;
    m.cmd = NetCommand::GAME_CREATED;
    m.body = encode_lobby_info(lobby_id, ps);

    return send(index, process_pkt(m));
}

bool NetworkServer::send_join_game(const int& index, const int& lobby_id) {
    Message m;
    m.cmd = NetCommand::JOIN_OK;
    m.body = encode_lobby_info(lobby_id, PlayerSymbol::O);

    return send(index, process_pkt(m));
}

bool NetworkServer::send_game_state(int p1_index, int p2_index, const GameState& game, NetCommand cmd) {
    Message m;
    m.cmd = cmd;
    m.body = encode_board(game);

    bool ok1 = send(p1_index, process_pkt(m));
    bool ok2 = send(p2_index, process_pkt(m));
    return ok1 && ok2;
}

bool NetworkServer::send_start_game(int p1_index, int p2_index, const GameState& game) {
    return send_game_state(p1_index, p2_index, game, NetCommand::START_GAME);
}

bool NetworkServer::send_game_update(int p1_index, int p2_index, const GameState& game) {
    return send_game_state(p1_index, p2_index, game, NetCommand::GAME_UPDATE);
}

bool NetworkServer::get_event(ServerEvent& ev) {
    Message m;
    if (!get_next_packet(m)) return false;

    ev.connection_id = m.connection_id;

    switch (m.cmd) {

        case NetCommand::LIST_GAMES:
            ev.type = ServerEventType::ListGames;
            break;

        case NetCommand::CREATE_GAME:
            ev.type = ServerEventType::CreateGame;
            break;

        case NetCommand::JOIN_GAME:
            ev.type = ServerEventType::JoinGame;
            ev.lobby_id = decode_join(m.body);
            break;

        case NetCommand::PLAYER_INPUT:
            ev.type = ServerEventType::PlayerMove;
            decode_player_input(m.body, ev.row, ev.col);
            break;

        default:
            ev.type = ServerEventType::Invalid;
            break;
    }

    return true;
}

bool NetworkServer::send_exit_game(int lobby_id) {
    // placeholder

    return true;
}