#!/bin/bash
clang++ -std=c++17 -O2 -DENABLE_SFML_AUDIO src/main.cpp src/Game.cpp src/Board.cpp src/AI.cpp src/UI.cpp -Iinclude -I/opt/homebrew/opt/sfml@2/include -I/usr/local/opt/sfml@2/include -L/opt/homebrew/opt/sfml@2/lib -L/usr/local/opt/sfml@2/lib -lsfml-graphics -lsfml-window -lsfml-system -lsfml-audio -o GoGame && ./GoGame
