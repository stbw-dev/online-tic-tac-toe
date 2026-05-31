#ifndef LOBBY_H
#define LOBBY_H
#include <cstdint>

struct LobbyInfo {
    int id; // lobby id
    uint8_t player_count; // 1 or 2
};


#endif