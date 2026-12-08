#include "BoardGame_Framework.h"
#include "XO_Game.h"
#include "Numerical_Game.h"
#include "Memory_tic-tac-toe.h"
#include <iostream>
#include <limits>
#include <memory>

void play_xo() {
    auto ui = std::make_shared<XOConsoleUI>();
    auto board = std::make_shared<XOBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void run_menu() {
    while (true) {
        std::cout
            << "1. Classic X-O (3x3)\n"
            << "2. Numerical Tic-Tac-Toe\n"
            << "3. Memory Tic-Tac-Toe\n"
            << "0. Exit\n"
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
                play_xo();
                break;
            case 2:
                play_numerical();
                break;
            case 3:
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
