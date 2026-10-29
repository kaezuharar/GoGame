#!/bin/bash
clang++ -std=c++17 src/main.cpp src/Game.cpp src/Board.cpp src/UI.cpp -Iinclude -I/opt/homebrew/opt/sfml@2/include -I/usr/local/opt/sfml@2/include -L/opt/homebrew/opt/sfml@2/lib -L/usr/local/opt/sfml@2/lib -lsfml-graphics -lsfml-window -lsfml-system -o GoGame && ./GoGame
