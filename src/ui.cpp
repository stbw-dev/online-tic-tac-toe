#include "ui.h"

// Board
const int BOARD_SIZE = 300;
const int CELL_SIZE = BOARD_SIZE / 3;
const int BOARD_X_AXIS = 250;
const int BOARD_Y_AXIS = 150;

// Buttons
static Rectangle btnPlay   = {20, 20, 175, 40};
static Rectangle btnQuit = {20, 70, 175, 40};
static Rectangle btnCreate;
static Rectangle btnRefresh;
static std::vector<JoinButton> btnsJoin;

void UI::Draw(UIState state, const std::vector<Lobby>& lobbies, const BoardState& board, const PlayerSymbol& ps) {
    switch (state) {
        case UIState::MAIN_MENU:
        DrawMainMenu();
        // draw menu
        break;
        case UIState::LOBBY_BROWSER:
        // draw lobby list
        DrawLobbyBrowser(lobbies);
        break;
        case UIState::IN_LOBBY:
        // draw lobby waiting room
        DrawText("Waiting for another player to join...", 200, 200, 20, BLACK);
        break;
        case UIState::IN_GAME:
        DrawBoard(board, ps);
        // draw board
        break;
    }
}

void UI::DrawBoard(const BoardState& board, const PlayerSymbol& ps) {
    // Grid lines
    for (int i = 1; i < 3 ; i++) {
        DrawLine(BOARD_X_AXIS + i * CELL_SIZE, BOARD_Y_AXIS, BOARD_X_AXIS + i * CELL_SIZE, BOARD_Y_AXIS + BOARD_SIZE, BLACK);
        DrawLine(BOARD_X_AXIS, BOARD_Y_AXIS + i * CELL_SIZE, BOARD_X_AXIS + BOARD_SIZE, BOARD_Y_AXIS + i * CELL_SIZE, BLACK);
    }

    // Drawing X/O
    for (int row = 0; row < 3; row++) {
        for (int col = 0; col < 3; col++) {
            int val = board.cells[row][col];
            int cx = BOARD_X_AXIS + col * CELL_SIZE;
            int cy = BOARD_Y_AXIS + row * CELL_SIZE;

            if (val == 1) {
                DrawLine(cx + 20, cy + 20, cx + CELL_SIZE - 20, cy + CELL_SIZE - 20, RED);
                DrawLine(cx + CELL_SIZE - 20, cy + 20, cx + 20, cy + CELL_SIZE - 20, RED);
            }
            else if (val == 2) {
                DrawCircle(cx + CELL_SIZE / 2, cy + CELL_SIZE / 2, CELL_SIZE / 2 - 20, BLUE);
            }
        }
    }

    if (board.current_player_turn == ps)
        DrawText("Your turn", 20, 20, 20, GREEN);
    else
        DrawText("Opponent's turn", 20, 20, 20, RED);
}

void UI::DrawMainMenu() {
    DrawRectangleRec(btnPlay, LIGHTGRAY);
    DrawText("Play Online", btnPlay.x+20, btnPlay.y+15, 20, BLACK);

    DrawRectangleRec(btnQuit, LIGHTGRAY);
    DrawText("Quit", btnQuit.x+20, btnQuit.y + 15, 20, BLACK);
}

void UI::DrawLobbyBrowser(const std::vector<Lobby> &lobbies) {
    float y = 100;

    if (lobbies.empty()) {
        DrawText("No games available", 200, 200, 20, BLACK);
    } else {
        // for each lobby
        // draw lobby info
        // join button

        btnsJoin.clear();

        for (const Lobby& t_lob : lobbies) {
            DrawText(TextFormat("Lobby %d (%d/2)", t_lob.id, t_lob.player_count), 60, y + 10, 20, BLACK);

            // JOIN button
            Rectangle joinBtn = { 300, y, 100, 40 };
            DrawRectangleRec(joinBtn, LIGHTGRAY);
            DrawText("Join", joinBtn.x + 20, joinBtn.y + 10, 20, BLACK);

            // btnsJoin.push_back(joinBtn);
            btnsJoin.push_back({ joinBtn, t_lob.id });
            y += 60;
        }
    }

    // Create/display lobby button
    btnCreate = { 60, y + 350, 200, 50 };
    DrawRectangleRec(btnCreate, LIGHTGRAY);
    DrawText("Create Lobby", btnCreate.x + 10, btnCreate.y + 15, 20, BLACK);

    // Create/display refresh button
    btnRefresh = { 60, y + 425, 200, 50 };
    DrawRectangleRec(btnRefresh, LIGHTGRAY);
    DrawText("Refresh", btnRefresh.x + 10, btnRefresh.y + 15, 20, BLACK);
}


UIEvent UI::ProcessClick(const UIState &state, const BoardState& bd, const PlayerSymbol& ps) {
    UIEvent ev;

    switch (state) {
        case UIState::MAIN_MENU:
        ev = process_main_menu();
        break;

        case UIState::LOBBY_BROWSER:
        ev = process_lobby_browser();
        break;

        case UIState::IN_LOBBY:
        // placeholder
        break;

        case UIState::IN_GAME:
        ev = process_player_move(bd, ps);
        break;
    }

    return ev;
}

UIEvent UI::process_main_menu() {
    UIEvent ev;
    ev.action = UIEvent::Type::NONE;

    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
        Vector2 mousePos = GetMousePosition();

        if (CheckCollisionPointRec(mousePos, btnPlay))
            ev.action = UIEvent::Type::LIST;

        if (CheckCollisionPointRec(mousePos, btnQuit)) {
            CloseWindow();
            exit(0);
        }
    }

    return ev;
}

UIEvent UI::process_lobby_browser() {
    UIEvent ev;
    ev.action = UIEvent::Type::NONE;

    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
        Vector2 mousePos = GetMousePosition();

        for (JoinButton p : btnsJoin) {
            if (CheckCollisionPointRec(mousePos, p.rect)) {
            ev.action = UIEvent::Type::JOIN;
            ev.lobby_id = p.lobby_id;
            }
        }

        if (CheckCollisionPointRec(mousePos, btnCreate))
            ev.action = UIEvent::Type::CREATE;

        if (CheckCollisionPointRec(mousePos, btnRefresh))
            ev.action = UIEvent::Type::LIST;
    }

    return ev;
}

UIEvent UI::process_player_move(const BoardState& bd, const PlayerSymbol& ps) {
    UIEvent ev;
    ev.action = UIEvent::Type::NONE;

    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
        // click.cmd = NetCommand::ERROR_MSG;
        // return click;
        
        // Get mouse position
        Vector2 mousePos = GetMousePosition();

        // Is click inside board?
        if ((mousePos.x >= BOARD_X_AXIS && mousePos.x < BOARD_X_AXIS + BOARD_SIZE) && 
            (mousePos.y >= BOARD_Y_AXIS && mousePos.y < BOARD_Y_AXIS + BOARD_SIZE)) {
            
            int cellX = (mousePos.x - BOARD_X_AXIS) / CELL_SIZE;
            int cellY = (mousePos.y - BOARD_Y_AXIS) / CELL_SIZE;

            // prevent user from flooding server with requests if it is not the clients turn
            // or if the cell is already occupied
            if ((bd.current_player_turn != ps) || bd.cells[cellY][cellX] != 0) {
                return ev;
            }

            // Message click;
            ev.action = UIEvent::Type::MOVE;
            ev.row = cellY;
            ev.col = cellX;
        }

        // Place holder for quit button
    }

    return ev;
}