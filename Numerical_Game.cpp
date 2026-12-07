#include "Numerical_Game.h"
#include <iostream>
#include <limits>

NumericalBoard::NumericalBoard()
    : bgf::Board<int>(3, 3, 0) {
    for (int i = 0; i < 10; i++) {
        used[i] = false;
    }
}

bool NumericalBoard::update_board(const bgf::Move<int>& move) {
    int x = move.get_x();
    int y = move.get_y();
    int num = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != 0) {
        return false;
    }
    if (num < 1 || num > 9 || used[num]) {
        return false;
    }

    board[x][y] = num;
    used[num] = true;
    n_moves++;
    return true;
}

bool NumericalBoard::undo_move(const bgf::Move<int>& move) {
    int x = move.get_x();
    int y = move.get_y();
    int num = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] == 0 || board[x][y] != num) {
        return false;
    }

    board[x][y] = 0;
    used[num] = false;
    n_moves--;
    return true;
}

bool NumericalBoard::is_win(const bgf::Player<int>& player) const {
    for (int i = 0; i < 3; i++) {
        if (board[i][0] != 0 && board[i][1] != 0 && board[i][2] != 0) {
            if (board[i][0] + board[i][1] + board[i][2] == 15) {
                return true;
            }
        }
        if (board[0][i] != 0 && board[1][i] != 0 && board[2][i] != 0) {
            if (board[0][i] + board[1][i] + board[2][i] == 15) {
                return true;
            }
        }
    }

    if (board[0][0] != 0 && board[1][1] != 0 && board[2][2] != 0) {
        if (board[0][0] + board[1][1] + board[2][2] == 15) {
            return true;
        }
    }
    if (board[0][2] != 0 && board[1][1] != 0 && board[2][0] != 0) {
        if (board[0][2] + board[1][1] + board[2][0] == 15) {
            return true;
        }
    }

    return false;
}

bool NumericalBoard::is_draw(const bgf::Player<int>& player) const {
    return n_moves == 9 && !is_win(player);
}

std::unique_ptr<bgf::Board<int>> NumericalBoard::clone() const {
    return std::make_unique<NumericalBoard>(*this);
}

std::vector<bgf::Move<int>> NumericalBoard::get_valid_moves(int symbol) const {
    std::vector<bgf::Move<int>> moves;

    int start = 2;
    if (symbol == 1) {
        start = 1;
    }

    for (int num = start; num <= 9; num += 2) {
        if (used[num]) {
            continue;
        }
        for (int i = 0; i < rows; i++) {
            for (int j = 0; j < columns; j++) {
                if (board[i][j] == 0) {
                    moves.emplace_back(i, j, num);
                }
            }
        }
    }

    return moves;
}

bool NumericalBoard::is_number_used(int num) const {
    if (num < 1 || num > 9) {
        return true;
    }
    return used[num];
}

NumericalConsoleUI::NumericalConsoleUI()
    : bgf::ConsoleUI<int>(3) {
}

std::array<std::shared_ptr<bgf::Player<int>>, 2> NumericalConsoleUI::setup_players() {
    std::array<std::shared_ptr<bgf::Player<int>>, 2> players;

    for (int i = 0; i < 2; i++) {
        std::string label;
        if (i == 0) {
            label = "Player 1 (odd numbers)";
        }
        else {
            label = "Player 2 (even numbers)";
        }

        std::string name = prompt_player_name(label);

        std::cout << "Choose " << label << " type:\n"
            << "1. Human\n"
            << "2. Random Computer\n> ";
        int choice;
        while (!(std::cin >> choice) || (choice != 1 && choice != 2)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Invalid choice. Enter 1 or 2: ";
        }

        int symbol = i + 1;
        if (choice == 2) {
            players[i] = std::make_shared<bgf::RandomPlayer<int>>(name, symbol);
        }
        else {
            players[i] = std::make_shared<bgf::Player<int>>(name, symbol, bgf::PlayerType::HUMAN);
        }
    }

    return players;
}

std::optional<bgf::Move<int>> NumericalConsoleUI::get_human_move(const bgf::Player<int>& player) {
    const NumericalBoard* b = dynamic_cast<const NumericalBoard*>(player.get_board_ptr());
    int parity = player.get_symbol();

    int start = 2;
    if (parity == 1) {
        start = 1;
    }

    std::cout << "\n" << player.get_name() << ", available numbers: ";
    for (int n = start; n <= 9; n += 2) {
        if (b == nullptr || !b->is_number_used(n)) {
            std::cout << n << " ";
        }
    }
    std::cout << "\nEnter row, col and number: ";

    int x, y, num;
    if (!(std::cin >> x >> y >> num)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return std::nullopt;
    }

    if (num < 1 || num > 9 || num % 2 != parity % 2) {
        std::cout << "This number is not yours!\n";
        return std::nullopt;
    }

    return bgf::Move<int>(x, y, num);
}

void play_numerical() {
    auto ui = std::make_shared<NumericalConsoleUI>();
    auto board = std::make_shared<NumericalBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<int> game(board, players, ui);
    game.run();
}
