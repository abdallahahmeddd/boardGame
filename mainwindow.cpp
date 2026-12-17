#include "mainwindow.h"
#include "Memory_tic-tac-toe.h"
#include "5by5_tic-tac-toe.h"
#include "Word_tic-tac-toe.h"
#include "Numerical_Game.h"
#include "FourByFour_Game.h"
#include "Infinity_Game.h"
#include "Misere_tictactoe.h"
#include "Pyramid_Game.h"
#include "Diamond_tictactoe.h"
#include "SUS_Game.h"
#include "FourInARow_Game.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QMessageBox>
#include <QRegularExpressionValidator>
#include <QRegularExpression>
#include <QFont>
#include <cstdlib>
#include <ctime>

namespace {
QString game_display_name(int idx) {
    switch (idx) {
    case 1: return "5x5 Tic-Tac-Toe";
    case 2: return "Word Tic-Tac-Toe";
    case 3: return "Numerical Tic-Tac-Toe";
    case 4: return "4x4 Moving Tic-Tac-Toe";
    case 5: return "Infinity Tic-Tac-Toe";
    case 6: return "Misère Tic-Tac-Toe";
    case 7: return "Pyramid Tic-Tac-Toe";
    case 8: return "Diamond Tic-Tac-Toe";
    case 9: return "SUS Game";
    case 10: return "Four-in-a-Row";
    case 0:
    default:
        return "Memory Tic-Tac-Toe";
    }
}

QString game_short_desc(int idx) {
    switch (idx) {
    case 1: return "5x5 Grid • Most 3-in-a-row wins";
    case 2: return "3x3 Grid • Form valid dictionary words";
    case 3: return "3x3 Grid • Odd vs Even (Sum = 15)";
    case 4: return "4x4 Grid • Slide piece 1 step to empty cell";
    case 5: return "3x3 Grid • Oldest mark vanishes over time";
    case 6: return "3x3 Grid • Avoid making 3-in-a-row";
    case 7: return "3x5 Pyramid • Align 3 marks to win";
    case 8: return "7x7 Diamond • Combine 3-in-a-row & 4-in-a-row";
    case 9: return "3x3 Grid • Score points with S-U-S sequences";
    case 10: return "6x7 Grid • Drop pieces & connect 4";
    case 0:
    default:
        return "3x3 Grid • Hidden marks revealed at end";
    }
}
} // namespace

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent) {
    std::srand(static_cast<unsigned int>(std::time(nullptr)));

    setWindowTitle("Interactive Board Games Studio (11 Games)");
    resize(980, 920);

    pages_stack = new QStackedWidget(this);
    setCentralWidget(pages_stack);

    // ==================== PAGE 0: SETUP & GAME PICKER ====================
    auto* setup_page = new QWidget(this);
    auto* setup_layout = new QVBoxLayout(setup_page);
    setup_layout->setSpacing(10);
    setup_layout->setContentsMargins(22, 16, 22, 16);

    auto* header_lbl = new QLabel("Choose Your Game & Players", this);
    header_lbl->setObjectName("HeaderTitle");
    header_lbl->setAlignment(Qt::AlignCenter);
    setup_layout->addWidget(header_lbl);

    auto* cards_grid = new QGridLayout();
    cards_grid->setSpacing(8);

    // 5 balanced rows of 2 cards (indices 0..9), then 1 full-width banner card (index 10)
    for (int i = 0; i < GAME_COUNT; ++i) {
        auto* card = new QPushButton(this);
        card->setObjectName("GameCard");
        card->setMinimumHeight(60);
        card->setCursor(Qt::PointingHandCursor);
        card->setText(QString("%1\n%2").arg(game_display_name(i), game_short_desc(i)));
        connect(card, &QPushButton::clicked, this, [this, i]() {
            on_select_game_card(i);
        });
        game_cards[i] = card;

        if (i < 10) {
            cards_grid->addWidget(card, i / 2, i % 2);
        } else {
            cards_grid->addWidget(card, 5, 0, 1, 2);
        }
    }
    setup_layout->addLayout(cards_grid);

    selected_game_banner = new QLabel(this);
    selected_game_banner->setObjectName("SelectedBanner");
    selected_game_banner->setAlignment(Qt::AlignCenter);
    setup_layout->addWidget(selected_game_banner);

    auto* players_row = new QHBoxLayout();
    players_row->setSpacing(14);

    auto* p1_box = new QGroupBox("Player 1 Setup (Blue)", this);
    auto* p1_lay = new QVBoxLayout(p1_box);
    p1_lay->setSpacing(6);
    p1_name_edit = new QLineEdit(this);
    p1_name_edit->setPlaceholderText("Enter Player 1 name...");
    p1_type_combo = new QComboBox(this);
    p1_lay->addWidget(new QLabel("Name:", this));
    p1_lay->addWidget(p1_name_edit);
    p1_lay->addWidget(new QLabel("Controller:", this));
    p1_lay->addWidget(p1_type_combo);

    auto* p2_box = new QGroupBox("Player 2 Setup (Pink)", this);
    auto* p2_lay = new QVBoxLayout(p2_box);
    p2_lay->setSpacing(6);
    p2_name_edit = new QLineEdit(this);
    p2_name_edit->setPlaceholderText("Enter Player 2 name...");
    p2_type_combo = new QComboBox(this);
    p2_lay->addWidget(new QLabel("Name:", this));
    p2_lay->addWidget(p2_name_edit);
    p2_lay->addWidget(new QLabel("Controller:", this));
    p2_lay->addWidget(p2_type_combo);

    players_row->addWidget(p1_box);
    players_row->addWidget(p2_box);
    setup_layout->addLayout(players_row);

    start_game_btn = new QPushButton("Start Game  ▶", this);
    start_game_btn->setObjectName("PrimaryButton");
    start_game_btn->setMinimumHeight(44);
    start_game_btn->setCursor(Qt::PointingHandCursor);
    connect(start_game_btn, &QPushButton::clicked, this, &MainWindow::on_start_match_clicked);
    setup_layout->addWidget(start_game_btn);

    pages_stack->addWidget(setup_page);

    // ==================== PAGE 1: ACTIVE GAME BOARD ====================
    auto* game_page = new QWidget(this);
    auto* game_layout = new QVBoxLayout(game_page);
    game_layout->setSpacing(12);
    game_layout->setContentsMargins(20, 18, 20, 20);

    auto* top_bar = new QHBoxLayout();
    change_game_btn = new QPushButton("← Change Game", this);
    change_game_btn->setObjectName("SecondaryButton");
    change_game_btn->setCursor(Qt::PointingHandCursor);

    active_game_title = new QLabel(this);
    active_game_title->setObjectName("GameTitle");
    active_game_title->setAlignment(Qt::AlignCenter);

    restart_btn = new QPushButton("↻ Restart", this);
    restart_btn->setObjectName("SecondaryButton");
    restart_btn->setCursor(Qt::PointingHandCursor);

    top_bar->addWidget(change_game_btn);
    top_bar->addWidget(active_game_title, 1);
    top_bar->addWidget(restart_btn);
    game_layout->addLayout(top_bar);

    connect(change_game_btn, &QPushButton::clicked, this, &MainWindow::on_back_to_games_clicked);
    connect(restart_btn, &QPushButton::clicked, this, &MainWindow::on_restart_match_clicked);

    word_controls_widget = new QWidget(this);
    auto* word_lay = new QHBoxLayout(word_controls_widget);
    word_lay->setContentsMargins(6, 4, 6, 4);
    auto* letter_lbl = new QLabel("Type Letter (A–Z):", this);
    letter_edit = new QLineEdit(this);
    letter_edit->setMaxLength(1);
    letter_edit->setFixedWidth(68);
    letter_edit->setAlignment(Qt::AlignCenter);
    letter_edit->setPlaceholderText("A");
    letter_edit->setValidator(
        new QRegularExpressionValidator(QRegularExpression("[A-Za-z]"), this));
    word_lay->addWidget(letter_lbl);
    word_lay->addWidget(letter_edit);
    word_lay->addStretch();
    game_layout->addWidget(word_controls_widget);

    num_controls_widget = new QWidget(this);
    auto* num_lay = new QHBoxLayout(num_controls_widget);
    num_lay->setContentsMargins(6, 4, 6, 4);
    auto* num_lbl = new QLabel("Pick Available Number:", this);
    num_combo = new QComboBox(this);
    num_combo->setFixedWidth(100);
    num_lay->addWidget(num_lbl);
    num_lay->addWidget(num_combo);
    num_lay->addStretch();
    game_layout->addWidget(num_controls_widget);

    status_label = new QLabel("Ready", this);
    status_label->setObjectName("StatusPill");
    status_label->setAlignment(Qt::AlignCenter);
    game_layout->addWidget(status_label);

    board_container = new QWidget(this);
    board_grid = new QGridLayout(board_container);
    board_grid->setSpacing(6);
    board_container->setLayout(board_grid);
    game_layout->addWidget(board_container, 1);

    pages_stack->addWidget(game_page);

    ai_timer = new QTimer(this);
    ai_timer->setSingleShot(true);
    ai_timer->setInterval(350);
    connect(ai_timer, &QTimer::timeout, this, &MainWindow::step_computer_turn);

    apply_styles();
    on_select_game_card(0);
    pages_stack->setCurrentIndex(0);
}

bool MainWindow::game_supports_smart_ai(GameKind g) const {
    return g == GameKind::FIVE_BY_FIVE ||
           g == GameKind::WORD ||
           g == GameKind::FOUR_BY_FOUR ||
           g == GameKind::PYRAMID;
}

void MainWindow::sync_player_type_combos() {
    bool has_ai = game_supports_smart_ai(selected_game);

    int prev1 = p1_type_combo->currentData().toInt();
    int prev2 = p2_type_combo->currentData().toInt();

    p1_type_combo->blockSignals(true);
    p2_type_combo->blockSignals(true);

    p1_type_combo->clear();
    p2_type_combo->clear();

    // 0 = Human, 1 = Random Computer, 2 = Smart AI
    p1_type_combo->addItem("Human", 0);
    p1_type_combo->addItem("Random Computer", 1);
    p2_type_combo->addItem("Human", 0);
    p2_type_combo->addItem("Random Computer", 1);

    if (has_ai) {
        p1_type_combo->addItem("Smart AI", 2);
        p2_type_combo->addItem("Smart AI", 2);
    }

    int target1 = (prev1 == 2 && !has_ai) ? 1 : prev1;
    int target2 = (prev2 == 2 && !has_ai) ? 1 : prev2;

    if (p2_type_combo->count() == 0 && p2_name_edit->text().isEmpty() && prev2 == 0) {
        target2 = has_ai ? 2 : 1;
    }

    int idx1 = p1_type_combo->findData(target1);
    int idx2 = p2_type_combo->findData(target2);
    p1_type_combo->setCurrentIndex(idx1 >= 0 ? idx1 : 0);
    p2_type_combo->setCurrentIndex(idx2 >= 0 ? idx2 : (has_ai ? 2 : 1));

    p1_type_combo->blockSignals(false);
    p2_type_combo->blockSignals(false);
}

void MainWindow::apply_styles() {
    setStyleSheet(R"(
        QMainWindow, QWidget {
            background-color: #141824;
            color: #eef2ff;
            font-family: 'Segoe UI', sans-serif;
            font-size: 14px;
        }
        #HeaderTitle {
            font-size: 22px;
            font-weight: 700;
            color: #ffffff;
            padding: 2px;
        }
        #GameTitle {
            font-size: 19px;
            font-weight: 700;
            color: #38bdf8;
        }
        #SelectedBanner {
            background-color: #1e293b;
            border: 1px solid #38bdf8;
            border-radius: 10px;
            padding: 8px;
            color: #7dd3fc;
            font-weight: 600;
        }
        QGroupBox {
            background-color: #1c2333;
            border: 1px solid #2d3748;
            border-radius: 12px;
            margin-top: 6px;
            padding: 10px;
            font-weight: 600;
        }
        QGroupBox::title {
            subcontrol-origin: margin;
            left: 14px;
            padding: 0 6px;
            color: #a5b4fc;
        }
        QLineEdit, QComboBox {
            background-color: #0f172a;
            border: 1px solid #334155;
            border-radius: 8px;
            padding: 7px 10px;
            color: #f8fafc;
        }
        QLineEdit:focus, QComboBox:focus {
            border: 1.5px solid #38bdf8;
        }
        QPushButton#GameCard {
            background-color: #1e293b;
            border: 2px solid #334155;
            border-radius: 10px;
            padding: 7px 11px;
            text-align: left;
            font-size: 13px;
            font-weight: 600;
            color: #e2e8f0;
        }
        QPushButton#GameCard:hover {
            border-color: #38bdf8;
            background-color: #243247;
        }
        QPushButton#GameCard[selected="true"] {
            background-color: #172554;
            border: 2px solid #60a5fa;
            color: #ffffff;
        }
        QPushButton#PrimaryButton {
            background-color: #2563eb;
            border: none;
            border-radius: 10px;
            color: #ffffff;
            font-size: 16px;
            font-weight: 700;
        }
        QPushButton#PrimaryButton:hover {
            background-color: #3b82f6;
        }
        QPushButton#SecondaryButton {
            background-color: #1e293b;
            border: 1px solid #475569;
            border-radius: 8px;
            padding: 8px 14px;
            font-weight: 600;
            color: #e2e8f0;
        }
        QPushButton#SecondaryButton:hover {
            background-color: #334155;
        }
        #StatusPill {
            background-color: #1e293b;
            border: 1px solid #3b82f6;
            border-radius: 10px;
            padding: 10px 14px;
            font-size: 15px;
            font-weight: 700;
            color: #f8fafc;
        }
    )");
}

void MainWindow::on_select_game_card(int index) {
    selected_game = static_cast<GameKind>(index);
    update_card_selection_ui();
    sync_player_type_combos();
}

void MainWindow::update_card_selection_ui() {
    int idx = static_cast<int>(selected_game);
    for (int i = 0; i < GAME_COUNT; ++i) {
        bool is_sel = (i == idx);
        game_cards[i]->setProperty("selected", is_sel);
        game_cards[i]->style()->unpolish(game_cards[i]);
        game_cards[i]->style()->polish(game_cards[i]);
    }
    selected_game_banner->setText(
        QString("Selected Game: %1  —  %2")
            .arg(game_display_name(idx), game_short_desc(idx)));
}

void MainWindow::on_start_match_clicked() {
    int idx = static_cast<int>(selected_game);
    active_game_title->setText(game_display_name(idx));
    pages_stack->setCurrentIndex(1);
    on_restart_match_clicked();
}

void MainWindow::on_back_to_games_clicked() {
    ai_timer->stop();
    selected_from_cell.reset();
    pages_stack->setCurrentIndex(0);
}

std::shared_ptr<bgf::Player<char>> MainWindow::make_char_player(
    const std::string& name, char symbol, int type_index) const {
    if (type_index == 1) {
        if (selected_game == GameKind::WORD) {
            class GuiWordRandom : public bgf::RandomPlayer<char> {
            public:
                using bgf::RandomPlayer<char>::RandomPlayer;
                std::optional<bgf::Move<char>> choose_move() override {
                    auto m = bgf::RandomPlayer<char>::choose_move();
                    if (!m.has_value()) return std::nullopt;
                    char ch = static_cast<char>('A' + (std::rand() % 26));
                    return bgf::Move<char>(m->get_x(), m->get_y(), ch);
                }
            };
            return std::make_shared<GuiWordRandom>(name, symbol);
        }
        return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
    }

    if (type_index == 2 && game_supports_smart_ai(selected_game)) {
        if (selected_game == GameKind::FIVE_BY_FIVE) {
            return std::make_shared<FivebyfiveAIPlayer>(name, symbol);
        }
        if (selected_game == GameKind::WORD) {
            return std::make_shared<WordAIPlayer>(name, symbol);
        }
        if (selected_game == GameKind::FOUR_BY_FOUR) {
            return std::make_shared<FourMinimaxPlayer>(name, symbol);
        }
        if (selected_game == GameKind::PYRAMID) {
            return std::make_shared<PyramidMinimaxPlayer>(name, symbol);
        }
    }

    return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
}

std::shared_ptr<bgf::Player<int>> MainWindow::make_int_player(
    const std::string& name, int symbol, int type_index) const {
    if (type_index == 1) {
        return std::make_shared<bgf::RandomPlayer<int>>(name, symbol);
    }
    return std::make_shared<bgf::Player<int>>(name, symbol, bgf::PlayerType::HUMAN);
}

void MainWindow::rebuild_board_grid(int rows, int cols) {
    for (auto& row_vec : cell_buttons) {
        for (QPushButton* btn : row_vec) {
            if (btn) {
                board_grid->removeWidget(btn);
                delete btn;
            }
        }
    }
    cell_buttons.clear();
    cell_buttons.resize(rows, std::vector<QPushButton*>(cols, nullptr));

    int max_dim = std::max(rows, cols);
    int font_size = (max_dim >= 7) ? 14 : ((max_dim >= 5) ? 16 : ((max_dim == 4) ? 20 : 24));
    int min_size = (max_dim >= 7) ? 54 : ((max_dim >= 5) ? 66 : ((max_dim == 4) ? 84 : 100));

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            auto* btn = new QPushButton(this);
            btn->setMinimumSize(min_size, min_size);
            btn->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
            btn->setCursor(Qt::PointingHandCursor);
            QFont f = btn->font();
            f.setPointSize(font_size);
            f.setBold(true);
            btn->setFont(f);

            connect(btn, &QPushButton::clicked, this, [this, r, c]() {
                on_cell_clicked(r, c);
            });

            board_grid->addWidget(btn, r, c);
            cell_buttons[r][c] = btn;
        }
    }
}

void MainWindow::update_extra_inputs_visibility() {
    word_controls_widget->setVisible(selected_game == GameKind::WORD);
    num_controls_widget->setVisible(selected_game == GameKind::NUMERICAL);
}

void MainWindow::on_restart_match_clicked() {
    ai_timer->stop();
    game_over_shown = false;
    selected_from_cell.reset();

    for (auto& r : word_cell_owner) {
        r.fill(-1);
    }

    char_board_ptr.reset();
    char_engine.reset();
    int_board_ptr.reset();
    int_engine.reset();

    QString raw_p1 = p1_name_edit->text().trimmed();
    QString raw_p2 = p2_name_edit->text().trimmed();
    std::string p1_name = raw_p1.isEmpty() ? "Player 1" : raw_p1.toStdString();
    std::string p2_name = raw_p2.isEmpty() ? "Player 2" : raw_p2.toStdString();

    int p1_type = p1_type_combo->currentData().toInt();
    int p2_type = p2_type_combo->currentData().toInt();

    update_extra_inputs_visibility();

    if (selected_game == GameKind::NUMERICAL) {
        int_board_ptr = std::make_shared<NumericalBoard>();
        int_players_arr = {
            make_int_player(p1_name, 1, p1_type),
            make_int_player(p2_name, 2, p2_type)
        };
        int_engine = std::make_unique<bgf::GameEngine<int>>(int_board_ptr, int_players_arr, nullptr);
        rebuild_board_grid(3, 3);
    } else {
        if (selected_game == GameKind::MEMORY) {
            char_board_ptr = std::make_shared<MemoryBoard>();
            char_players_arr = {
                make_char_player(p1_name, 'X', p1_type),
                make_char_player(p2_name, 'O', p2_type)
            };
            rebuild_board_grid(3, 3);
        } else if (selected_game == GameKind::FIVE_BY_FIVE) {
            char_board_ptr = std::make_shared<FivebyfiveBoard>();
            char_players_arr = {
                make_char_player(p1_name, 'X', p1_type),
                make_char_player(p2_name, 'O', p2_type)
            };
            rebuild_board_grid(5, 5);
        } else if (selected_game == GameKind::WORD) {
            char_board_ptr = std::make_shared<WordBoard>();
            char_players_arr = {
                make_char_player(p1_name, 'X', p1_type),
                make_char_player(p2_name, 'O', p2_type)
            };
            rebuild_board_grid(3, 3);
        } else if (selected_game == GameKind::FOUR_BY_FOUR) {
            char_board_ptr = std::make_shared<FourBoard>();
            char_players_arr = {
                make_char_player(p1_name, 'X', p1_type),
                make_char_player(p2_name, 'O', p2_type)
            };
            rebuild_board_grid(4, 4);
        } else if (selected_game == GameKind::INFINITY_GAME) {
            char_board_ptr = std::make_shared<InfinityBoard>();
            char_players_arr = {
                make_char_player(p1_name, 'X', p1_type),
                make_char_player(p2_name, 'O', p2_type)
            };
            rebuild_board_grid(3, 3);
        } else if (selected_game == GameKind::MISERE) {
            char_board_ptr = std::make_shared<misereXO>();
            char_players_arr = {
                make_char_player(p1_name, 'X', p1_type),
                make_char_player(p2_name, 'O', p2_type)
            };
            rebuild_board_grid(3, 3);
        } else if (selected_game == GameKind::PYRAMID) {
            char_board_ptr = std::make_shared<PyramidBoard>();
            char_players_arr = {
                make_char_player(p1_name, 'X', p1_type),
                make_char_player(p2_name, 'O', p2_type)
            };
            rebuild_board_grid(3, 5);
        } else if (selected_game == GameKind::DIAMOND) {
            char_board_ptr = std::make_shared<DiamondBoard>();
            char_players_arr = {
                make_char_player(p1_name, 'X', p1_type),
                make_char_player(p2_name, 'O', p2_type)
            };
            rebuild_board_grid(7, 7);
        } else if (selected_game == GameKind::SUS) {
            char_board_ptr = std::make_shared<SUS_Board>();
            char_players_arr = {
                make_char_player(p1_name, 'S', p1_type),
                make_char_player(p2_name, 'U', p2_type)
            };
            rebuild_board_grid(3, 3);
        } else {
            char_board_ptr = std::make_shared<FourInARow_Board>();
            char_players_arr = {
                make_char_player(p1_name, 'X', p1_type),
                make_char_player(p2_name, 'O', p2_type)
            };
            rebuild_board_grid(6, 7);
        }
        char_engine = std::make_unique<bgf::GameEngine<char>>(char_board_ptr, char_players_arr, nullptr);
    }

    refresh_ui();
    schedule_computer_if_needed();
}

void MainWindow::sync_word_owners_with_board(int mover_index) {
    if (selected_game != GameKind::WORD || !char_board_ptr) return;
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            if (char_board_ptr->get_cell(r, c) != ' ' && word_cell_owner[r][c] == -1) {
                word_cell_owner[r][c] = mover_index;
            }
        }
    }
}

void MainWindow::schedule_computer_if_needed() {
    if (pages_stack->currentIndex() != 1) return;

    if (selected_game == GameKind::NUMERICAL) {
        if (int_engine && int_engine->get_status() == bgf::GameStatus::IN_PROGRESS &&
            int_engine->get_current_player().get_type() != bgf::PlayerType::HUMAN) {
            ai_timer->start();
        }
        return;
    }

    if (char_engine && char_engine->get_status() == bgf::GameStatus::IN_PROGRESS &&
        char_engine->get_current_player().get_type() != bgf::PlayerType::HUMAN) {
        ai_timer->start();
    }
}

void MainWindow::step_computer_turn() {
    if (pages_stack->currentIndex() != 1) return;
    selected_from_cell.reset();

    if (selected_game == GameKind::NUMERICAL) {
        if (!int_engine || int_engine->get_status() != bgf::GameStatus::IN_PROGRESS) return;
        int_engine->step_ai();
        refresh_ui();
        schedule_computer_if_needed();
        return;
    }

    if (!char_engine || char_engine->get_status() != bgf::GameStatus::IN_PROGRESS) return;
    int mover_idx = (char_engine->get_current_player().get_symbol() == char_players_arr[0]->get_symbol()) ? 0 : 1;
    char_engine->step_ai();
    sync_word_owners_with_board(mover_idx);
    refresh_ui();
    schedule_computer_if_needed();
}

void MainWindow::on_cell_clicked(int row, int col) {
    if (selected_game == GameKind::NUMERICAL) {
        if (!int_engine || int_engine->get_status() != bgf::GameStatus::IN_PROGRESS) return;
        const auto& cur = int_engine->get_current_player();
        if (cur.get_type() != bgf::PlayerType::HUMAN) return;

        bool ok = false;
        int chosen_num = num_combo->currentData().toInt(&ok);
        if (!ok) {
            QMessageBox::warning(this, "No Number", "Please select an available number first.");
            return;
        }

        if (!int_engine->submit_move(bgf::Move<int>(row, col, chosen_num))) {
            QMessageBox::warning(this, "Invalid Move", "Pick an empty cell and an unused number.");
            return;
        }

        refresh_ui();
        schedule_computer_if_needed();
        return;
    }

    if (!char_engine || char_engine->get_status() != bgf::GameStatus::IN_PROGRESS) return;
    const auto& cur = char_engine->get_current_player();
    if (cur.get_type() != bgf::PlayerType::HUMAN) return;

    int mover_idx = (cur.get_symbol() == char_players_arr[0]->get_symbol()) ? 0 : 1;
    char sym = cur.get_symbol();

    if (selected_game == GameKind::PYRAMID &&
        char_board_ptr->get_cell(row, col) == PyramidBoard::INVALID) {
        return;
    }

    if (selected_game == GameKind::DIAMOND &&
        !DiamondBoard::is_playable(row, col)) {
        return;
    }

    if (selected_game == GameKind::FOUR_BY_FOUR) {
        char clicked_piece = char_board_ptr->get_cell(row, col);
        if (!selected_from_cell.has_value()) {
            if (clicked_piece != sym) {
                QMessageBox::information(this, "Select Piece",
                                         QString("Click one of your '%1' pieces first.").arg(QChar::fromLatin1(sym)));
                return;
            }
            selected_from_cell = std::make_pair(row, col);
            refresh_ui();
            return;
        }

        int fx = selected_from_cell->first;
        int fy = selected_from_cell->second;

        if (fx == row && fy == col) {
            selected_from_cell.reset();
            refresh_ui();
            return;
        }

        if (clicked_piece == sym) {
            selected_from_cell = std::make_pair(row, col);
            refresh_ui();
            return;
        }

        if (!char_engine->submit_move(bgf::Move<char>(row, col, sym, fx, fy))) {
            QMessageBox::warning(this, "Invalid Move",
                                 "Move 1 step up, down, left, or right into an empty cell.");
            return;
        }

        selected_from_cell.reset();
        refresh_ui();
        schedule_computer_if_needed();
        return;
    }

    if (selected_game == GameKind::WORD) {
        QString txt = letter_edit->text().trimmed().toUpper();
        if (txt.size() != 1 || !txt.at(0).isLetter()) {
            QMessageBox::warning(this, "Missing Letter", "Type a letter (A–Z) before clicking a cell.");
            return;
        }
        sym = txt.at(0).toLatin1();
    }

    if (selected_game == GameKind::FOUR_IN_A_ROW) {
        if (!char_engine->submit_move(bgf::Move<char>(0, col, sym))) {
            QMessageBox::warning(this, "Column Full", "Choose a column with empty space.");
            return;
        }
        refresh_ui();
        schedule_computer_if_needed();
        return;
    }

    if (!char_engine->submit_move(bgf::Move<char>(row, col, sym))) {
        QMessageBox::warning(this, "Invalid Move", "This cell is not available.");
        return;
    }

    if (selected_game == GameKind::WORD) {
        word_cell_owner[row][col] = mover_idx;
        letter_edit->clear();
    }

    refresh_ui();
    schedule_computer_if_needed();
}

std::optional<QString> MainWindow::evaluate_end_message_if_any() const {
    if (selected_game == GameKind::NUMERICAL) {
        if (int_engine && int_engine->get_status() != bgf::GameStatus::IN_PROGRESS) {
            return QString::fromStdString(int_engine->get_status_message());
        }
        return std::nullopt;
    }

    if (!char_engine || !char_board_ptr) return std::nullopt;

    if (selected_game == GameKind::MISERE) {
        auto* m_board = dynamic_cast<const misereXO*>(char_board_ptr.get());
        if (m_board) {
            if (m_board->is_lose(*char_players_arr[0])) {
                return QString("%1 formed 3-in-a-row and loses! %2 wins!")
                .arg(QString::fromStdString(char_players_arr[0]->get_name()),
                     QString::fromStdString(char_players_arr[1]->get_name()));
            }
            if (m_board->is_lose(*char_players_arr[1])) {
                return QString("%1 formed 3-in-a-row and loses! %2 wins!")
                .arg(QString::fromStdString(char_players_arr[1]->get_name()),
                     QString::fromStdString(char_players_arr[0]->get_name()));
            }
            if (m_board->is_draw(*char_players_arr[0])) {
                return QString("Board is full with no 3-in-a-row — It's a draw!");
            }
        }
        return std::nullopt;
    }

    if (selected_game == GameKind::SUS) {
        auto* s_board = dynamic_cast<const SUS_Board*>(char_board_ptr.get());
        if (s_board && s_board->get_n_moves() >= 9) {
            auto scores = s_board->get_scores();
            if (scores.first > scores.second) {
                return QString("%1 wins (%2 vs %3)!")
                .arg(QString::fromStdString(char_players_arr[0]->get_name()))
                    .arg(scores.first)
                    .arg(scores.second);
            }
            if (scores.second > scores.first) {
                return QString("%1 wins (%2 vs %3)!")
                .arg(QString::fromStdString(char_players_arr[1]->get_name()))
                    .arg(scores.second)
                    .arg(scores.first);
            }
            return QString("It's a draw! Score: %1 - %2")
                .arg(scores.first)
                .arg(scores.second);
        }
        return std::nullopt;
    }

    if (char_engine->get_status() != bgf::GameStatus::IN_PROGRESS) {
        return QString::fromStdString(char_engine->get_status_message());
    }
    return std::nullopt;
}

void MainWindow::refresh_ui() {
    if (selected_game == GameKind::NUMERICAL) {
        if (!int_engine || !int_board_ptr) return;
        auto matrix = int_board_ptr->get_display_matrix();
        int rows = static_cast<int>(matrix.size());
        int cols = rows > 0 ? static_cast<int>(matrix[0].size()) : 0;

        bool in_prog = (int_engine->get_status() == bgf::GameStatus::IN_PROGRESS);
        const auto& cur = int_engine->get_current_player();
        bool human_turn = in_prog && (cur.get_type() == bgf::PlayerType::HUMAN);

        auto num_board = std::dynamic_pointer_cast<NumericalBoard>(int_board_ptr);

        num_combo->clear();
        int parity = cur.get_symbol();
        int start = (parity == 1) ? 1 : 2;
        for (int n = start; n <= 9; n += 2) {
            bool used = num_board ? num_board->is_number_used(n) : false;
            if (!used) {
                num_combo->addItem(QString::number(n), n);
            }
        }
        num_combo->setEnabled(human_turn && num_combo->count() > 0);

        for (int r = 0; r < rows; ++r) {
            for (int c = 0; c < cols; ++c) {
                int val = matrix[r][c];
                QPushButton* btn = cell_buttons[r][c];
                btn->setText(val == 0 ? "" : QString::number(val));
                btn->setEnabled(human_turn && val == 0);

                if (val == 0) {
                    btn->setStyleSheet(
                        "QPushButton { background-color: #1e293b; border: 2px solid #334155; border-radius: 12px; color: #f8fafc; }"
                        "QPushButton:hover:!disabled { background-color: #273549; border-color: #38bdf8; }"
                        "QPushButton:disabled { background-color: #182030; border-color: #263042; }"
                        );
                } else if (val % 2 == 1) {
                    btn->setStyleSheet(
                        "QPushButton { background-color: #1d4ed8; border: 2px solid #60a5fa; border-radius: 12px; color: #ffffff; }"
                        );
                } else {
                    btn->setStyleSheet(
                        "QPushButton { background-color: #be185d; border: 2px solid #f472b6; border-radius: 12px; color: #ffffff; }"
                        );
                }
            }
        }

        auto end_msg = evaluate_end_message_if_any();
        if (!end_msg.has_value()) {
            QString parity_hint = (cur.get_symbol() == 1) ? "Odd" : "Even";
            QString bot_tag = (cur.get_type() == bgf::PlayerType::HUMAN) ? "" : " [Thinking...]";
            status_label->setText(QString("Turn: %1 (%2) • Moves: %3/9%4")
                                      .arg(QString::fromStdString(cur.get_name()))
                                      .arg(parity_hint)
                                      .arg(int_board_ptr->get_n_moves())
                                      .arg(bot_tag));
        } else {
            status_label->setText(*end_msg);
        }

        check_game_end_popup();
        return;
    }

    if (!char_engine || !char_board_ptr) return;
    auto matrix = char_board_ptr->get_display_matrix();
    int rows = static_cast<int>(matrix.size());
    int cols = rows > 0 ? static_cast<int>(matrix[0].size()) : 0;

    auto end_msg = evaluate_end_message_if_any();
    bool in_prog = !end_msg.has_value();
    const auto& cur = char_engine->get_current_player();
    bool human_turn = in_prog && (cur.get_type() == bgf::PlayerType::HUMAN);

    if (selected_game == GameKind::WORD) {
        letter_edit->setEnabled(human_turn);
    }

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            char cell_raw = char_board_ptr->get_cell(r, c);
            char ch = matrix[r][c];
            QPushButton* btn = cell_buttons[r][c];

            bool inactive_shape =
                (selected_game == GameKind::PYRAMID && cell_raw == PyramidBoard::INVALID) ||
                (selected_game == GameKind::DIAMOND && !DiamondBoard::is_playable(r, c));

            if (inactive_shape) {
                btn->setText("");
                btn->setEnabled(false);
                btn->setStyleSheet(
                    "QPushButton:disabled { background-color: transparent; border: none; }"
                    );
                continue;
            }

            btn->setText(ch == ' ' ? "" : QString(QChar::fromLatin1(ch)));

            bool is_selected = selected_from_cell.has_value() &&
                               selected_from_cell->first == r &&
                               selected_from_cell->second == c;

            if (selected_game == GameKind::FOUR_BY_FOUR) {
                btn->setEnabled(human_turn);
            } else if (selected_game == GameKind::FOUR_IN_A_ROW) {
                btn->setEnabled(human_turn && char_board_ptr->get_cell(0, c) == ' ');
            } else {
                bool cell_empty = (cell_raw == ' ');
                btn->setEnabled(human_turn && cell_empty);
            }

            if (is_selected) {
                btn->setStyleSheet(
                    "QPushButton { background-color: #92400e; border: 3px solid #fbbf24; border-radius: 12px; color: #fef3c7; }"
                    );
            } else if (ch == ' ') {
                btn->setStyleSheet(
                    "QPushButton { background-color: #1e293b; border: 2px solid #334155; border-radius: 12px; color: #f8fafc; }"
                    "QPushButton:hover:!disabled { background-color: #273549; border-color: #38bdf8; }"
                    "QPushButton:disabled { background-color: #182030; border-color: #263042; }"
                    );
            } else if (selected_game == GameKind::WORD) {
                int owner = (r < 3 && c < 3) ? word_cell_owner[r][c] : -1;
                if (owner == 0) {
                    btn->setStyleSheet(
                        "QPushButton { background-color: #1d4ed8; border: 2px solid #60a5fa; border-radius: 12px; color: #ffffff; }"
                        );
                } else {
                    btn->setStyleSheet(
                        "QPushButton { background-color: #be185d; border: 2px solid #f472b6; border-radius: 12px; color: #ffffff; }"
                        );
                }
            } else if (ch == '#') {
                btn->setStyleSheet(
                    "QPushButton { background-color: #312e81; border: 2px solid #818cf8; border-radius: 12px; color: #e0e7ff; }"
                    );
            } else if (ch == 'X' || ch == 'S') {
                btn->setStyleSheet(
                    "QPushButton { background-color: #1d4ed8; border: 2px solid #60a5fa; border-radius: 12px; color: #ffffff; }"
                    );
            } else if (ch == 'O' || ch == 'U') {
                btn->setStyleSheet(
                    "QPushButton { background-color: #be185d; border: 2px solid #f472b6; border-radius: 12px; color: #ffffff; }"
                    );
            } else {
                btn->setStyleSheet(
                    "QPushButton { background-color: #047857; border: 2px solid #34d399; border-radius: 12px; color: #ffffff; }"
                    );
            }
        }
    }

    if (in_prog) {
        QString bot_tag = (cur.get_type() == bgf::PlayerType::HUMAN) ? "" : " [Thinking...]";
        if (selected_game == GameKind::FIVE_BY_FIVE) {
            status_label->setText(QString("Turn: %1 (%2) • Moves: %3/24%4")
                                      .arg(QString::fromStdString(cur.get_name()))
                                      .arg(QChar::fromLatin1(cur.get_symbol()))
                                      .arg(char_board_ptr->get_n_moves())
                                      .arg(bot_tag));
        } else if (selected_game == GameKind::FOUR_BY_FOUR) {
            QString step_hint = selected_from_cell.has_value()
            ? QString("Selected (%1,%2) -> click adjacent empty cell")
                    .arg(QString::number(selected_from_cell->first),
                         QString::number(selected_from_cell->second))
            : "Click your piece to select, then target empty cell";
            status_label->setText(QString("Turn: %1 (%2) • %3%4")
                                      .arg(QString::fromStdString(cur.get_name()))
                                      .arg(QChar::fromLatin1(cur.get_symbol()))
                                      .arg(step_hint)
                                      .arg(bot_tag));
        } else if (selected_game == GameKind::MISERE) {
            status_label->setText(QString("Turn: %1 (%2) — Avoid 3-in-a-row!%3")
                                      .arg(QString::fromStdString(cur.get_name()))
                                      .arg(QChar::fromLatin1(cur.get_symbol()))
                                      .arg(bot_tag));
        } else if (selected_game == GameKind::WORD) {
            bool is_p1 = (cur.get_symbol() == char_players_arr[0]->get_symbol());
            QString color_hint = is_p1 ? "Blue" : "Pink";
            status_label->setText(QString("Turn: %1 (%2)%3")
                                      .arg(QString::fromStdString(cur.get_name()))
                                      .arg(color_hint)
                                      .arg(bot_tag));
        } else if (selected_game == GameKind::SUS) {
            auto* s_board = dynamic_cast<const SUS_Board*>(char_board_ptr.get());
            auto sc = s_board ? s_board->get_scores() : std::make_pair(0, 0);
            status_label->setText(QString("Turn: %1 (%2) • Score: %3 - %4%5")
                                      .arg(QString::fromStdString(cur.get_name()))
                                      .arg(QChar::fromLatin1(cur.get_symbol()))
                                      .arg(sc.first)
                                      .arg(sc.second)
                                      .arg(bot_tag));
        } else if (selected_game == GameKind::FOUR_IN_A_ROW) {
            status_label->setText(QString("Turn: %1 (%2) • Click any column (0-6) to drop%3")
                                      .arg(QString::fromStdString(cur.get_name()))
                                      .arg(QChar::fromLatin1(cur.get_symbol()))
                                      .arg(bot_tag));
        } else {
            status_label->setText(QString("Turn: %1 (%2)%3")
                                      .arg(QString::fromStdString(cur.get_name()))
                                      .arg(QChar::fromLatin1(cur.get_symbol()))
                                      .arg(bot_tag));
        }
    } else {
        status_label->setText(*end_msg);
    }

    check_game_end_popup();
}

void MainWindow::check_game_end_popup() {
    if (game_over_shown) return;
    auto end_msg = evaluate_end_message_if_any();
    if (end_msg.has_value()) {
        game_over_shown = true;
        QMessageBox::information(this, "Match Finished", *end_msg);
    }
}
