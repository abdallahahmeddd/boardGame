#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <deque>
#include <memory>
#include <optional>
#include <random>
#include <string>
#include <utility>
#include <vector>

class InfinityBoard : public bgf::Board<char> {
private:
    std::deque<std::pair<int, int>> history;

    bool has_pending_vanish() const;

public:
    using Line = std::array<std::pair<int, int>, 3>;

    static constexpr char BLANK = ' ';
    static constexpr int MAX_MARKS = 6;
    static constexpr int MAX_MOVES = 100;

    InfinityBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
    std::vector<std::vector<char>> get_display_matrix() const override;

    static const std::vector<Line>& winning_lines();
};

class InfinityMinimaxPlayer : public bgf::Player<char> {
private:
    static constexpr int SEARCH_DEPTH = 8;
    static constexpr int WIN_SCORE = 1000;

    std::mt19937 rng{ std::random_device{}() };

    char opponent_symbol() const;
    int evaluate(const bgf::Board<char>& state) const;
    int minimax(const bgf::Board<char>& state, int depth, int alpha, int beta, bool is_maximizing) const;

public:
    InfinityMinimaxPlayer(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};

class InfinityConsoleUI : public bgf::ConsoleUI<char> {
public:
    InfinityConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};

void play_infinity();
