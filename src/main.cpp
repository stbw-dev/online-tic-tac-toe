#include "raylib.h"
#include "ui.h"
#include <iostream>

int main() {
    InitWindow(800, 600, "Tic Tac Toe UI");
    SetTargetFPS(60);

    BoardState board = { 0 }; // all empty cells

    while (!WindowShouldClose()) {
        // Handle board click
        int clicked = UI::ProcessBoardClick(board);
        if (clicked != -1) {
            int y = clicked / 3;
            int x = clicked % 3;

            if (board.cells[y][x] == 0) {
                board.cells[y][x] = 1; // place X for now
                std::cout << "Clicked cell: " << clicked << std::endl;
            }
        }

        // Draw UI
        BeginDrawing();
        ClearBackground(RAYWHITE);

        UI::DrawButtons();
        UI::DrawBoard(board);

        EndDrawing();
    }

    CloseWindow();
    return 0;
}