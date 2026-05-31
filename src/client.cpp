#include "raylib.h"
#include "ui.h"
#include "NetworkClient.h"
#include "Protocol.h"
#include "Encoding.h" // remove later

void handle_event(GameEvent &e, UIState& u, BoardState& board);
void handle_ui(NetworkClient& c, UIEvent & ev);

std::vector<Lobby> lobbies; // set to 0 on intialization
UIState ui_state = UIState::MAIN_MENU;
PlayerSymbol clientSymbol;
GameEvent gev;

int main() {
    InitWindow(800, 600, "Tic Tac Toe UI");
    SetTargetFPS(60);

    BoardState board = { 0 }; // all empty cells

    NetworkClient cl;
    cl.connect_to("10.158.82.35", "2091");

    while (!WindowShouldClose()) {
        // Handle client click
        UIEvent ui_ev = UI::ProcessClick(ui_state, board, clientSymbol);
        
        handle_ui(cl, ui_ev);

        // Run polling function
        cl.polling();

        while (cl.get_event(gev)) {
            handle_event(gev, ui_state, board);
        }

        // Draw UI
        BeginDrawing();
        ClearBackground(RAYWHITE);

        UI::Draw(ui_state, lobbies, board, clientSymbol);
        EndDrawing();
    }
}

void handle_event(GameEvent &e, UIState& u, BoardState& board) {
    switch (e.type) {
        
        case EventType::LobbyList:
        u = UIState::LOBBY_BROWSER;
        lobbies = e.lobby_list;
        break;

        case EventType::GameCreated:
        case EventType::JoinAccepted:
        u = UIState::IN_LOBBY;
        clientSymbol = e.join.mySymbol;
        break;

        case EventType::GameStart:
        u = UIState::IN_GAME;
        board = e.start.board;
        board.current_player_turn = e.start.currentTurn;
        break;

        case EventType::GameUpdate:
        board = e.update.board;
        board.current_player_turn = e.update.currentTurn;
        break;
    }
}

void handle_ui(NetworkClient& c, UIEvent & ev) {
    switch (ev.action) {
        case UIEvent::Type::LIST:
        c.list_games();
        break;

        case UIEvent::Type::CREATE:
        c.create_game();
        break;

        case UIEvent::Type::JOIN:
        c.join_game(ev.lobby_id);
        break;

        case UIEvent::Type::MOVE:
        c.send_input(ev.row, ev.col);
        break;

        default:
        break;
    }
}