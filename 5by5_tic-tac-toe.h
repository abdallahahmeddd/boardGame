#ifndef UNTITLED18_5BY5_TIC_TAC_TOE_H
#define UNTITLED18_5BY5_TIC_TAC_TOE_H
#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <vector>
#include <random>
#include <string>

// 5x5 Tic-Tac-Toe board tracking 3-in-a-row scores up to 24 moves
class FivebyfiveBoard : public bgf::Board<char> {
private:
    // Count 3-in-a-row sequences for a symbol across all 4 directions
    int threeinarow (char symbol)const;
public:
    FivebyfiveBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    bool is_lose(const bgf::Player<char>& player) const override;

    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

// Heuristic AI player evaluating immediate triples, opponent replies, and open threats
class FivebyfiveAIPlayer : public bgf::Player<char> {
private:
    using Grid = std::vector<std::vector<char>>;
    std::mt19937 rng{ std::random_device{}() };

    // Count 3-cell windows with (3 - blanks) matching symbols and blanks empty cells
    static int count_windows(const Grid& g, char s, int blanks);

public:
    FivebyfiveAIPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};

// Console interface for player setup and human move input on a 5x5 grid
class FivebyfiveConsoleUI : public bgf::ConsoleUI<char> {
public:
    FivebyfiveConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};

// Entry point to initialize and run a 5x5 Tic-Tac-Toe match
void play_fivebyfive();

#endif
