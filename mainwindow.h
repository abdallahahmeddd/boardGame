#ifndef MAINWINDOW_H
#define MAINWINDOW_H
#pragma once

#include <QMainWindow>
#include <QPushButton>
#include <QComboBox>
#include <QLineEdit>
#include <QLabel>
#include <QGridLayout>
#include <QStackedWidget>
#include <QTimer>
#include <array>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

#include "BoardGame_Framework.h"

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override = default;

private slots:
    void on_select_game_card(int index);
    void on_start_match_clicked();
    void on_back_to_games_clicked();
    void on_restart_match_clicked();
    void on_cell_clicked(int row, int col);
    void step_computer_turn();

private:
    enum class GameKind {
        MEMORY = 0,
        FIVE_BY_FIVE = 1,
        WORD = 2,
        NUMERICAL = 3,
        FOUR_BY_FOUR = 4,
        INFINITY_GAME = 5,
        MISERE = 6,
        PYRAMID = 7,
        DIAMOND = 8,
        SUS = 9,
        FOUR_IN_A_ROW = 10
    };

    static constexpr int GAME_COUNT = 11;

    GameKind selected_game = GameKind::MEMORY;

    bool game_supports_smart_ai(GameKind g) const;
    void sync_player_type_combos();

    std::shared_ptr<bgf::Player<char>> make_char_player(
        const std::string& name, char symbol, int type_index) const;
    std::shared_ptr<bgf::Player<int>> make_int_player(
        const std::string& name, int symbol, int type_index) const;

    void apply_styles();
    void update_card_selection_ui();
    void rebuild_board_grid(int rows, int cols);
    void update_extra_inputs_visibility();
    void schedule_computer_if_needed();
    void sync_word_owners_with_board(int mover_index);
    void refresh_ui();
    std::optional<QString> evaluate_end_message_if_any() const;
    void check_game_end_popup();

    QStackedWidget* pages_stack = nullptr;

    std::array<QPushButton*, GAME_COUNT> game_cards{};
    QLabel* selected_game_banner = nullptr;

    QLineEdit* p1_name_edit = nullptr;
    QComboBox* p1_type_combo = nullptr;
    QLineEdit* p2_name_edit = nullptr;
    QComboBox* p2_type_combo = nullptr;
    QPushButton* start_game_btn = nullptr;

    QLabel* active_game_title = nullptr;
    QPushButton* change_game_btn = nullptr;
    QPushButton* restart_btn = nullptr;

    QWidget* word_controls_widget = nullptr;
    QLineEdit* letter_edit = nullptr;

    QWidget* num_controls_widget = nullptr;
    QComboBox* num_combo = nullptr;

    QLabel* status_label = nullptr;
    QWidget* board_container = nullptr;
    QGridLayout* board_grid = nullptr;
    std::vector<std::vector<QPushButton*>> cell_buttons;

    std::array<std::array<int, 3>, 3> word_cell_owner{};
    std::optional<std::pair<int, int>> selected_from_cell;

    std::shared_ptr<bgf::Board<char>> char_board_ptr;
    std::array<std::shared_ptr<bgf::Player<char>>, 2> char_players_arr;
    std::unique_ptr<bgf::GameEngine<char>> char_engine;

    std::shared_ptr<bgf::Board<int>> int_board_ptr;
    std::array<std::shared_ptr<bgf::Player<int>>, 2> int_players_arr;
    std::unique_ptr<bgf::GameEngine<int>> int_engine;

    QTimer* ai_timer = nullptr;
    bool game_over_shown = false;
};

#endif // MAINWINDOW_H
