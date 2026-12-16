#ifndef SUS_GAME_H
#define SUS_GAME_H

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

class SUS_Board : public bgf::Board<char> {
private:
    int player1_score;
    int player2_score;

    int count_sus_sequences() const;

public:
    SUS_Board();

    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_lose(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    bool game_is_over(const bgf::Player<char>& player) const override;

    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

    std::pair<int, int> get_scores() const;
    int get_current_player_num() const;
};

class SUS_UI : public bgf::ConsoleUI<char> {
private:
    const SUS_Board* sus_board_ptr; 

public:
    SUS_UI();
    void set_board(const SUS_Board* board);

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
    void display_board_matrix(const std::vector<std::vector<char>>& matrix) const override;
};

#endif