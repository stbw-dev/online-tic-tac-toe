#ifndef NETWORKCLIENT_H
#define NETWORKCLIENT_H
#include "NetworkBase.h"

class NetworkClient : public NetworkBase {
    private:
    int client_sock; // socket used by client

    PacketState c_state;
    pollfd c_poll;

    public:
    NetworkClient();
    ~NetworkClient();

    bool connect_to(const char* addr, const char* port);
    void polling();
    bool receive();

    // NETWORK PROTOCOLS PER SPEC:
    bool register_user(const std::string& name);
    bool unregister_user();
    bool list_games();
    bool create_game();
    bool join_game(int lobby_id);
    bool exit_game(int lobby_id);
    bool send_input(int row, int col);

    bool get_event(GameEvent& ev);
};

#endif