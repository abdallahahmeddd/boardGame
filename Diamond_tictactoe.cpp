#include "Diamond_tictactoe.h"
#include <algorithm>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <limits>
#include <random>
#include <utility>

namespace {
std::vector<std::pair<int, int>> diamond_display_order() {
    std::vector<std::pair<int, int>> cells;
    cells.reserve(25);
    for (int row = 0; row < 7; ++row) {
        for (int column = 0; column < 7; ++column) {
            if (DiamondBoard::is_playable(row, column))
                cells.emplace_back(row, column);
        }
    }
    return cells;
}
}

// ==================== XOBoard ====================

DiamondBoard::DiamondBoard()
    : bgf::Board<char>(7, 7, BLANK) {
}

bool DiamondBoard::is_playable(int row, int column) {
    // Seven rows contain 1, 3, 5, 7, 5, 3, and 1 playable cells.
    return row >= 0 && row < 7 && column >= 0 && column < 7 &&
        std::abs(row - 3) + std::abs(column - 3) <= 3;
}

bool DiamondBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!is_playable(x, y) || board[x][y] != BLANK) {
        return false;
    }

    board[x][y] = sym;
    ++n_moves;
    return true;
}

bool DiamondBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!is_playable(x, y) || board[x][y] == BLANK) {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool DiamondBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();
    constexpr int directions[4][2] = { {0, 1}, {1, 0}, {1, 1}, {1, -1} };
    using Cell = std::pair<int, int>;
    struct Line { int length; int direction; std::vector<Cell> cells; };
    std::vector<Line> completed_lines;

    for (int length : { 3, 4 }) {
        for (int r = 0; r < 7; ++r) {
            for (int c = 0; c < 7; ++c) {
                for (int d = 0; d < 4; ++d) {
                    Line line{ length, d, {} };
                    bool complete = true;
                    for (int offset = 0; offset < length; ++offset) {
                        int row = r + offset * directions[d][0];
                        int column = c + offset * directions[d][1];
                        if (!is_playable(row, column) || board[row][column] != s) {
                            complete = false;
                            break;
                        }
                        line.cells.emplace_back(row, column);
                    }
                    if (complete) completed_lines.push_back(std::move(line));
                }
            }
        }
    }

    for (const Line& three : completed_lines) {
        if (three.length != 3) continue;
        for (const Line& four : completed_lines) {
            if (four.length != 4 || three.direction == four.direction) continue;
            for (const Cell& cell : three.cells) {
                if (std::find(four.cells.begin(), four.cells.end(), cell) != four.cells.end())
                    return true;
            }
        }
    }
    return false;
}

bool DiamondBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 25 && !is_win(player);
}

std::unique_ptr<bgf::Board<char>> DiamondBoard::clone() const {
    return std::make_unique<DiamondBoard>(*this);
}

std::vector<bgf::Move<char>> DiamondBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    moves.reserve(25 - n_moves);

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (is_playable(i, j) && board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}

// ==================== Diamond AI ====================

DiamondAIPlayer::DiamondAIPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char DiamondAIPlayer::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

std::optional<bgf::Move<char>> DiamondAIPlayer::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> sim_board = board->clone();
    if (!sim_board) return std::nullopt;

    std::vector<bgf::Move<char>> candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty()) return std::nullopt;

    bgf::Player<char> self_probe(this->name, this->symbol, bgf::PlayerType::AI);
    bgf::Player<char> opponent_probe("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);
    std::vector<bgf::Move<char>> safe_moves;
    for (const auto& move : candidates) {
        sim_board->update_board(move);
        if (sim_board->is_win(self_probe)) return move;

        bool allows_immediate_win = false;
        for (const auto& reply : sim_board->get_valid_moves(opponent_symbol())) {
            sim_board->update_board(reply);
            allows_immediate_win = sim_board->is_win(opponent_probe);
            sim_board->undo_move(reply);
            if (allows_immediate_win) break;
        }
        sim_board->undo_move(move);
        if (!allows_immediate_win) safe_moves.push_back(move);
    }

    const auto& pool = safe_moves.empty() ? candidates : safe_moves;
    static thread_local std::mt19937 rng(std::random_device{}());
    std::uniform_int_distribution<std::size_t> pick(0, pool.size() - 1);
    return pool[pick(rng)];
}

// ==================== XOConsoleUI ====================

DiamondConsoleUI::DiamondConsoleUI()
    : bgf::ConsoleUI<char>(5) {
}

void DiamondConsoleUI::display_board_matrix(const std::vector<std::vector<char>>& matrix) const {
    std::cout << "\nDiamond board (numbers mark empty cells):\n";
    int cell_number = 0;
    for (int row = 0; row < 7; ++row) {
        const int indentation = std::abs(3 - row) * 3;
        std::cout << std::string(indentation, ' ');
        for (int column = 0; column < 7; ++column) {
            if (!DiamondBoard::is_playable(row, column)) continue;
            ++cell_number;
            std::cout << '[';
            if (matrix[row][column] == ' ')
                std::cout << std::setw(2) << cell_number;
            else
                std::cout << ' ' << matrix[row][column];
            std::cout << "] ";
        }
        std::cout << '\n';
    }
    std::cout << "Enter the number of an empty cell (1 to 25).\n";
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> DiamondConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<DiamondAIPlayer>(name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
        };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}


std::optional<bgf::Move<char>> DiamondConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int cell_number;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), choose a cell number (1 to 25): ";

    while (!(std::cin >> cell_number) || cell_number < 1 || cell_number > 25) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid cell number. Enter a number from 1 to 25: ";
    }

    const auto [row, column] = diamond_display_order()[cell_number - 1];
    return bgf::Move<char>(row, column, player.get_symbol());
}
