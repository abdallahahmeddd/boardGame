#include "FourByFour_Game.h"
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <limits>

FourBoard::FourBoard()
    : bgf::Board<char>(4, 4, BLANK) {
    const char top[4] = { 'O', 'X', 'O', 'X' };
    const char bottom[4] = { 'X', 'O', 'X', 'O' };
    for (int j = 0; j < 4; ++j) {
        board[0][j] = top[j];
        board[3][j] = bottom[j];
    }
}

bool FourBoard::update_board(const bgf::Move<char>& move) {
    if (!move.has_origin()) {
        return false;
    }

    int x = move.get_x();
    int y = move.get_y();
    int fx = *move.get_from_x();
    int fy = *move.get_from_y();
    char sym = move.get_symbol();

    if (sym == BLANK || !in_bounds(x, y) || !in_bounds(fx, fy)) {
        return false;
    }
    if (board[fx][fy] != sym || board[x][y] != BLANK) {
        return false;
    }
    if (std::abs(x - fx) + std::abs(y - fy) != 1) {
        return false;
    }

    board[fx][fy] = BLANK;
    board[x][y] = sym;
    ++n_moves;
    return true;
}

bool FourBoard::undo_move(const bgf::Move<char>& move) {
    if (!move.has_origin()) {
        return false;
    }

    int x = move.get_x();
    int y = move.get_y();
    int fx = *move.get_from_x();
    int fy = *move.get_from_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || !in_bounds(fx, fy)) {
        return false;
    }
    if (board[x][y] != sym || board[fx][fy] != BLANK) {
        return false;
    }

    board[x][y] = BLANK;
    board[fx][fy] = sym;
    --n_moves;
    return true;
}

const std::vector<FourBoard::Line>& FourBoard::winning_lines() {
    static const std::vector<Line> lines = [] {
        std::vector<Line> result;
        for (int i = 0; i < 4; ++i) {
            for (int j = 0; j < 2; ++j) {
                result.push_back(Line{ { {i, j}, {i, j + 1}, {i, j + 2} } });
                result.push_back(Line{ { {j, i}, {j + 1, i}, {j + 2, i} } });
            }
        }
        for (int i = 0; i < 2; ++i) {
            for (int j = 0; j < 2; ++j) {
                result.push_back(Line{ { {i, j}, {i + 1, j + 1}, {i + 2, j + 2} } });
                result.push_back(Line{ { {i, j + 2}, {i + 1, j + 1}, {i + 2, j} } });
            }
        }
        return result;
    }();
    return lines;
}

bool FourBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();
    for (const auto& line : winning_lines()) {
        if (board[line[0].first][line[0].second] == s &&
            board[line[1].first][line[1].second] == s &&
            board[line[2].first][line[2].second] == s) {
            return true;
        }
    }
    return false;
}

bool FourBoard::is_draw(const bgf::Player<char>& player) const {
    if (is_win(player)) {
        return false;
    }
    if (n_moves >= MAX_MOVES) {
        return true;
    }
    char opponent = (player.get_symbol() == 'X') ? 'O' : 'X';
    return get_valid_moves(opponent).empty();
}

std::unique_ptr<bgf::Board<char>> FourBoard::clone() const {
    return std::make_unique<FourBoard>(*this);
}

std::vector<bgf::Move<char>> FourBoard::get_valid_moves(char symbol) const {
    static const int dx[4] = { -1, 1, 0, 0 };
    static const int dy[4] = { 0, 0, -1, 1 };

    std::vector<bgf::Move<char>> moves;
    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] != symbol) {
                continue;
            }
            for (int d = 0; d < 4; ++d) {
                int nx = i + dx[d];
                int ny = j + dy[d];
                if (in_bounds(nx, ny) && board[nx][ny] == BLANK) {
                    moves.emplace_back(nx, ny, symbol, i, j);
                }
            }
        }
    }
    return moves;
}

FourMinimaxPlayer::FourMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char FourMinimaxPlayer::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

int FourMinimaxPlayer::evaluate(const bgf::Board<char>& sim_board) const {
    const auto& m = sim_board.get_board_matrix();
    char opp = opponent_symbol();
    int score = 0;

    for (const auto& line : FourBoard::winning_lines()) {
        int mine = 0;
        int theirs = 0;
        for (const auto& cell : line) {
            char c = m[cell.first][cell.second];
            if (c == this->symbol) ++mine;
            else if (c == opp) ++theirs;
        }
        if (theirs == 0) score += mine * mine;
        if (mine == 0) score -= theirs * theirs;
    }
    return score;
}

int FourMinimaxPlayer::minimax(bgf::Board<char>& sim_board, int depth, int alpha, int beta, bool is_maximizing) const {
    bgf::Player<char> self_probe(this->name, this->symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp_probe("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    if (sim_board.is_win(self_probe)) return WIN_SCORE - depth;
    if (sim_board.is_win(opp_probe)) return depth - WIN_SCORE;
    if (sim_board.get_n_moves() >= FourBoard::MAX_MOVES) return 0;
    if (depth >= SEARCH_DEPTH) return evaluate(sim_board);

    char mover = is_maximizing ? this->symbol : opponent_symbol();
    std::vector<bgf::Move<char>> moves = sim_board.get_valid_moves(mover);
    if (moves.empty()) return 0;

    if (is_maximizing) {
        int best_score = std::numeric_limits<int>::min();
        for (const auto& move : moves) {
            sim_board.update_board(move);
            best_score = std::max(best_score, minimax(sim_board, depth + 1, alpha, beta, false));
            sim_board.undo_move(move);
            alpha = std::max(alpha, best_score);
            if (alpha >= beta) break;
        }
        return best_score;
    }

    int best_score = std::numeric_limits<int>::max();
    for (const auto& move : moves) {
        sim_board.update_board(move);
        best_score = std::min(best_score, minimax(sim_board, depth + 1, alpha, beta, true));
        sim_board.undo_move(move);
        beta = std::min(beta, best_score);
        if (alpha >= beta) break;
    }
    return best_score;
}

std::optional<bgf::Move<char>> FourMinimaxPlayer::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> sim_board = board->clone();
    if (!sim_board) return std::nullopt;

    std::vector<bgf::Move<char>> candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty()) return std::nullopt;

    int best_score = std::numeric_limits<int>::min();
    std::vector<bgf::Move<char>> best_moves;

    for (const auto& move : candidates) {
        sim_board->update_board(move);
        int score = minimax(*sim_board, 1, std::numeric_limits<int>::min(), std::numeric_limits<int>::max(), false);
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_moves.clear();
        }
        if (score == best_score) {
            best_moves.push_back(move);
        }
    }

    std::uniform_int_distribution<int> dist(0, static_cast<int>(best_moves.size()) - 1);
    return best_moves[dist(rng)];
}

FourConsoleUI::FourConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FourConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<FourMinimaxPlayer>(name, symbol);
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

std::optional<bgf::Move<char>> FourConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int fx, fy, tx, ty;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter from_row from_col to_row to_col (0 to 3): ";

    if (!(std::cin >> fx >> fy >> tx >> ty)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return std::nullopt;
    }

    return bgf::Move<char>(tx, ty, player.get_symbol(), fx, fy);
}

void play_four() {
    auto ui = std::make_shared<FourConsoleUI>();
    auto board = std::make_shared<FourBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}
