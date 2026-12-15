#include "Infinity_Game.h"
#include <algorithm>
#include <iostream>
#include <limits>

InfinityBoard::InfinityBoard()
    : bgf::Board<char>(3, 3, BLANK) {
}

bool InfinityBoard::has_pending_vanish() const {
    return static_cast<int>(history.size()) > MAX_MARKS;
}

bool InfinityBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (sym == BLANK || !in_bounds(x, y)) {
        return false;
    }

    bool vanishing = has_pending_vanish();
    bool target_is_oldest = vanishing && history.front() == std::make_pair(x, y);

    if (board[x][y] != BLANK && !target_is_oldest) {
        return false;
    }

    if (vanishing) {
        std::pair<int, int> oldest = history.front();
        history.pop_front();
        board[oldest.first][oldest.second] = BLANK;
    }

    board[x][y] = sym;
    history.emplace_back(x, y);
    ++n_moves;
    return true;
}

const std::vector<InfinityBoard::Line>& InfinityBoard::winning_lines() {
    static const std::vector<Line> lines = [] {
        std::vector<Line> result;
        for (int i = 0; i < 3; ++i) {
            result.push_back(Line{ { {i, 0}, {i, 1}, {i, 2} } });
            result.push_back(Line{ { {0, i}, {1, i}, {2, i} } });
        }
        result.push_back(Line{ { {0, 0}, {1, 1}, {2, 2} } });
        result.push_back(Line{ { {0, 2}, {1, 1}, {2, 0} } });
        return result;
    }();
    return lines;
}

bool InfinityBoard::is_win(const bgf::Player<char>& player) const {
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

bool InfinityBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves >= MAX_MOVES && !is_win(player);
}

std::unique_ptr<bgf::Board<char>> InfinityBoard::clone() const {
    return std::make_unique<InfinityBoard>(*this);
}

std::vector<bgf::Move<char>> InfinityBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    bool vanishing = has_pending_vanish();

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            bool is_oldest = vanishing && history.front() == std::make_pair(i, j);
            if (board[i][j] == BLANK || is_oldest) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}

std::vector<std::vector<char>> InfinityBoard::get_display_matrix() const {
    std::vector<std::vector<char>> display = board;
    if (!has_pending_vanish()) {
        return display;
    }

    for (const auto& line : winning_lines()) {
        char c = board[line[0].first][line[0].second];
        if (c != BLANK &&
            board[line[1].first][line[1].second] == c &&
            board[line[2].first][line[2].second] == c) {
            return display;
        }
    }

    std::pair<int, int> oldest = history.front();
    display[oldest.first][oldest.second] = BLANK;
    return display;
}

InfinityMinimaxPlayer::InfinityMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char InfinityMinimaxPlayer::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

int InfinityMinimaxPlayer::evaluate(const bgf::Board<char>& state) const {
    const auto& m = state.get_board_matrix();
    char opp = opponent_symbol();
    int score = 0;

    for (const auto& line : InfinityBoard::winning_lines()) {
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

int InfinityMinimaxPlayer::minimax(const bgf::Board<char>& state, int depth, int alpha, int beta, bool is_maximizing) const {
    bgf::Player<char> self_probe(this->name, this->symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp_probe("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    if (state.is_win(self_probe)) return WIN_SCORE - depth;
    if (state.is_win(opp_probe)) return depth - WIN_SCORE;
    if (state.get_n_moves() >= InfinityBoard::MAX_MOVES) return 0;
    if (depth >= SEARCH_DEPTH) return evaluate(state);

    char mover = is_maximizing ? this->symbol : opponent_symbol();
    std::vector<bgf::Move<char>> moves = state.get_valid_moves(mover);
    if (moves.empty()) return 0;

    if (is_maximizing) {
        int best_score = std::numeric_limits<int>::min();
        for (const auto& move : moves) {
            std::unique_ptr<bgf::Board<char>> child = state.clone();
            child->update_board(move);
            best_score = std::max(best_score, minimax(*child, depth + 1, alpha, beta, false));
            alpha = std::max(alpha, best_score);
            if (alpha >= beta) break;
        }
        return best_score;
    }

    int best_score = std::numeric_limits<int>::max();
    for (const auto& move : moves) {
        std::unique_ptr<bgf::Board<char>> child = state.clone();
        child->update_board(move);
        best_score = std::min(best_score, minimax(*child, depth + 1, alpha, beta, true));
        beta = std::min(beta, best_score);
        if (alpha >= beta) break;
    }
    return best_score;
}

std::optional<bgf::Move<char>> InfinityMinimaxPlayer::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    std::vector<bgf::Move<char>> candidates = board->get_valid_moves(this->symbol);
    if (candidates.empty()) return std::nullopt;

    int best_score = std::numeric_limits<int>::min();
    std::vector<bgf::Move<char>> best_moves;

    for (const auto& move : candidates) {
        std::unique_ptr<bgf::Board<char>> child = board->clone();
        child->update_board(move);
        int score = minimax(*child, 1, std::numeric_limits<int>::min(), std::numeric_limits<int>::max(), false);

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

InfinityConsoleUI::InfinityConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> InfinityConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<InfinityMinimaxPlayer>(name, symbol);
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

std::optional<bgf::Move<char>> InfinityConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter x and y (0 to 2): ";

    if (!(std::cin >> x >> y)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return std::nullopt;
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}

void play_infinity() {
    auto ui = std::make_shared<InfinityConsoleUI>();
    auto board = std::make_shared<InfinityBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}
