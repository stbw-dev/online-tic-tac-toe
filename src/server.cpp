#include "raylib.h"
#include "ui.h"
#include "NetworkServer.h"
#include "Protocol.h"
#include <unordered_map>
#include <cstring>

std::unordered_map<int, Lobby> lobbies; // will hold all lobbies managed by server
std::unordered_map<int, int> playerInLobby; // maps specific clients to their respective lobby
void process_event(NetworkServer& sv, const ServerEvent& ev);
int lobby_count;

int main() {
    NetworkServer sv;

    sv.init_server(2091, 2);

    lobby_count = 0;

    while (1) {
        sv.polling();

        ServerEvent ev;
        while (sv.get_event(ev)) {

            process_event(sv, ev);
        }
    }
}

void process_event(NetworkServer& sv, const ServerEvent& ev)
{
    switch (ev.type)
    {
        // Request from client to list avaialble games
        case ServerEventType::ListGames:
        {
            std::vector<Lobby> lobby_list;
            lobby_list.reserve(lobbies.size());

            for (auto& p : lobbies)
                lobby_list.push_back(p.second);

            sv.send_lobby_list(ev.connection_id, lobby_list);
        }
        break;

        // Request from client to create a game
        case ServerEventType::CreateGame:
        {
            if (playerInLobby.count(ev.connection_id)) {
                // Already in a lobby — ignore
                break;
            }

            Lobby newLobby;
            newLobby.id = lobby_count++;
            newLobby.player1 = ev.connection_id;
            newLobby.player2 = -1;
            newLobby.player_count = 1;

            // Initialize game state
            std::memset(newLobby.game.board, 0, sizeof(newLobby.game.board));
            newLobby.game.current_player_turn   = ev.connection_id;
            newLobby.game.current_player_symbol = PlayerSymbol::X;

            // Store new lobby
            lobbies[newLobby.id] = newLobby;
            playerInLobby[ev.connection_id] = newLobby.id;

            // Tell the client the lobby is created
            sv.send_create_game(ev.connection_id, newLobby.id, PlayerSymbol::X);
        }
        break;

        // Request from client to join a game
        case ServerEventType::JoinGame:
        {
            int lobby_id = ev.lobby_id;

            if (!lobbies.count(lobby_id))
                break; // invalid lobby

            Lobby& lob = lobbies[lobby_id];

            if (lob.player_count == 2)
                break; // already full

            // Register player2
            lob.player2 = ev.connection_id;
            lob.player_count = 2;
            playerInLobby[ev.connection_id] = lobby_id;

            // Tell joining client they joined successfully
            // sv.send_join_game(ev.connection_id, lobby_id, PlayerSymbol::O);
            sv.send_join_game(ev.connection_id, lobby_id);

            // Send START_GAME to **both** players
            sv.send_start_game(lob.player1, lob.player2, lob.game);
            // sv.send_board_state(lob.player2, NetCommand::START_GAME, lob.game);
        }
        break;

        // Player input from a client
        case ServerEventType::PlayerMove:
        {
            int player = ev.connection_id;

            if (!playerInLobby.count(player))
                break;

            Lobby& lob = lobbies[playerInLobby[player]];
            GameState& game = lob.game;

            // Verify if client's turn
            if (player != game.current_player_turn)
                break;

            // Must be a valid empty cell
            if (ev.row < 0 || ev.row >= 3 || ev.col < 0 || ev.col >= 3)
                break;

            if (game.board[ev.row][ev.col] != 0)
                break;

            // Apply move: fill cell with X (1) or O (2)
            game.board[ev.row][ev.col] = (int)game.current_player_symbol;

            // Swap turn/symbol
            if (game.current_player_turn == lob.player1) {
                game.current_player_turn = lob.player2;
                game.current_player_symbol = PlayerSymbol::O;
            } else {
                game.current_player_turn = lob.player1;
                game.current_player_symbol = PlayerSymbol::X;
            }

            // Broadcast update to both players
            sv.send_game_update(lob.player1, lob.player2, game);
            // sv.send_board_state(lob.player2, NetCommand::GAME_UPDATE, game);
        }
        break;

        // Default / unknkown command
        default:
            break;
    }
}