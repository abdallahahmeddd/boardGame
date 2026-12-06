#include "Numerical_Game.h"
#include <iostream>
#include <limits>

// ==================== NumericalBoard ====================

NumericalBoard::NumericalBoard()
    : bgf::Board<int>(3, 3, 0) {
}

bool NumericalBoard::update_board(const bgf::Move<int>& move) {
    int x = move.get_x();
    int y = move.get_y();
    int number = move.get_symbol();

    // Validate bounds and empty cell
    if (!in_bounds(x, y) || board[x][y] != 0) {
        return false;
    }

    // Validate number range (1-9) and ensure it hasn't been used
    if (number < 1 || number > 9 || used_numbers.count(number)) {
        return false;
    }

    board[x][y] = number;
    used_numbers.insert(number);
    ++n_moves;
    return true;
}

bool NumericalBoard::undo_move(const bgf::Move<int>& move) {
    int x = move.get_x();
    int y = move.get_y();
    int number = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != number || board[x][y] == 0) {
        return false;
    }

    board[x][y] = 0;
    used_numbers.erase(number);
    --n_moves;
    return true;
}

bool NumericalBoard::is_win(const bgf::Player<int>& player) const {
    // Check rows
    for (int i = 0; i < rows; ++i) {
        if (board[i][0] != 0 && board[i][1] != 0 && board[i][2] != 0) {
            if (board[i][0] + board[i][1] + board[i][2] == 15) {
                return true;
            }
        }
    }

    // Check columns
    for (int j = 0; j < columns; ++j) {
        if (board[0][j] != 0 && board[1][j] != 0 && board[2][j] != 0) {
            if (board[0][j] + board[1][j] + board[2][j] == 15) {
                return true;
            }
        }
    }

    // Check main diagonal
    if (board[0][0] != 0 && board[1][1] != 0 && board[2][2] != 0) {
        if (board[0][0] + board[1][1] + board[2][2] == 15) {
            return true;
        }
    }

    // Check anti-diagonal
    if (board[0][2] != 0 && board[1][1] != 0 && board[2][0] != 0) {
        if (board[0][2] + board[1][1] + board[2][0] == 15) {
            return true;
        }
    }

    return false;
}

bool NumericalBoard::is_draw(const bgf::Player<int>& player) const {
    return (n_moves == 9 && !is_win(player));
}

std::unique_ptr<bgf::Board<int>> NumericalBoard::clone() const {
    return std::make_unique<NumericalBoard>(*this);
}

std::vector<bgf::Move<int>> NumericalBoard::get_valid_moves(int symbol) const {
    std::vector<bgf::Move<int>> moves;
    std::vector<int> available_numbers;

    // symbol == 1 means Odd player, symbol == 2 means Even player
    if (symbol == 1) {
        for (int n : {1, 3, 5, 7, 9}) {
            if (!is_number_used(n)) available_numbers.push_back(n);
        }
    }
    else {
        for (int n : {2, 4, 6, 8}) {
            if (!is_number_used(n)) available_numbers.push_back(n);
        }
    }

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == 0) {
                for (int num : available_numbers) {
                    moves.emplace_back(i, j, num);
                }
            }
        }
    }

    return moves;
}

bool NumericalBoard::is_number_used(int num) const {
    return used_numbers.count(num) > 0;
}

// ==================== NumericalConsoleUI ====================

NumericalConsoleUI::NumericalConsoleUI()
    : bgf::ConsoleUI<int>(3) {
}

std::array<std::shared_ptr<bgf::Player<int>>, 2> NumericalConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, int parity_symbol) -> std::shared_ptr<bgf::Player<int>> {
        std::string name = prompt_player_name(label);

        std::cout << "Choose " << label << " type:\n"
            << "1. Human\n"
            << "2. Random Computer\n> ";
        int choice = 1;
        while (!(std::cin >> choice) || (choice != 1 && choice != 2)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Invalid choice. Enter 1 or 2: ";
        }

        if (choice == 2) {
            return std::make_shared<bgf::RandomPlayer<int>>(name, parity_symbol);
        }
        return std::make_shared<bgf::Player<int>>(name, parity_symbol, bgf::PlayerType::HUMAN);
        };

    return {
        create_player("Player 1 (Odd numbers: 1,3,5,7,9)", 1),
        create_player("Player 2 (Even numbers: 2,4,6,8)", 2)
    };
}

std::optional<bgf::Move<int>> NumericalConsoleUI::get_human_move(const bgf::Player<int>& player) {
    const auto* num_board = dynamic_cast<const NumericalBoard*>(player.get_board_ptr());
    int parity = player.get_symbol(); // 1 for Odd, 2 for Even

    std::vector<int> available;
    if (parity == 1) {
        for (int n : {1, 3, 5, 7, 9}) {
            if (!num_board || !num_board->is_number_used(n))
                available.push_back(n);
        }
    }
    else {
        for (int n : {2, 4, 6, 8}) {
            if (!num_board || !num_board->is_number_used(n))
                available.push_back(n);
        }
    }

    std::cout << "\n" << player.get_name() << "'s turn. Available numbers: ";
    for (int n : available) {
        std::cout << n << " ";
    }
    std::cout << "\nEnter row (0-2), col (0-2), and number: ";

    int x, y, number;
    if (!(std::cin >> x >> y >> number)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return std::nullopt;
    }

    // Validate number belongs to the current player's parity
    bool valid_parity = (parity == 1 && number % 2 == 1 && number >= 1 && number <= 9) ||
        (parity == 2 && number % 2 == 0 && number >= 2 && number <= 8);

    if (!valid_parity) {
        std::cout << "Number does not belong to your set!\n";
        return std::nullopt;
    }

    return bgf::Move<int>(x, y, number);
}

// ==================== Entry Point for Menu ====================

void play_numerical() {
    auto ui = std::make_shared<NumericalConsoleUI>();
    auto board = std::make_shared<NumericalBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<int> game(board, players, ui);
    game.run();
}