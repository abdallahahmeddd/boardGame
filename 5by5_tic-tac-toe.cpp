#include "5by5_tic-tac-toe.h"
#include <cctype>
#include <iostream>
#include <limits>
#include <algorithm>

// Initialize a 5x5 board filled with empty spaces
FivebyfiveBoard::FivebyfiveBoard() : bgf::Board<char>(5, 5, ' ') {
}

// Validate and apply a move on the board (up to 24 moves)
bool FivebyfiveBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (n_moves >= 24 || !in_bounds(x, y) || board[x][y] != ' ') {
        return false;
    }

    board[x][y] = sym;
    ++n_moves;
    return true;
}

// Count all 3-in-a-row sequences for a given symbol across all 4 directions
int FivebyfiveBoard::threeinarow(char symbol) const {
    int count = 0;

    // Horizontal
    for (int r = 0; r < 5; ++r) {
        for (int c = 0; c < 3; ++c) {
            if (board[r][c] == symbol && board[r][c + 1] == symbol && board[r][c + 2] == symbol) {
                ++count;
            }
        }
    }
    // Vertical
    for (int c = 0; c < 5; ++c) {
        for (int r = 0; r < 3; ++r) {
            if (board[r][c] == symbol && board[r + 1][c] == symbol && board[r + 2][c] == symbol) {
                ++count;
            }
        }
    }
    // Main diagonal (top-left to bottom-right)
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            if (board[r][c] == symbol && board[r + 1][c + 1] == symbol && board[r + 2][c + 2] == symbol) {
                ++count;
            }
        }
    }
    // Anti-diagonal (top-right to bottom-left)
    for (int r = 0; r < 3; ++r) {
        for (int c = 2; c < 5; ++c) {
            if (board[r][c] == symbol && board[r + 1][c - 1] == symbol && board[r + 2][c - 2] == symbol) {
                ++count;
            }
        }
    }

    return count;
}

// Win condition: after 24 moves, player has more 3-in-a-row sequences than opponent
bool FivebyfiveBoard::is_win(const bgf::Player<char>& player) const {
    if (n_moves < 24) {
        return false;
    }
    char sym = player.get_symbol();
    char opp = (sym == 'X') ? 'O' : 'X';
    return threeinarow(sym) > threeinarow(opp);
}

// Draw condition: after 24 moves, both players have the exact same count
bool FivebyfiveBoard::is_draw(const bgf::Player<char>& player) const {
    if (n_moves < 24) {
        return false;
    }
    char sym = player.get_symbol();
    char opp = (sym == 'X') ? 'O' : 'X';
    return threeinarow(sym) == threeinarow(opp);
}

// Lose condition: after 24 moves, player has fewer 3-in-a-row sequences than opponent
bool FivebyfiveBoard::is_lose(const bgf::Player<char>& player) const {
    if (n_moves < 24) {
        return false;
    }
    char sym = player.get_symbol();
    char opp = (sym == 'X') ? 'O' : 'X';
    return threeinarow(sym) < threeinarow(opp);
}

// Return all empty cells as valid moves while the game is still active
std::vector<bgf::Move<char>> FivebyfiveBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    if (n_moves >= 24) {
        return moves;
    }
    moves.reserve(24 - n_moves);

    for (int i = 0; i < 5; ++i) {
        for (int j = 0; j < 5; ++j) {
            if (board[i][j] == ' ') {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}

// Construct an AI player with its name and symbol
FivebyfiveAIPlayer::FivebyfiveAIPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

// Count 3-cell windows containing (3 - blanks) of symbol s and the rest empty
int FivebyfiveAIPlayer::count_windows(const Grid& g, char s, int blanks) {
    static const int dirs[4][2] = { {0, 1}, {1, 0}, {1, 1}, {1, -1} };
    int total = 0;

    for (int r = 0; r < 5; ++r) {
        for (int c = 0; c < 5; ++c) {
            for (const auto& d : dirs) {
                int er = r + 2 * d[0];
                int ec = c + 2 * d[1];
                if (er < 0 || er >= 5 || ec < 0 || ec >= 5) continue;

                int mine = 0, empty = 0;
                for (int k = 0; k < 3; ++k) {
                    char ch = g[r + k * d[0]][c + k * d[1]];
                    if (ch == s) ++mine;
                    else if (ch == ' ') ++empty;
                }
                if (mine == 3 - blanks && empty == blanks) ++total;
            }
        }
    }
    return total;
}

// Evaluate every valid move and pick randomly among the highest-scoring ones
std::optional<bgf::Move<char>> FivebyfiveAIPlayer::choose_move() {
    const bgf::Board<char>* real_board = this->get_board_ptr();
    if (!real_board) return std::nullopt;

    std::vector<bgf::Move<char>> moves = real_board->get_valid_moves(this->symbol);
    if (moves.empty()) return std::nullopt;

    Grid g = real_board->get_board_matrix();
    char me = this->symbol;
    char opp = (me == 'X') ? 'O' : 'X';

    int best_score = std::numeric_limits<int>::min();
    std::vector<bgf::Move<char>> best_moves;

    for (const auto& m : moves) {
        // Simulate placing our symbol
        g[m.get_x()][m.get_y()] = me;

        int my_triples = count_windows(g, me, 0);
        int opp_triples = count_windows(g, opp, 0);

        // Check the opponent's strongest immediate reply
        int opp_best_gain = 0;
        for (int i = 0; i < 5; ++i) {
            for (int j = 0; j < 5; ++j) {
                if (g[i][j] != ' ') continue;
                g[i][j] = opp;
                opp_best_gain = std::max(opp_best_gain, count_windows(g, opp, 0) - opp_triples);
                g[i][j] = ' ';
            }
        }

        // Count two-in-a-row threats with one open space
        int my_chances = count_windows(g, me, 1);
        int opp_chances = count_windows(g, opp, 1);

        int score = 100 * (my_triples - opp_triples)
                  - 100 * opp_best_gain
                  + 10 * (my_chances - opp_chances);

        // Undo simulated move
        g[m.get_x()][m.get_y()] = ' ';

        if (score > best_score) {
            best_score = score;
            best_moves.clear();
            best_moves.push_back(m);
        } else if (score == best_score) {
            best_moves.push_back(m);
        }
    }

    std::uniform_int_distribution<int> dist(0, static_cast<int>(best_moves.size()) - 1);
    return best_moves[dist(rng)];
}

// Initialize console UI with cell width 3
FivebyfiveConsoleUI::FivebyfiveConsoleUI() : bgf::ConsoleUI<char>(3) {}

// Prompt for names and types (Human, Random, or AI) for Player X and Player O
std::array<std::shared_ptr<bgf::Player<char>>, 2> FivebyfiveConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
            case bgf::PlayerType::RANDOM:
                return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
            case bgf::PlayerType::AI:
                return std::make_shared<FivebyfiveAIPlayer>(name, symbol);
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

// Read and validate row/column coordinates (0..4) from a human player
std::optional<bgf::Move<char>> FivebyfiveConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
              << "), enter x and y (0 to 4): ";

    while (!(std::cin >> x >> y) || x < 0 || x > 4 || y < 0 || y > 4) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers between 0 and 4: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}

// Set up board, UI, and players, then run the game loop
void play_fivebyfive() {
    auto ui = std::make_shared<FivebyfiveConsoleUI>();
    auto board = std::make_shared<FivebyfiveBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}
