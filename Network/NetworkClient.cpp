#include "NetworkClient.h"

NetworkClient::NetworkClient() {
    // constructor, initialization
    client_sock = -1;
    c_poll = {};
    c_state = {};
}

NetworkClient::~NetworkClient() {
    // destructor
    if (client_sock != -1)
        close(client_sock);
}

bool NetworkClient::connect_to(const char* addr, const char* port) {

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

    freeaddrinfo(t);

    c_poll.fd = client_sock;
    c_poll.events = POLLIN; 
    c_poll.revents = 0;

    return true;
}

void NetworkClient::polling() {
    poll(&c_poll, 1, 0);

    if (c_poll.revents & POLLIN) {
        while (1) { 
            bool condition = receive();

            if (!condition) {
                // handle disconnect
                break;
            } else if (c_state.reading_length && c_state.received_so_far == 0) {
                break;
            }
        }
    }
}

bool NetworkClient::receive() {
    return receive_packet(c_poll.fd, c_state, -1);
}

bool NetworkClient::register_user(const std::string& name) {
    // placeholder
    return true;
}

bool NetworkClient::unregister_user() {
    // placeholder
    return true;
}

bool NetworkClient::list_games() {
    // request list of available games/lobbies/rooms
    // for now return an empty vector, no need to process data
    // for a list request
    Message m;
    m.cmd = NetCommand::LIST_GAMES;
    m.body = encode_list_request();

    return send_packet(client_sock, process_pkt(m));
}

bool NetworkClient::create_game() {
    Message m;
    m.cmd = NetCommand::CREATE_GAME;
    m.body = encode_create_lobby();
    
    return send_packet(client_sock, process_pkt(m));
}

bool NetworkClient::join_game(int lobby_id) {
    Message m;
    m.cmd = NetCommand::JOIN_GAME;
    m.body = encode_join(lobby_id);

    return send_packet(client_sock, process_pkt(m));
}

bool NetworkClient::exit_game(int lobby_id) {
    // placeholder
    return true;
}

bool NetworkClient::send_input(int row, int col) {
    Message m;
    m.cmd = NetCommand::PLAYER_INPUT;
    m.body = encode_player_input(row, col);
    
    return send_packet(client_sock, process_pkt(m));
}

bool NetworkClient::get_event(GameEvent& ev) {
    Message m;

    if (!get_next_packet(m))
        return false;
    
    switch (m.cmd) {

        case NetCommand::GAME_LIST:
        ev.type = EventType::LobbyList;
        ev.lobby_list = decode_lobby_list(m.body);
        break;

        case NetCommand::GAME_CREATED:
        ev.type = EventType::GameCreated;
        decode_lobby_info(m.body, ev.join.lobby_id, ev.join.mySymbol);
        break;

        case NetCommand::JOIN_OK:
        ev.type = EventType::JoinAccepted;
        decode_lobby_info(m.body, ev.join.lobby_id, ev.join.mySymbol);
        break;

        case NetCommand::START_GAME:
        ev.type = EventType::GameStart;
        decode_board(m.body, ev.start.board, ev.start.currentTurn);
        break;

        case NetCommand::GAME_UPDATE:
        ev.type = EventType::GameUpdate;
        decode_board(m.body, ev.update.board, ev.update.currentTurn);
        break;
        
        case NetCommand::ERROR_MSG:
        ev.type = EventType::ErrorMessage;
        ev.error_msg = std::string(m.body.begin(), m.body.end());
        break;

        default:
        ev.type = EventType::None;
        break;
    }

    return true;
}