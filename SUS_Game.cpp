#include "SUS_Game.h"
#include <cctype>
#include <iomanip>
#include <iostream>
#include <limits>

using namespace std;


SUS_Board::SUS_Board() : bgf::Board<char>(3, 3, ' ') {
    player1_score = 0;
    player2_score = 0;
}

int SUS_Board::count_sus_sequences() const {
    int lines[8][6] = {
        {0, 0, 0, 1, 0, 2},
        {1, 0, 1, 1, 1, 2},
        {2, 0, 2, 1, 2, 2},
        {0, 0, 1, 0, 2, 0},
        {0, 1, 1, 1, 2, 1},
        {0, 2, 1, 2, 2, 2},
        {0, 0, 1, 1, 2, 2},
        {0, 2, 1, 1, 2, 0}
    };

    int count = 0;
    for (int k = 0; k < 8; k++) {
        int r1 = lines[k][0];
        int c1 = lines[k][1];
        int r2 = lines[k][2];
        int c2 = lines[k][3];
        int r3 = lines[k][4];
        int c3 = lines[k][5];

        if (board[r1][c1] == 'S' && board[r2][c2] == 'U' && board[r3][c3] == 'S') {
            count++;
        }
    }
    return count;
}

bool SUS_Board::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char symbol = toupper(move.get_symbol());

    if (!in_bounds(x, y) || board[x][y] != ' ') {
        return false;
    }

    int current_player = get_current_player_num();
    if (current_player == 1 && symbol != 'S') {
        return false;
    }
    if (current_player == 2 && symbol != 'U') {
        return false;
    }

    int before = count_sus_sequences();

    board[x][y] = symbol;
    n_moves++;

    int points = count_sus_sequences() - before; 

    if (current_player == 1) {
        player1_score += points;
    }
    else {
        player2_score += points;
    }

    return true;
}

bool SUS_Board::is_win(const bgf::Player<char>& player) const {
    if (n_moves < 9) return false;

    if (player.get_symbol() == 'S' && player1_score > player2_score) return true;
    if (player.get_symbol() == 'U' && player2_score > player1_score) return true;

    return false;
}

bool SUS_Board::is_lose(const bgf::Player<char>& player) const {
    if (n_moves < 9) return false;

    if (player.get_symbol() == 'S' && player1_score < player2_score) return true;
    if (player.get_symbol() == 'U' && player2_score < player1_score) return true;

    return false;
}

bool SUS_Board::is_draw(const bgf::Player<char>& player) const {
    if (n_moves < 9) return false;

    return player1_score == player2_score;
}

bool SUS_Board::game_is_over(const bgf::Player<char>& player) const {
    return n_moves == 9;
}

vector<bgf::Move<char>> SUS_Board::get_valid_moves(char symbol) const {
    vector<bgf::Move<char>> moves;
    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < columns; j++) {
            if (board[i][j] == ' ') {
                moves.push_back(bgf::Move<char>(i, j, symbol));
            }
        }
    }
    return moves;
}

pair<int, int> SUS_Board::get_scores() const {
    return make_pair(player1_score, player2_score);
}

int SUS_Board::get_current_player_num() const {
    if (n_moves % 2 == 0) {
        return 1;
    }
    return 2;
}


SUS_UI::SUS_UI() : bgf::ConsoleUI<char>(3) {
    sus_board_ptr = nullptr;
}

void SUS_UI::set_board(const SUS_Board* board) {
    sus_board_ptr = board;
}

array<shared_ptr<bgf::Player<char>>, 2> SUS_UI::setup_players() {
    array<shared_ptr<bgf::Player<char>>, 2> players;
    string labels[2] = { "Player 1 (S)", "Player 2 (U)" };
    char symbols[2] = { 'S', 'U' };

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

optional<bgf::Move<char>> SUS_UI::get_human_move(const bgf::Player<char>& player) {
    int x, y;

    cout << "\n" << player.get_name() << "'s turn! Your letter is " << player.get_symbol() << "\n";
    cout << "Enter row and column (0-2) - Example: 1 2 : ";

    while (!(cin >> x >> y)) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid input! Enter row (0-2) and col (0-2): ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}

void SUS_UI::display_board_matrix(const vector<vector<char>>& matrix) const {
    if (matrix.empty() || matrix[0].empty()) return;

    if (sus_board_ptr != nullptr) {
        pair<int, int> scores = sus_board_ptr->get_scores();
        int current_player = sus_board_ptr->get_current_player_num();

        cout << "\n--- SUS Score ---\n";
        cout << "Player 1 (S): " << scores.first << "\n";
        cout << "Player 2 (U): " << scores.second << "\n";

        if (sus_board_ptr->get_n_moves() < 9) {
            cout << "Next: Player " << current_player << "\n";
        }
    }

    cout << "\n    ";
    for (int j = 0; j < 3; j++) {
        cout << setw(cell_width + 1) << j;
    }
    cout << "\n   " << string((cell_width + 2) * 3, '-') << "\n";

    for (int i = 0; i < 3; i++) {
        cout << setw(2) << i << " |";
        for (int j = 0; j < 3; j++) {
            char display = matrix[i][j];
            if (display == ' ') {
                display = '.';
            }
            cout << setw(cell_width) << display << " |";
        }
        cout << "\n   " << string((cell_width + 2) * 3, '-') << "\n";
    }
    cout << endl;
}