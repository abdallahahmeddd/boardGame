cmake_minimum_required(VERSION 3.16)
project(untitled4)

set(CMAKE_CXX_STANDARD 20)

add_executable(untitled4 main.cpp
        Menu.h
        Menu.cpp
        BoardGame_Framework.h
        Memory_tic-tac-toe.h
        Memory_tic-tac-toe.cpp
        Numerical_Game.cpp
        Numerical_Game.h
        XO_Game.cpp
        XO_Game.h)
