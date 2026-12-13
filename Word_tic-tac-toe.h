#ifndef UNTITLED18_WORD_TIC_TAC_TOE_H
#define UNTITLED18_WORD_TIC_TAC_TOE_H
#pragma once

#include "BoardGame_Framework.h"
#include <string>
#include <unordered_set>
#include <random>
#include <memory>
#include <optional>
#include <vector>

// Stores valid words and checks if a 3-letter sequence exists in the dictionary.
class WordDictionary {
private:
    std::unordered_set<std::string> words;
    static std::string to_upper(std::string s);

public:
    explicit WordDictionary(const std::string& filename = "dic.txt");
    bool contains(const std::string& word) const;
};

// 3x3 board where players place letters to form valid 3-letter words.
class WordBoard : public bgf::Board<char> {
private:
    WordDictionary dict;
    bool check_word_lines() const;

public:
    WordBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    std::unique_ptr<bgf::Board<char>> clone() const override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

// Smart AI player that simulates moves on a cloned board to win or block.
class WordAIPlayer : public bgf::Player<char> {
private:
    std::mt19937 rng{ std::random_device{}() };
    bool opponent_can_win(bgf::Board<char>& sim) const;

public:
    WordAIPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};

// Console interface for setting up players and reading moves.
class WordConsoleUI : public bgf::ConsoleUI<char> {
public:
    WordConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};

void play_word();

#endif
