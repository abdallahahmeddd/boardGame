#include "Memory_tic-tac-toe.h"
#include "BoardGame_Framework.h"
#include <iostream>
#include <vector>
#include <limits>
#include <array>
#include <memory>
#include <optional>

// Initializes a 3x3 memory board filled with empty spaces.
MemoryBoard::MemoryBoard():bgf::Board<char>(3, 3, ' ') {

}
// Places the player's symbol in an empty valid cell and updates the move count.
bool MemoryBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != ' ') {
        return false;
    }

    board[x][y] = sym;
    ++n_moves;
    return true;
}
// Returns the display board showing '#' for played cells and spaces for empty ones.
std::vector<std::vector<char>> MemoryBoard::get_display_matrix() const {
    std::vector<std::vector<char>> display_matrix(rows, std::vector<char>(columns, ' '));
    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] != ' ') {
                display_matrix[i][j] = '#';
            }
        }
    }
    return display_matrix;
}
// Checks if the given player has three matching symbols in a row, column, or diagonal.
bool MemoryBoard::is_win(const bgf::Player<char>& player) const {
    char sym = player.get_symbol();
    for (int i = 0; i < 3; ++i) {
        if ((board[i][0] == sym && board[i][1] == sym && board[i][2] == sym) ||
            (board[0][i] == sym && board[1][i] == sym && board[2][i] == sym)) {
            return true;
        }
    }
    return (board[0][0] == sym && board[1][1] == sym && board[2][2] == sym) ||
        (board[0][2] == sym && board[1][1] == sym && board[2][0] == sym);
}

// Checks if the board is full and the player has not won.
bool MemoryBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves >= rows * columns && !is_win(player);
}

// Initializes the console UI with a cell width of 3.
MemoryConsoleUI::MemoryConsoleUI() : bgf::ConsoleUI<char>(3) {}
// Prompts for names and types (Human or Random) for both players.
std::array<std::shared_ptr<bgf::Player<char>>, 2> MemoryConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);

        std::cout << "Choose " << label << " type:\n"
                  << "1. Human\n"
                  << "2. Random Computer\n> ";

        int choice;
        while (!(std::cin >> choice) || (choice != 1 && choice != 2)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Invalid input. Enter 1 or 2: ";
        }

        if (choice == 2) {
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        }
        return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
    };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}
// Reads and validates row and column coordinates (0 to 2) from a human player.
std::optional<bgf::Move<char>> MemoryConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter x and y (0 to 2): ";

    while (!(std::cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 2) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers between 0 and 2: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}
// Returns a list of all currently empty board positions as valid moves.
std::vector<bgf::Move<char>> MemoryBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    moves.reserve(9 - n_moves);

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == ' ') {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}

// Sets up the board, UI, and players, then starts the Memory Tic-Tac-Toe game.
void play_memory() {
    auto ui = std::make_shared<MemoryConsoleUI>();
    auto board = std::make_shared<MemoryBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}
