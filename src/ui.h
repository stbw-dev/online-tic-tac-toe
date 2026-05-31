#ifndef UI_H
#define UI_H
#include "raylib.h"
// #include "NetworkManager.h"
#include "Encoding.h"
#include "Protocol.h"

enum class UIState {
    MAIN_MENU,
    LOBBY_BROWSER,
    IN_LOBBY,   // when a client is in lobby and game has not started
    IN_GAME
};

struct JoinButton {
    Rectangle rect;
    int lobby_id;
};

class UI {
    public:
    static void Draw(UIState state, const std::vector<Lobby>& lobbies, const BoardState& board, const PlayerSymbol& ps);

    static void DrawBoard(const BoardState& board, const PlayerSymbol& ps);
    static void DrawMainMenu();
    static void DrawLobbyBrowser(const std::vector<Lobby> &lobbies);
    // static int ProcessBoardClick(const BoardState& board);

    static UIEvent ProcessClick(const UIState &state, const BoardState& bd, const PlayerSymbol& ps);

    private:
    static UIEvent process_main_menu();
    static UIEvent process_lobby_browser();
    static UIEvent process_player_move(const BoardState& bd, const PlayerSymbol& ps);
};

#endif