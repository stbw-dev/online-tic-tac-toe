#ifndef ENCODING_H
#define ENCODING_H
#include <vector>
#include <string>
#include <iostream> // temp
// #include "NetworkManager.h"
#include "Protocol.h"

std::vector<char> process_pkt(Message& o);

std::vector<char> encode_player_input(int row, int col);
bool decode_player_input(const std::vector<char>& dat, int& row, int& col);

std::vector<char> encode_list_request();

std::vector<char> encode_lobby_list(const std::vector<Lobby>& lobbies);
std::vector<Lobby> decode_lobby_list(const std::vector<char>& dat);


std::vector<char> encode_create_lobby();
std::vector<char> encode_lobby_info(const int& id, const PlayerSymbol& p);
void decode_lobby_info(const std::vector<char>& data, int& id, PlayerSymbol& p);

std::vector<char> encode_join(const int & lobby_id);
int decode_join(const std::vector<char>& data);


void decode_board(const std::vector<char>& p, BoardState& b, PlayerSymbol& c);


std::vector<char> encode_board(const GameState& st);
void decode_board(const std::vector<char>& p, GameState& out);


#endif