cmake_minimum_required(VERSION 3.16)
project(untitled4)

set(CMAKE_CXX_STANDARD 20)

add_executable(untitled4 main.cpp
        BoardGame_Framework.h
        XO_Game.cpp
        XO_Game.h
        SUS_Game.cpp
        SUS_Game.h
        FourInARow_Game.cpp
        FourInARow_Game.h
        5by5_tic-tac-toe.cpp
        5by5_tic-tac-toe.h
        Word_tic-tac-toe.cpp
        Word_tic-tac-toe.h
        Misere_tictactoe.cpp
        Misere_tictactoe.h
        FourByFour_Game.cpp
        FourByFour_Game.h
        Pyramid_Game.cpp
        Pyramid_Game.h
        Diamond_tictactoe.cpp
        Diamond_tictactoe.h
        Numerical_Game.cpp
        Numerical_Game.h
        Infinity_Game.cpp
        Infinity_Game.h
        Memory_tic-tac-toe.cpp
        Memory_tic-tac-toe.h)
