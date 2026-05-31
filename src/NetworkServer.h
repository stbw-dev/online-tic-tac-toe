#ifndef NETWORKSERVER_H
#define NETWORKSERVER_H
#include "NetworkBase.h"

class NetworkServer : public NetworkBase {
    private:
    int listen_sock; // socket used by server for listening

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

    bool send_register(const std::string& name); // to be implemented later
    bool send_unregister(); // to be implemented later
    bool send_lobby_list(const int& index, const std::vector<Lobby>& lobbies);
    bool send_create_game(const int& index, const int& lobby_id, const PlayerSymbol& ps);
    bool send_join_game(const int& index, const int& lobby_id);
    bool send_start_game(int p1_index, int p2_index, const GameState& game);
    bool send_game_update(int p1_index, int p2_index, const GameState& game);
    bool send_game_state(int p1_index, int p2_index, const GameState& game, NetCommand cmd);
    bool send_exit_game(int lobby_id); // to be implemented later

    bool get_event(ServerEvent& ev);
};

#endif