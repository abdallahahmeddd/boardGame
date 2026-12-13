#include "Word_tic-tac-toe.h"
#include <cctype>
#include <fstream>
#include <algorithm>
#include <ctime>
#include <cstdlib>
#include <iostream>
#include <limits>

// Normalize words to uppercase so dictionary lookups are case-insensitive.
std::string WordDictionary::to_upper(std::string s) {
    for (char& c : s) {
        c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    }
    return s;
}

WordDictionary::WordDictionary(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Failed to open: " << filename << "\n";
    }

    std::string line;
    while (std::getline(file, line)) {
        while (!line.empty() && (line.back() == '\r' || line.back() == ' ' || line.back() == '\t')) {
            line.pop_back();
        }
        if (!line.empty()) {
            words.insert(to_upper(line));
        }
    }

    std::cout << "Loaded words: " << words.size() << "\n";
}

bool WordDictionary::contains(const std::string& word) const {
    return words.count(to_upper(word)) > 0;
}

WordBoard::WordBoard() : bgf::Board<char>(3, 3, ' ') {
}

bool WordBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    // Only allow empty in-bounds cells and alphabetic letters.
    if (!in_bounds(x, y) || board[x][y] != ' ' || !std::isalpha(static_cast<unsigned char>(sym))) {
        return false;
    }

    board[x][y] = static_cast<char>(std::toupper(static_cast<unsigned char>(sym)));
    ++n_moves;
    return true;
}

// Revert a move during AI board simulation.
bool WordBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == ' ') {
        return false;
    }

    board[x][y] = ' ';
    --n_moves;
    return true;
}

std::unique_ptr<bgf::Board<char>> WordBoard::clone() const {
    return std::make_unique<WordBoard>(*this);
}

// Check all 3 rows, 3 columns, and 2 diagonals for a valid word.
bool WordBoard::check_word_lines() const {
    for (int i = 0; i < 3; ++i) {
        if (board[i][0] != ' ' && board[i][1] != ' ' && board[i][2] != ' ') {
            std::string w = {board[i][0], board[i][1], board[i][2]};
            if (dict.contains(w)) {
                return true;
            }
        }
    }
    for (int j = 0; j < 3; ++j) {
        if (board[0][j] != ' ' && board[1][j] != ' ' && board[2][j] != ' ') {
            std::string w = {board[0][j], board[1][j], board[2][j]};
            if (dict.contains(w)) {
                return true;
            }
        }
    }
    if (board[0][0] != ' ' && board[1][1] != ' ' && board[2][2] != ' ') {
        std::string w = {board[0][0], board[1][1], board[2][2]};
        if (dict.contains(w)) {
            return true;
        }
    }
    if (board[0][2] != ' ' && board[1][1] != ' ' && board[2][0] != ' ') {
        std::string w = {board[0][2], board[1][1], board[2][0]};
        if (dict.contains(w)) {
            return true;
        }
    }
    return false;
}

bool WordBoard::is_win(const bgf::Player<char>& player) const {
    (void)player;
    return check_word_lines();
}

bool WordBoard::is_draw(const bgf::Player<char>& player) const {
    (void)player;
    return n_moves == 9 && !check_word_lines();
}

std::vector<bgf::Move<char>> WordBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    moves.reserve(9 - n_moves);

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == ' ') {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}

// Pick a random open cell from the base class, then assign a random letter A-Z.
class WordRandomPlayer : public bgf::RandomPlayer<char> {
public:
    using bgf::RandomPlayer<char>::RandomPlayer;

    std::optional<bgf::Move<char>> choose_move() override {
        auto m = bgf::RandomPlayer<char>::choose_move();
        if (!m.has_value()) {
            return std::nullopt;
        }
        char letter = static_cast<char>('A' + (std::rand() % 26));
        return bgf::Move<char>(m->get_x(), m->get_y(), letter);
    }
};

WordAIPlayer::WordAIPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

// Check if the opponent can complete a word on their next turn.
bool WordAIPlayer::opponent_can_win(bgf::Board<char>& sim) const {
    for (const auto& cell : sim.get_valid_moves(' ')) {
        for (char letter = 'A'; letter <= 'Z'; ++letter) {
            bgf::Move<char> m(cell.get_x(), cell.get_y(), letter);
            sim.update_board(m);
            bool wins = sim.is_win(*this);
            sim.undo_move(m);
            if (wins) {
                return true;
            }
        }
    }
    return false;
}

std::optional<bgf::Move<char>> WordAIPlayer::choose_move() {
    const bgf::Board<char>* real_board = this->get_board_ptr();
    if (!real_board) return std::nullopt;

    // Work on a cloned board so the real game state stays untouched.
    std::unique_ptr<bgf::Board<char>> sim = real_board->clone();
    if (!sim) return std::nullopt;

    std::vector<bgf::Move<char>> cells = sim->get_valid_moves(' ');
    if (cells.empty()) return std::nullopt;

    std::vector<bgf::Move<char>> safe_moves;
    std::vector<bgf::Move<char>> all_moves;

    for (const auto& cell : cells) {
        for (char letter = 'A'; letter <= 'Z'; ++letter) {
            bgf::Move<char> m(cell.get_x(), cell.get_y(), letter);

            sim->update_board(m);

            // Take an immediate winning move if available.
            if (sim->is_win(*this)) {
                sim->undo_move(m);
                return m;
            }

            bool danger = opponent_can_win(*sim);
            sim->undo_move(m);

            all_moves.push_back(m);
            if (!danger) {
                safe_moves.push_back(m);
            }
        }
    }

    std::vector<bgf::Move<char>>& pool = safe_moves.empty() ? all_moves : safe_moves;
    std::uniform_int_distribution<int> dist(0, static_cast<int>(pool.size()) - 1);
    return pool[dist(rng)];
}

WordConsoleUI::WordConsoleUI() : bgf::ConsoleUI<char>(3) {}

std::array<std::shared_ptr<bgf::Player<char>>, 2> WordConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
            case bgf::PlayerType::RANDOM:
                return std::make_shared<WordRandomPlayer>(name, symbol);
            case bgf::PlayerType::AI:
                return std::make_shared<WordAIPlayer>(name, symbol);
            case bgf::PlayerType::HUMAN:
            default:
                return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
    };

    return {
        create_player("Player 1", 'X'),
        create_player("Player 2", 'O')
    };
}

std::optional<bgf::Move<char>> WordConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    char sym;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter x and y (0 to 2): and a letter ";

    while (!(std::cin >> x >> y >> sym) || x < 0 || x > 2 || y < 0 || y > 2) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers between 0 and 2: and a letter ";
    }

    return bgf::Move<char>(x, y, sym);
}

void play_word() {
    std::srand(static_cast<unsigned>(std::time(nullptr)));
    auto ui = std::make_shared<WordConsoleUI>();
    auto board = std::make_shared<WordBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}
