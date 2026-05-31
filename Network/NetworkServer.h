#ifndef NETWORKSERVER_H
#define NETWORKSERVER_H
#include "NetworkBase.h"

class NetworkServer : public NetworkBase {
    private:
    int listen_sock; // socket used by server for listening (name either: listen_sock, or server_sock)

    int current_connections; // number of currently connected clients
    int max_connections;

    pollfd lpoll;  // listening poll
    pollfd* cpoll; // holds/manages sockets of currently connected clients (SERVER ONLY)
    PacketState* states;  // the packet "state" of each connection

    public:
    NetworkServer();
    ~NetworkServer();

    bool init_server(const int& port, const int& connections);
    void polling();
    bool receive(int index);

    bool send(int index, const std::vector<char>& payload);
    // or bypass wrapper: bool Network::send_to_client(int sock, const std::vector<char>& p)

    // bool send_register(const std::string& name);
    // bool send_unregister();
    bool send_lobby_list(const int& index, const std::vector<Lobby>& lobbies);
    bool send_create_game(const int& index, const int& lobby_id, const PlayerSymbol& ps);
    bool send_join_game(const int& index, const int& lobby_id);
    // bool send_start_game(const int& index, const Lobby& l);
    bool send_start_game(int p1_index, int p2_index, const GameState& game);
    bool send_game_update(int p1_index, int p2_index, const GameState& game);
    bool send_game_state(int p1_index, int p2_index, const GameState& game, NetCommand cmd);
    // bool send_exit_game(int lobby_id);

    bool get_event(ServerEvent& ev);
};

#endif