#include "FourInARow_Game.h"
#include <cctype>
#include <iostream>
#include <limits>

using namespace std;


FourInARow_Board::FourInARow_Board() : bgf::Board<char>(6, 7, ' ') {}

bool FourInARow_Board::update_board(const bgf::Move<char>& move) {
    int col = move.get_y();
    char mark = toupper(move.get_symbol());

    if (col < 0 || col >= columns) {
        return false;
    }

    if (board[0][col] != blank_symbol) {
        return false;
    }

    for (int row = rows - 1; row >= 0; row--) {
        if (board[row][col] == blank_symbol) {
            board[row][col] = mark;
            n_moves++;
            return true;
        }
    }

    return false;
}

bool FourInARow_Board::checkDirection(int row, int col, int dRow, int dCol, char symbol) const {
    int count = 1;

    for (int i = 1; i < 4; i++) {
        int newRow = row + i * dRow;
        int newCol = col + i * dCol;
        if (newRow < 0 || newRow >= rows || newCol < 0 || newCol >= columns) break;
        if (board[newRow][newCol] != symbol) break;
        count++;
    }

    for (int i = 1; i < 4; i++) {
        int newRow = row - i * dRow;
        int newCol = col - i * dCol;
        if (newRow < 0 || newRow >= rows || newCol < 0 || newCol >= columns) break;
        if (board[newRow][newCol] != symbol) break;
        count++;
    }

    return count >= 4;
}

bool FourInARow_Board::is_win(const bgf::Player<char>& player) const {
    char sym = player.get_symbol();

    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < columns; j++) {
            if (board[i][j] == sym) {
                if (checkDirection(i, j, 0, 1, sym) ||
                    checkDirection(i, j, 1, 0, sym) ||
                    checkDirection(i, j, 1, 1, sym) ||
                    checkDirection(i, j, 1, -1, sym)) {
                    return true;
                }
            }
        }
    }
    return false;
}

bool FourInARow_Board::is_draw(const bgf::Player<char>& player) const {
    return (n_moves == rows * columns && !is_win(player));
}

bool FourInARow_Board::game_is_over(const bgf::Player<char>& player) const {
    return is_win(player) || is_draw(player);
}

vector<bgf::Move<char>> FourInARow_Board::get_valid_moves(char symbol) const {
    vector<bgf::Move<char>> moves;
    for (int col = 0; col < columns; col++) {
        if (board[0][col] == blank_symbol) {
            moves.push_back(bgf::Move<char>(0, col, symbol));
        }
    }
    return moves;
}


FourInARow_UI::FourInARow_UI() : bgf::ConsoleUI<char>(3) {}

array<shared_ptr<bgf::Player<char>>, 2> FourInARow_UI::setup_players() {
    array<shared_ptr<bgf::Player<char>>, 2> players;
    string labels[2] = { "Player X", "Player O" };
    char symbols[2] = { 'X', 'O' };

    for (int i = 0; i < 2; i++) {
        string name = prompt_player_name(labels[i]);
        int choice = 0;

        while (true) {
            cout << "Choose " << labels[i] << " type:\n"
                << "1. Human\n"
                << "2. Computer\n"
                << "Enter choice (1-2): ";
            if (cin >> choice && (choice == 1 || choice == 2)) {
                break;
            }
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "Invalid choice. Try again.\n";
        }

        if (choice == 2) {
            players[i] = make_shared<bgf::RandomPlayer<char>>(name, symbols[i]);
        }
        else {
            players[i] = make_shared<bgf::Player<char>>(name, symbols[i], bgf::PlayerType::HUMAN);
        }
    }

    return players;
}

optional<bgf::Move<char>> FourInARow_UI::get_human_move(const bgf::Player<char>& player) {
    int col;
    cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), please enter column (0 to 6): ";

    while (!(cin >> col)) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid input. Please enter column (0 to 6): ";
    }

    return bgf::Move<char>(0, col, player.get_symbol());
}