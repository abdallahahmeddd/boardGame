#include "BoardGame_Framework.h"
#include "SUS_Game.h"
#include "FourInARow_Game.h"
#include "5by5_tic-tac-toe.h"
#include "Word_tic-tac-toe.h"
#include "Misere_tictactoe.h"
#include "Diamond_tictactoe.h"
#include "FourByFour_Game.h"
#include "Pyramid_Game.h"
#include "Numerical_Game.h"
#include "Infinity_Game.h"
#include "Memory_tic-tac-toe.h"
#include <iostream>
#include <limits>
#include <memory>

void play_sus() {
    auto ui = std::make_shared<SUS_UI>();
    auto board = std::make_shared<SUS_Board>();
    ui->set_board(board.get());
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_four_in_a_row() {
    auto ui = std::make_shared<FourInARow_UI>();
    auto board = std::make_shared<FourInARow_Board>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_misere() {
    auto ui = std::make_shared<MisereConsoleUI>();
    auto board = std::make_shared<misereXO>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_diamond() {
    auto ui = std::make_shared<DiamondConsoleUI>();
    auto board = std::make_shared<DiamondBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void run_menu() {
    while (true) {
        std::cout
            << "\n==============================\n"
            << "   FCAI Board Games Menu\n"
            << "==============================\n"
            << "1.  SUS Game\n"
            << "2.  Four-in-a-Row\n"
            << "3.  5x5 Tic-Tac-Toe\n"
            << "4.  Word Tic-Tac-Toe\n"
            << "5.  Misere Tic-Tac-Toe\n"
            << "6.  Diamond Tic-Tac-Toe\n"
            << "7.  4x4 Tic-Tac-Toe\n"
            << "8.  Pyramid Tic-Tac-Toe\n"
            << "9.  Numerical Tic-Tac-Toe\n"
            << "10. Infinity Tic-Tac-Toe\n"
            << "11. Memory Tic-Tac-Toe\n"
            << "0.  Exit\n"
            << "Choose a game: ";

        int choice;
        if (!(std::cin >> choice)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            continue;
        }

        if (choice == 0) break;

        switch (choice) {
        case 1:
            play_sus();
            break;
        case 2:
            play_four_in_a_row();
            break;
        case 3:
            play_fivebyfive();
            break;
        case 4:
            play_word();
            break;
        case 5:
            play_misere();
            break;
        case 6:
            play_diamond();
            break;
        case 7:
            play_four();
            break;
        case 8:
            play_pyramid();
            break;
        case 9:
            play_numerical();
            break;
        case 10:
            play_infinity();
            break;
        case 11:
            play_memory();
            break;
        default:
            std::cout << "Invalid choice. Try again.\n";
            break;
        }
    }
}

int main() {
    run_menu();
    return 0;
}
